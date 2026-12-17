// SPDX-License-Identifier: GPL-2.0-or-later
#include "spectrum.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <unistd.h>

namespace zx {
int Settings::pan() const {
    return mode == Mode::Zoomed ? zoomPan : mode == Mode::Pixel ? pixelPan : 0;
}
int Settings::limit() const {
    return mode == Mode::Zoomed ? 70 : mode == Mode::Pixel ? 22 : 0;
}
void Settings::setPan(int value) {
    value = std::clamp(value, 0, limit());
    if (mode == Mode::Zoomed)
        zoomPan = value;
    if (mode == Mode::Pixel)
        pixelPan = value;
}
void Settings::remember(const std::string& path) {
    recent.erase(std::remove(recent.begin(), recent.end(), path), recent.end());
    recent.insert(recent.begin(), path);
    if (recent.size() > 8)
        recent.resize(8);
}
void Settings::load(const std::filesystem::path& file) {
    std::ifstream in(file);
    std::string line;
    recent.clear();
    while (std::getline(in, line)) {
        std::istringstream row(line);
        std::string name, path;
        int n;
        row >> name;
        if (name == "machine") {
            std::string id;
            if (row >> id)
                machine = id;
            continue;
        }
        if (name == "recent" && recent.size() < 8 && row >> std::quoted(path))
            recent.push_back(path);
        if (!(row >> n))
            continue;
        if (name == "mode" && n >= 0 && n <= 2)
            mode = static_cast<Mode>(n);
        if (name == "pixel")
            pixelPan = std::clamp(n, 0, 22);
        if (name == "zoom")
            zoomPan = std::clamp(n, 0, 70);
        if (name == "step")
            step = std::clamp(n, 1, 22);
        if (name == "joystick")
            joystick = std::clamp(n, 0, 2);
        if (name == "audio")
            audio = n != 0;
        if (name == "keymap")
            printedSymbols = n == 0;
        if (name == "tab")
            tabShortcuts = n != 0;
    }
}
bool Settings::save(const std::filesystem::path& file) const {
    std::error_code ec;
    std::filesystem::create_directories(file.parent_path(), ec);
    if (ec)
        return false;
    auto tmp = file.string() + "." + std::to_string(getpid()) + ".tmp";
    std::ofstream out(tmp);
    out << "machine " << machine << "\nmode " << int(mode) << "\npixel " << pixelPan
        << "\nzoom " << zoomPan << "\nstep " << step
        << "\njoystick " << joystick << "\naudio " << audio << "\nkeymap " << !printedSymbols << "\ntab "
        << tabShortcuts << '\n';
    for (const auto& path : recent)
        if (path.find('\n') == std::string::npos)
            out << "recent " << std::quoted(path) << '\n';
    out.close();
    if (out)
        std::filesystem::rename(tmp, file, ec);
    if (out && !ec)
        return true;
    std::filesystem::remove(tmp, ec);
    return false;
}

void Viewport::configure(const Settings& settings) {
    for (int i = 0; i < 320; ++i)
        x[i] = settings.mode == Mode::Zoomed ? i * 4 / 5 : i >= 32 && i < 288 ? i - 32 : -1;
    for (int i = 0; i < 170; ++i) {
        if (settings.mode == Mode::Squished)
            y[i] = (2 * i + 1) * 192 / 340;
        else if (settings.mode == Mode::Zoomed)
            y[i] = (i + settings.pan()) * 4 / 5;
        else
            y[i] = i + settings.pan();
    }
}
void Viewport::draw(const uint8_t (&pixels)[192][256], uint32_t* output) const {
    static const auto palette = [] {
        std::array<uint32_t, 16> colors{};
        for (int c = 0; c < 16; ++c) {
            unsigned v = c & 8 ? 255 : 192;
            colors[c] = 0xff000000 | ((c & 2) ? v << 16 : 0) | ((c & 4) ? v << 8 : 0) | ((c & 1) ? v : 0);
        }
        return colors;
    }();
    for (auto row : y)
        for (auto col : x)
            *output++ = col < 0 ? palette[0] : palette[pixels[row][col] & 15];
}

static std::vector<int> chord(int key, int joystick) {
    if (key >= Left && key <= Down) {
        const auto index = key - Left;
        if (joystick == 1)
            return {joyBase + index};
        if (joystick == 2)
            return {"6798"[index]};
        return {Caps, "5876"[index]};
    }
    if (key == ' ' && joystick)
        return {joystick == 1 ? joyBase + 4 : '0'};
    if (key >= 'A' && key <= 'Z')
        return {Caps, key - 'A' + 'a'};
    if (key == Erase)
        return {Caps, '0'};
    if (key == Tab)
        return {Caps, Symbol};
    if (key == Enter || key == Caps || key == Symbol || key == ' ' || (key >= '0' && key <= '9') ||
        (key >= 'a' && key <= 'z'))
        return {key};
    // Extended-mode legends use the same physical keys on a Spectrum keyboard.
    static const std::map<int, char> symbols = {
        {'!', '1'}, {'@', '2'}, {'#', '3'}, {'$', '4'}, {'%', '5'},  {'&', '6'}, {'\'', '7'}, {'(', '8'},
        {')', '9'}, {'_', '0'}, {'<', 'r'}, {'>', 't'}, {';', 'o'},  {'"', 'p'}, {'-', 'j'},  {'+', 'k'},
        {'=', 'l'}, {':', 'z'}, {'?', 'c'}, {'/', 'v'}, {'*', 'b'},  {',', 'n'}, {'.', 'm'},  {'[', 'y'},
        {']', 'u'}, {'{', 'f'}, {'}', 'g'}, {'^', 'h'}, {'\\', 'd'}, {'|', 's'}, {'~', 'a'},  {'`', 'x'}};
    auto found = symbols.find(key);
    return found == symbols.end() ? std::vector<int>{} : std::vector<int>{Symbol, found->second};
}
void Keyboard::event(int physical, int logical, bool down, int joystick) {
    if (down)
        held_.try_emplace(physical, chord(logical, joystick));
    else
        held_.erase(physical);
    sync();
}
void Keyboard::release() {
    held_.clear();
    sync();
}
void Keyboard::sync() {
    std::set<int> next;
    bool translatedSymbol = false;
    for (const auto& [id, keys] : held_) {
        next.insert(keys.begin(), keys.end());
        if (keys.size() == 2 && keys.front() == Symbol)
            translatedSymbol = true;
    }
    if (translatedSymbol)
        next.erase(Caps);
    for (auto key : active_)
        if (!next.count(key))
            sink_(key, false);
    for (auto key : next)
        if (!active_.count(key))
            sink_(key, true);
    active_.swap(next);
}
} // namespace zx
