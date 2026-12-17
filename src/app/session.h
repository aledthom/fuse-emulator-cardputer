// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "lvgl.h"
#include "spectrum.h"
#include <chrono>
#include <functional>
#include <optional>

namespace app {
class Session {
public:
    explicit Session(std::filesystem::path preferences);
    ~Session();
    bool start(const char* media);
    void key(int physical, int logical, bool down);
    bool tick();
    bool printedSymbols() const {
        return settings_.printedSymbols;
    }

private:
    enum class Page {
        Game,
        Menu,
        Files,
        Recent,
        Tape,
        Display,
        Controls,
        Machine,
        Audio,
        Diagnostics,
        Reset,
        Message
    };
    struct Item {
        std::string label;
        std::function<void()> action;
    };
    void show(Page page);
    void back();
    void rebuild();
    void renderMenu();
    void frame();
    void release();
    void changeDisplay(int command);
    void persist();
    void browse(const std::filesystem::path& dir);
    void load(const std::filesystem::path& path, bool remember);
    void saveState();
    void message(std::string text);
    void result(int status, const char* success, const char* fallback);
    void add(std::string label, std::function<void()> action);
    std::filesystem::path preferences_, directory_;
    zx::Settings settings_;
    zx::Keyboard keyboard_;
    zx::Viewport viewport_;
    std::set<int> pressedSinceFrame_, releaseAfterFrame_;
    std::array<uint32_t, 320 * 170> framebuffer_{};
    lv_obj_t* canvas_ = nullptr;
    lv_obj_t* panel_ = nullptr;
    Page page_ = Page::Game;
    std::vector<std::pair<Page, int>> history_;
    std::vector<Item> items_;
    std::string title_, footer_, message_, diagnostic_;
    int selected_ = 0;
    bool started_ = false, running_ = true, shortcut_ = false;
    std::optional<std::chrono::steady_clock::time_point> escape_;
};
} // namespace app
