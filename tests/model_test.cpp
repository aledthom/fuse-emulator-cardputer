// SPDX-License-Identifier: GPL-2.0-or-later
#include "spectrum.h"
#include "spectrum_input.h"
#include <cassert>
#include <algorithm>
#include <sstream>
#include <unistd.h>
using namespace zx;
static std::set<int> keys;
static void sink(int key, bool down) {
    if (down) {
        assert(!keys.count(key));
        keys.insert(key);
    }
    else {
        assert(keys.count(key));
        keys.erase(key);
    }
}
int main() {
    Settings s;
    Viewport view;
    for (auto mode : {Mode::Pixel, Mode::Squished, Mode::Zoomed}) {
        s.mode = mode;
        assert(s.pan() == (mode == Mode::Pixel ? 11 : mode == Mode::Zoomed ? 35 : 0));
        for (int pan = -2; pan <= s.limit() + 2; ++pan) {
            s.setPan(pan);
            view.configure(s);
            for (int x = 0; x < 320; ++x)
                assert(view.x[x] == (mode == Mode::Zoomed ? x * 4 / 5 : x >= 32 && x < 288 ? x - 32 : -1));
            for (int y = 0; y < 170; ++y) {
                int p = std::clamp(pan, 0, s.limit());
                assert(view.y[y] == (mode == Mode::Pixel    ? y + p
                                     : mode == Mode::Zoomed ? (y + p) * 4 / 5
                                                            : (2 * y + 1) * 192 / 340));
            }
        }
    }
    Keyboard kb(sink);
    for (char c : std::string("abcdefghijklmnopqrstuvwxyz0123456789")) {
        kb.event(9, c, true, 0);
        assert(keys == std::set<int>{c});
        kb.event(9, 0, false, 0);
        assert(keys.empty());
    }
    kb.event(1, Caps, true, 0);
    kb.event(2, 'a', true, 0);
    assert((keys == std::set<int>{Caps, 'a'}));
    kb.event(2, 0, false, 0);
    kb.event(3, '!', true, 0);
    assert((keys == std::set<int>{Symbol, '1'}));
    kb.event(4, '.', true, 0);
    kb.event(3, 0, false, 0);
    assert((keys == std::set<int>{Symbol, 'm'}));
    kb.event(4, 0, false, 0);
    assert(keys == std::set<int>{Caps});
    kb.release();
    kb.event(5, Erase, true, 0);
    kb.event(6, Left, true, 0);
    assert((keys == std::set<int>{Caps, '0', '5'}));
    kb.release();
    kb.event(7, Right, true, 1);
    kb.event(8, ' ', true, 1);
    assert((keys == std::set<int>{joyBase + 1, joyBase + 4}));
    kb.release();
    kb.event(1, '6', true, 2);
    kb.event(2, Left, true, 2);
    kb.event(1, '6', false, 2);
    assert(keys == std::set<int>{'6'});
    kb.release();
    assert(keys.empty());
    platform::DeviceKeyboard device;
    assert(device.translate(216, true) == '/' && device.translate(231, true) == ';' &&
           device.translate(183, true) == '!');
    std::istringstream map("# device map\nkeycode 183 = exclam # !\nkeycode 92 = slash\n");
    auto symbols = platform::DeviceKeyboard::readSymbols(map);
    assert(symbols[183] == '!' && symbols[92] == '/');
    auto file =
        std::filesystem::temp_directory_path() / ("fuse-model-" + std::to_string(getpid())) / "settings";
    s.mode = Mode::Zoomed;
    s.zoomPan = 56;
    s.step = 8;
    s.audio = false;
    s.tabShortcuts = true;
    s.joystick = 2;
    s.remember("/a test \"file\".tap");
    assert(s.save(file));
    Settings read;
    read.load(file);
    assert(read.mode == s.mode && read.pan() == 56 && read.step == 8 && !read.audio);
    assert(read.tabShortcuts && read.joystick == 2 && read.recent == s.recent);
    std::filesystem::remove(file);
    std::filesystem::remove(file.parent_path());
}
