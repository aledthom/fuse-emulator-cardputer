// SPDX-License-Identifier: GPL-2.0-or-later
#include "session.h"
#include "core.h"
#include "screenshot_service.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstdio>
#include <unistd.h>

namespace fs = std::filesystem;
namespace app {
namespace {
const char* modes[] = {"Pixel accurate", "Squished", "Zoomed"};
const char* joysticks[] = {"Keyboard", "Kempston", "Sinclair 1"};
void sendKey(int key, bool down) {
    if (key >= zx::joyBase)
        core_joystick(key - zx::joyBase, down);
    else
        core_key(key, down);
}
lv_obj_t* box(lv_obj_t* parent, int x, int y, int width, int height, unsigned rgb) {
    auto* obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_size(obj, width, height);
    lv_obj_set_style_bg_color(obj, lv_color_hex(rgb), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    return obj;
}
void label(lv_obj_t* parent,
           int x,
           int y,
           int width,
           const std::string& text,
           const lv_font_t* font,
           unsigned color,
           bool wrap = false) {
    auto* obj = lv_label_create(parent);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_width(obj, width);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
    lv_label_set_long_mode(obj, wrap ? LV_LABEL_LONG_WRAP : LV_LABEL_LONG_DOT);
    lv_label_set_text(obj, text.c_str());
}
std::string keyName(int logical) {
    if (logical >= 32 && logical <= 126)
        return std::string(1, char(logical));
    static const std::map<int, std::string> names = {{zx::Enter, "Enter"},
                                                     {zx::Caps, "CAPS SHIFT"},
                                                     {zx::Symbol, "SYMBOL SHIFT"},
                                                     {zx::Left, "Left"},
                                                     {zx::Right, "Right"},
                                                     {zx::Up, "Up"},
                                                     {zx::Down, "Down"},
                                                     {zx::Erase, "Backspace"},
                                                     {zx::Alt, "Alt"},
                                                     {zx::Tab, "Tab"}};
    auto p = names.find(logical);
    return p == names.end() ? "Unmapped" : p->second;
}
bool supported(fs::path path) {
    auto ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return std::tolower(c); });
    static const std::set<std::string> types = {".tap",
                                                ".tzx",
                                                ".pzx",
                                                ".csw",
                                                ".sna",
                                                ".szx",
                                                ".z80",
                                                ".dsk",
                                                ".udi",
                                                ".trd",
                                                ".scl",
                                                ".mgt",
                                                ".fdi",
                                                ".rzx",
                                                ".gz",
                                                ".bz2"};
    return types.count(ext);
}
} // namespace

Session::Session(fs::path preferences) : preferences_(std::move(preferences)), keyboard_(sendKey) {
    settings_.load(APP_CONFIG_FILE);
    settings_.load(preferences_);
    const char* home = std::getenv("HOME");
    directory_ = home && *home ? fs::path(home) : fs::current_path();
}
Session::~Session() {
    if (started_) {
        release();
        core_stop();
    }
    if (panel_)
        lv_obj_delete(panel_);
    if (canvas_)
        lv_obj_delete(canvas_);
}
bool Session::start(const char* media) {
    const char* romEnv = std::getenv("FUSE_ROM_DIR");
    fs::path roms = romEnv ? romEnv : "/usr/share/spectrum-roms";
    std::vector<std::string> args{
        "fuse-cardputer", "--machine", "48", settings_.audio ? "--sound" : "--no-sound"};
    auto rom = [&](std::string opt, std::string original, const char* fallback = nullptr) {
        auto path = roms / original;
        if (fallback && !fs::exists(path)) {
            path = roms / fallback;
            if (romEnv && !fs::exists(path)) {
                fs::path system = "/usr/share/spectrum-roms";
                path = fs::exists(system / original) ? system / original : system / fallback;
            }
        }
        args.push_back("--rom-" + opt);
        args.push_back(path.string());
    };
    rom("48", "48.rom", "opense.rom");
    rom("128-0", "128-0.rom", "opense-stub.rom");
    rom("128-1", "128-1.rom", "opense.rom");
    for (int i = 0; i < 4; ++i) {
        auto bank = std::to_string(i);
        auto filename = "plus3-" + bank + ".rom";
        rom("plus2a-" + bank, filename);
        rom("plus3-" + bank, filename);
    }
    std::vector<char*> argv;
    for (auto& arg : args)
        argv.push_back(arg.data());
    argv.push_back(nullptr);
    if (core_start(static_cast<int>(args.size()), argv.data()))
        return false;
    started_ = true;
    auto* screen = lv_screen_active();
    lv_obj_remove_style_all(screen);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    canvas_ = lv_canvas_create(screen);
    lv_canvas_set_buffer(canvas_, framebuffer_.data(), 320, 170, LV_COLOR_FORMAT_XRGB8888);
    viewport_.configure(settings_);
    // Start from a working 48K machine so a stale preference or missing ROM
    // can be reported in the UI without preventing startup.
    if (settings_.machine != core_machine_id() && core_machine(settings_.machine.c_str())) {
        std::string error = *core_message ? core_message : "Machine unavailable";
        persist();
        if (!media)
            message("Started in 48K. " + error);
    }
    core_set_joystick(settings_.joystick);
    if (media)
        load(fs::absolute(media), true);
    return true;
}
void Session::persist() {
    settings_.machine = core_machine_id();
    if (!settings_.save(preferences_))
        message("Could not write preferences to " + preferences_.string());
}
void Session::release() {
    keyboard_.release();
    pressedSinceFrame_.clear();
    releaseAfterFrame_.clear();
    shortcut_ = false;
    escape_.reset();
}
void Session::show(Page target) {
    release();
    if (target == Page::Game) {
        if (page_ != Page::Game)
            core_pause(0);
        history_.clear();
    }
    else {
        if (page_ == Page::Game)
            core_pause(1);
        history_.push_back({page_, selected_});
    }
    page_ = target;
    selected_ = 0;
    rebuild();
}
void Session::back() {
    if (page_ == Page::Game) {
        show(Page::Menu);
        return;
    }
    if (history_.empty() || history_.back().first == Page::Game) {
        show(Page::Game);
        return;
    }
    release();
    page_ = history_.back().first;
    selected_ = history_.back().second;
    history_.pop_back();
    rebuild();
}
void Session::add(std::string name, std::function<void()> action) {
    items_.push_back({std::move(name), std::move(action)});
}
void Session::message(std::string text) {
    message_ = std::move(text);
    show(Page::Message);
}
void Session::result(int status, const char* success, const char* fallback) {
    if (status)
        message(*core_message ? core_message : fallback);
    else if (success)
        message(success);
    else
        show(Page::Game);
}
void Session::load(const fs::path& path, bool remember) {
    *core_message = 0;
    if (core_load(path.c_str())) {
        message(*core_message ? core_message : "Could not load file");
        return;
    }
    core_set_joystick(settings_.joystick);
    if (remember) {
        settings_.remember(path.string());
        directory_ = path.parent_path();
    }
    show(Page::Game);
    persist();
}
void Session::saveState() {
    std::error_code ec;
    fs::create_directories(preferences_.parent_path(), ec);
    auto state = preferences_.parent_path() / "state.szx";
    auto tmp = state.string() + "." + std::to_string(getpid()) + ".szx";
    *core_message = 0;
    if (ec || core_save(tmp.c_str())) {
        fs::remove(tmp, ec);
        message(*core_message ? core_message : "Could not write snapshot");
        return;
    }
    fs::rename(tmp, state, ec);
    if (ec) {
        message(ec.message());
        fs::remove(tmp, ec);
    }
    else
        message("Snapshot saved");
}
void Session::browse(const fs::path& dir) {
    directory_ = dir;
    selected_ = 0;
    rebuild();
}
void Session::changeDisplay(int command) {
    switch (command) {
    case 'd':
        settings_.mode = zx::Mode((int(settings_.mode) + 1) % 3);
        break;
    case zx::Up:
        settings_.setPan(settings_.pan() - settings_.step);
        break;
    case zx::Down:
        settings_.setPan(settings_.pan() + settings_.step);
        break;
    case 't':
        settings_.setPan(0);
        break;
    case 'c':
        settings_.setPan(settings_.limit() / 2);
        break;
    case 'b':
        settings_.setPan(settings_.limit());
        break;
    }
    viewport_.configure(settings_);
    persist();
    if (page_ != Page::Game)
        rebuild();
}
void Session::rebuild() {
    if (panel_) {
        lv_obj_delete(panel_);
        panel_ = nullptr;
    }
    if (page_ == Page::Game) {
        lv_obj_remove_flag(canvas_, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_obj_add_flag(canvas_, LV_OBJ_FLAG_HIDDEN);
    items_.clear();
    footer_ = "F/X  move     Z  back     C  select";
    auto link = [this](const char* text, Page target) { add(text, [this, target] { show(target); }); };
    switch (page_) {
    case Page::Menu:
        title_ = "Fuse ZX Spectrum";
        add("Resume emulation", [this] { show(Page::Game); });
        link("Load file", Page::Files);
        link("Recent files", Page::Recent);
        link("Tape controls", Page::Tape);
        add("Save state", [this] { saveState(); });
        add("Load state", [this] { load(preferences_.parent_path() / "state.szx", false); });
        link("Display", Page::Display);
        link("Keyboard & joystick", Page::Controls);
        link("Machine", Page::Machine);
        link("Audio", Page::Audio);
        link("Reset machine", Page::Reset);
        add("Exit to launcher", [this] { running_ = false; });
        break;
    case Page::Files: {
        title_ = directory_.filename().string();
        if (title_.empty())
            title_ = "/";
        add("..  Parent directory", [this] { browse(directory_.parent_path()); });
        std::vector<std::pair<bool, fs::path>> paths;
        std::error_code ec;
        fs::directory_iterator it(directory_, ec), end;
        while (!ec && it != end) {
            auto path = it->path();
            std::error_code typeError;
            bool folder = it->is_directory(typeError);
            if (path.filename().string().front() != '.' &&
                (folder || (it->is_regular_file(typeError) && supported(path))))
                paths.emplace_back(!folder, path);
            it.increment(ec);
        }
        if (ec)
            footer_ = ec.message();
        std::sort(paths.begin(), paths.end());
        for (auto& [file, path] : paths) {
            if (file)
                add(path.filename().string(), [this, p = path] { load(p, true); });
            else
                add(path.filename().string() + "/", [this, p = path] { browse(p); });
        }
        break;
    }
    case Page::Recent:
        title_ = "Recent files";
        for (auto& p : settings_.recent)
            add(fs::path(p).filename().string(), [this, p] { load(p, true); });
        if (items_.empty())
            message_ = "Files you load appear here.";
        break;
    case Page::Tape:
        title_ = "Tape transport";
        add(core_tape_playing() ? "Stop tape" : "Play tape", [this] {
            *core_message = 0;
            result(core_tape_toggle(), nullptr, "Load a tape first");
        });
        add("Rewind tape", [this] {
            *core_message = 0;
            result(core_tape_rewind(), "Tape rewound", "Load a tape first");
        });
        break;
    case Page::Display: {
        title_ = "Display";
        add("Mode     " + std::string(modes[int(settings_.mode)]), [this] { changeDisplay('d'); });
        add("Pan step     " + std::to_string(settings_.step) + " px", [this] {
            settings_.step = settings_.step >= 16 ? 1 : std::min(settings_.step * 2, 16);
            persist();
            rebuild();
        });
        if (settings_.limit()) {
            add("Pan up     " + std::to_string(settings_.pan()) + " px", [this] { changeDisplay(zx::Up); });
            add("Pan down", [this] { changeDisplay(zx::Down); });
            add("Align top", [this] { changeDisplay('t'); });
            add("Centre vertically", [this] { changeDisplay('c'); });
            add("Align bottom", [this] { changeDisplay('b'); });
        }
        break;
    }
    case Page::Controls:
        title_ = "Keyboard & joystick";
        add("Arrows     " + std::string(joysticks[settings_.joystick]), [this] {
            settings_.joystick = (settings_.joystick + 1) % 3;
            core_set_joystick(settings_.joystick);
            persist();
            rebuild();
        });
        add("Shortcut key     " + std::string(settings_.tabShortcuts ? "Tab" : "Alt"), [this] {
            settings_.tabShortcuts = !settings_.tabShortcuts;
            persist();
            rebuild();
        });
        add("Symbols     " + std::string(settings_.printedSymbols ? "Printed legends" : "Device keymap"),
            [this] {
                settings_.printedSymbols = !settings_.printedSymbols;
                persist();
                rebuild();
            });
        link("Keyboard diagnostics", Page::Diagnostics);
        add("View bindings", [this] {
            message("Shift: CAPS   Ctrl: SYMBOL\nJoystick fire: Space\nShortcut + D: display mode\n+ "
                    "Up/Down: pan   + T/C/B: align");
        });
        break;
    case Page::Diagnostics:
        title_ = "Keyboard diagnostics";
        message_ =
            diagnostic_.empty() ? "Press a physical key to inspect its code and translation." : diagnostic_;
        footer_ = "Esc  back";
        break;
    case Page::Machine: {
        title_ = "Machine";
        static const std::pair<const char*, const char*> models[] = {
            {"48", "48K"}, {"128", "128K"}, {"plus2a", "+2A"}, {"plus3", "+3"}};
        for (auto model : models)
            add(std::string("ZX Spectrum ") + model.second, [this, id = model.first] {
                *core_message = 0;
                int status = core_machine(id);
                result(status, nullptr, "ROM unavailable");
                if (!status)
                    persist();
            });
        footer_ = "C / Enter  restart on selected model";
        break;
    }
    case Page::Audio:
        title_ = "Audio";
        add(std::string("ALSA output     ") + (settings_.audio ? "On" : "Off"), [this] {
            settings_.audio = !settings_.audio;
            core_audio(settings_.audio);
            persist();
            rebuild();
        });
        break;
    case Page::Reset:
        title_ = "Reset machine?";
        add("Keep playing", [this] { show(Page::Game); });
        add("Reset and clear RAM", [this] {
            *core_message = 0;
            result(core_reset(), nullptr, "Reset failed");
        });
        break;
    case Page::Message:
        title_ = "Fuse ZX Spectrum";
        footer_ = "Z / Esc  return";
        break;
    case Page::Game:
        break;
    }
    renderMenu();
}
void Session::renderMenu() {
    if (panel_)
        lv_obj_delete(panel_);
    panel_ = box(lv_screen_active(), 0, 0, 320, 170, 0x101720);
    box(panel_, 0, 0, 320, 32, 0x202c38);
    box(panel_, 0, 0, 4, 32, 0x72dcc7);
    label(panel_, 12, 5, 241, title_, &lv_font_montserrat_18, 0xf0f2ef);
    label(panel_, 253, 9, 64, core_machine_name(), &lv_font_montserrat_12, 0x99c8c3);
    if (items_.empty())
        label(panel_, 12, 44, 294, message_, &lv_font_montserrat_14, 0xe0e7ec, true);
    else {
        selected_ = std::clamp(selected_, 0, int(items_.size()) - 1);
        const int first = std::min(selected_ / 4 * 4, std::max(0, int(items_.size()) - 4));
        for (int i = first; i < int(items_.size()) && i < first + 4; ++i) {
            const int y = 35 + (i - first) * 28;
            const bool selected = i == selected_;
            if (selected)
                box(panel_, 6, y, 308, 26, 0x275059);
            label(panel_,
                  15,
                  y + 3,
                  290,
                  items_[i].label,
                  &lv_font_montserrat_16,
                  selected ? 0xffffff : 0xc8d1d8);
        }
    }
    box(panel_, 0, 149, 320, 1, 0x34404c);
    bool paged = items_.size() > 4;
    label(panel_, 10, 153, paged ? 262 : 302, footer_, &lv_font_montserrat_12, 0xacbbc5);
    if (paged) {
        std::string position = std::to_string(selected_ + 1) + "/" + std::to_string(items_.size());
        label(panel_, 273, 153, 46, position, &lv_font_montserrat_12, 0x99c8c3);
    }
}
void Session::key(int physical, int logical, bool down) {
    if (logical == zx::Lost) {
        release();
        return;
    }
    if (logical == zx::Capture) {
        if (down)
            platform::screenshot::capture_active_screen();
        return;
    }
    if (logical == zx::Escape) {
        if (down && !escape_)
            escape_ = std::chrono::steady_clock::now();
        if (!down && escape_) {
            if (std::chrono::steady_clock::now() - *escape_ >= std::chrono::milliseconds(800))
                running_ = false;
            else
                back();
            escape_.reset();
        }
        return;
    }
    if (page_ == Page::Game) {
        if (logical == (settings_.tabShortcuts ? zx::Tab : zx::Alt)) {
            shortcut_ = down;
            return;
        }
        if (shortcut_ && down) {
            if (logical == 'd' || logical == zx::Up || logical == zx::Down || logical == 't' ||
                logical == 'c' || logical == 'b')
                changeDisplay(logical);
            return;
        }
        // SDL and evdev may deliver both edges between two Z80 frames.
        if (!down && pressedSinceFrame_.count(physical)) {
            releaseAfterFrame_.insert(physical);
        }
        else {
            if (down) {
                pressedSinceFrame_.insert(physical);
                releaseAfterFrame_.erase(physical);
            }
            keyboard_.event(physical, logical, down, settings_.joystick);
        }
    }
    else if (page_ == Page::Diagnostics) {
        diagnostic_ = "Code " + std::to_string(physical) + (down ? "   pressed" : "   released") + "\n" +
                      keyName(logical);
        rebuild();
    }
    else if (down) {
        if (logical == zx::Left || logical == 'z')
            back();
        else if (logical == zx::Up || logical == zx::Down || logical == 'f' || logical == 'x') {
            selected_ += (logical == zx::Up || logical == 'f') ? -1 : 1;
            renderMenu();
        }
        else if (logical == zx::Enter || logical == zx::Right || logical == 'c') {
            if (!items_.empty()) {
                auto action = items_[selected_].action;
                action();
            }
            else
                back();
        }
    }
}
void Session::frame() {
    core_frame();
    // RZX playback can load a new machine between user-initiated file loads.
    if (settings_.machine != core_machine_id())
        persist();
    for (auto id : releaseAfterFrame_)
        keyboard_.event(id, 0, false, settings_.joystick);
    releaseAfterFrame_.clear();
    pressedSinceFrame_.clear();
    viewport_.draw(core_pixels, framebuffer_.data());
    lv_obj_invalidate(canvas_);
}
bool Session::tick() {
    if (escape_ && std::chrono::steady_clock::now() - *escape_ >= std::chrono::milliseconds(800))
        running_ = false;
    if (running_ && page_ == Page::Game)
        frame();
    return running_;
}
} // namespace app
