// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace zx {
enum class Mode { Pixel, Squished, Zoomed };
enum Key { Enter = 256, Caps, Symbol, Left, Right, Up, Down, Erase, Escape, Alt, Tab, Capture, Lost };
constexpr int joyBase = 512;
struct Settings {
    std::string machine = "48";
    Mode mode = Mode::Pixel;
    int pixelPan = 11, zoomPan = 35, step = 4, joystick = 0;
    bool audio = true, tabShortcuts = false, printedSymbols = true;
    std::vector<std::string> recent;
    int pan() const;
    int limit() const;
    void setPan(int offset);
    void remember(const std::string& path);
    void load(const std::filesystem::path& file);
    bool save(const std::filesystem::path& file) const;
};

struct Viewport {
    std::array<int, 320> x;
    std::array<int, 170> y;
    void configure(const Settings& settings);
    void draw(const uint8_t (&pixels)[192][256], uint32_t* output) const;
};

// Keep each physical key's chord until its own release. Multiple chords can
// share a matrix key (e.g. ',' and '.' both hold SYMBOL SHIFT).
class Keyboard {
public:
    using Sink = void (*)(int, bool);
    explicit Keyboard(Sink sink) : sink_(sink) {
    }
    void event(int physical, int logical, bool down, int joystick);
    void release();

private:
    void sync();
    Sink sink_;
    std::map<int, std::vector<int>> held_;
    std::set<int> active_;
};
} // namespace zx
