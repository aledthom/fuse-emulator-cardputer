// SPDX-License-Identifier: GPL-2.0-or-later
#include "spectrum_input.h"
#include "../model/spectrum.h"
#include <cstdlib>
#include <fcntl.h>
#include <fstream>
#include <linux/input.h>
#include <sstream>
#include <unistd.h>
#include <cerrno>

namespace platform {
std::map<int, int> DeviceKeyboard::readSymbols(std::istream& in) {
    static const std::map<std::string, int> names = {
        {"exclam", '!'},      {"at", '@'},           {"numbersign", '#'},  {"dollar", '$'},
        {"percent", '%'},     {"asciicircum", '^'},  {"ampersand", '&'},   {"asterisk", '*'},
        {"parenleft", '('},   {"parenright", ')'},   {"asciitilde", '~'},  {"grave", '`'},
        {"underscore", '_'},  {"minus", '-'},        {"plus", '+'},        {"equal", '='},
        {"bracketleft", '['}, {"bracketright", ']'}, {"braceleft", '{'},   {"braceright", '}'},
        {"semicolon", ';'},   {"colon", ':'},        {"apostrophe", '\''}, {"quotedbl", '"'},
        {"less", '<'},        {"greater", '>'},      {"backslash", '\\'},  {"bar", '|'},
        {"comma", ','},       {"period", '.'},       {"slash", '/'},       {"question", '?'}};
    std::map<int, int> result;
    std::string line, tag, equals, sym;
    int code;
    while (std::getline(in, line)) {
        std::istringstream row(line);
        if (row >> tag >> code >> equals >> sym && tag == "keycode" && equals == "=" && names.count(sym))
            result[code] = names.at(sym);
    }
    return result;
}
DeviceKeyboard::DeviceKeyboard() {
    auto device = std::getenv("LV_LINUX_KEYBOARD_DEVICE");
    if (!device || !*device)
        device = APP_KEY_INPUT_DEVICE;
    if (!*device)
        device = "/dev/input/by-path/platform-3f804000.i2c-event";
    fd_ = open(device, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    const char* map = std::getenv("FUSE_KEYMAP");
    std::ifstream in(map ? map : "/usr/share/keymaps/tca8418_keypad_m5stack_keymap.map");
    symbols_ = readSymbols(in);
}
DeviceKeyboard::~DeviceKeyboard() {
    if (fd_ >= 0)
        close(fd_);
}

static int deviceKey(int code) {
    if (code >= KEY_A && code <= KEY_L)
        return "asdfghjkl"[code - KEY_A];
    if (code >= KEY_Q && code <= KEY_P)
        return "qwertyuiop"[code - KEY_Q];
    if (code >= KEY_Z && code <= KEY_M)
        return "zxcvbnm"[code - KEY_Z];
    if (code >= KEY_1 && code <= KEY_0)
        return "1234567890"[code - KEY_1];
    switch (code) {
    case KEY_SPACE:
        return ' ';
    case KEY_ENTER:
        return zx::Enter;
    case KEY_LEFTSHIFT:
    case KEY_RIGHTSHIFT:
        return zx::Caps;
    case KEY_LEFTCTRL:
    case KEY_RIGHTCTRL:
        return zx::Symbol;
    case KEY_TAB:
        return zx::Tab;
    case KEY_LEFTALT:
    case KEY_RIGHTALT:
        return zx::Alt;
    case KEY_BACKSPACE:
    case KEY_DELETE:
        return zx::Erase;
    case KEY_LEFT:
        return zx::Left;
    case KEY_UP:
        return zx::Up;
    case KEY_RIGHT:
        return zx::Right;
    case KEY_DOWN:
        return zx::Down;
    case KEY_ESC:
        return zx::Escape;
    case KEY_SYSRQ:
        return zx::Capture;
    default:
        return 0;
    }
}
int DeviceKeyboard::translate(int code, bool printedSymbols) const {
    // TCA8418 SYM events follow the physical rows of the template keypad.
    // Older drivers use different event numbers, decoded by the installed map.
    if (printedSymbols) {
        if (code >= 183 && code <= 192)
            return "!@#$%^&*()"[code - 183];
        if (code >= 193 && code <= 202)
            return "~`_-+=[]{}"[code - 193];
        if (code >= 209 && code <= 217)
            return "\"<>\\|,./?"[code - 209];
        if (code >= 231 && code <= 233)
            return ";:'"[code - 231];
    }
    auto symbol = symbols_.find(code);
    return symbol != symbols_.end() ? symbol->second : deviceKey(code);
}

void DeviceKeyboard::poll(const KeyEvent& send, bool printedSymbols) {
    input_event ev;
    while (fd_ >= 0) {
        auto count = read(fd_, &ev, sizeof ev);
        if (count < 0 && errno == EINTR)
            continue;
        if (count < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
            break;
        if (count != sizeof ev) {
            close(fd_);
            fd_ = -1;
            send(0, zx::Lost, true);
            break;
        }
        if (ev.type == EV_SYN && ev.code == SYN_DROPPED) {
            dropped_ = true;
            send(0, zx::Lost, true);
        }
        else if (ev.type == EV_SYN && ev.code == SYN_REPORT)
            dropped_ = false;
        else if (!dropped_ && ev.type == EV_KEY && ev.value != 2) {
            send(ev.code, translate(ev.code, printedSymbols), ev.value == 1);
        }
    }
}
} // namespace platform
