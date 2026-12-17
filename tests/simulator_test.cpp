// SPDX-License-Identifier: GPL-2.0-or-later
#include "asset_manager.h"
#include "core.h"
#include "desktop_simulator_frame.h"
#include "logger.h"
#include "screenshot_service.h"
#include "session.h"
#include <SDL.h>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <unistd.h>

namespace fs = std::filesystem;
int main(int argc, char** argv) {
    assert(argc >= 2);
    auto temp = fs::temp_directory_path() / ("fuse-simulator-" + std::to_string(getpid()));
    fs::create_directories(temp);
    const fs::path preferences = temp / "settings";
    auto media = temp / "media";
    fs::create_directory(media);
    fs::copy_file(argv[1], media / "card.sna");
    const unsigned char tapBlock[] = {3, 0, 0xff, 0x42, 0xbd};
    std::ofstream tape(media / "pulse.tap", std::ios::binary);
    tape.write(reinterpret_cast<const char*>(tapBlock), sizeof(tapBlock));
    tape.close();
    std::ofstream(preferences) << "audio 0\n";
    logger::Logger::init();
    lv_init();
    {
        app::AssetManager assets;
        app::Session* active = nullptr;
        app::DesktopSimulatorFrame desktop(assets, [&](int p, int k, bool down) { active->key(p, k, down); });
        assert(desktop.display());
        app::Session session(preferences);
        active = &session;
        assert(session.start((media / "card.sna").c_str()));
        auto frame = [&] {
            assert(desktop.process_events());
            assert(session.tick());
            lv_timer_handler();
        };
        auto frames = [&](int n) {
            while (n--)
                frame();
        };
        auto event = [&](SDL_Keycode key, bool down) {
            SDL_Event e{};
            e.type = down ? SDL_KEYDOWN : SDL_KEYUP;
            e.key.keysym.sym = key;
            e.key.keysym.scancode = SDL_GetScancodeFromKey(key);
            assert(SDL_PushEvent(&e) == 1);
            frame();
        };
        auto tap = [&](SDL_Keycode key) {
            event(key, true);
            event(key, false);
        };
        auto move = [&](int n) {
            while (n--)
                tap(SDLK_DOWN);
        };
        auto capture = [&](std::string name) {
            lv_refr_now(desktop.display());
            if (argc >= 3)
                assert(platform::screenshot::capture_active_screen(
                           (fs::path(argv[2]) / (name + ".png")).string())
                           .success);
        };
        frames(10);
        // The initial screen RAM was zero. The Z80 LDIR must have painted all eight bands.
        for (int i = 0; i < 8; ++i)
            assert((core_pixels[48][i * 32 + 1] & 7) == 7 - i);
        int flash = core_pixels[168][240];
        bool inverted = false;
        for (int i = 0; i < 35; ++i) {
            frame();
            inverted |= flash != core_pixels[168][240];
        }
        assert(inverted);
        capture("spectrum");
        event(SDLK_a, true);
        frames(3);
        assert(core_pixels[0][0] == 15);
        tap(SDLK_ESCAPE);
        capture("menu");
        tap(SDLK_RETURN);
        frames(3);
        assert(core_pixels[0][0] == 8);
        event(SDLK_a, false);
        event(SDLK_a, true);
        frames(3);
        assert(core_pixels[0][0] == 15);
        SDL_Event lost{};
        lost.type = SDL_WINDOWEVENT;
        lost.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
        assert(SDL_PushEvent(&lost) == 1);
        frames(3);
        assert(core_pixels[0][0] == 8);
        tap(SDLK_ESCAPE);
        move(4);
        tap(SDLK_RETURN);
        assert(fs::file_size(temp / "state.szx") > 100);
        tap(SDLK_ESCAPE);
        move(1);
        tap(SDLK_RETURN);
        frames(3); // Restore state.
        tap(SDLK_ESCAPE);
        move(6);
        tap(SDLK_RETURN);
        capture("display");
        tap(SDLK_RETURN);
        tap(SDLK_RETURN); // Switch to zoomed without resetting.
        tap(SDLK_ESCAPE);
        tap(SDLK_ESCAPE);
        event(SDLK_LALT, true);
        tap(SDLK_b);
        event(SDLK_LALT, false);
        zx::Settings read;
        read.load(preferences);
        assert(read.mode == zx::Mode::Zoomed && read.pan() == 70);
        tap(SDLK_ESCAPE);
        move(7);
        tap(SDLK_RETURN);
        capture("controls");
        move(3);
        tap(SDLK_RETURN);
        tap(SDLK_4);
        tap(SDLK_ESCAPE);
        tap(SDLK_ESCAPE);
        move(1);
        tap(SDLK_RETURN);
        move(1);
        tap(SDLK_RETURN); // Start 128K.
        assert(std::string(core_machine_name()).find("128") != std::string::npos);
        tap(SDLK_ESCAPE);
        move(2);
        tap(SDLK_RETURN);
        tap(SDLK_RETURN);
        frames(5);
        assert(std::string(core_machine_name()) == "48K");
        // Select a TAP in the browser, then exercise the upstream tape transport.
        tap(SDLK_ESCAPE);
        move(1);
        tap(SDLK_RETURN);
        move(2);
        tap(SDLK_RETURN);
        zx::Settings recent;
        recent.load(preferences);
        assert(recent.recent.front() == (media / "pulse.tap").string());
        tap(SDLK_ESCAPE);
        move(3);
        tap(SDLK_RETURN);
        *core_message = 0;
        assert(core_tape_rewind() == 0);
        assert(core_tape_toggle() == 0);
        assert(core_tape_toggle() == 0);
        tap(SDLK_ESCAPE);
        tap(SDLK_ESCAPE);
        event(SDLK_ESCAPE, true);
        SDL_Delay(850);
        assert(!session.tick());
    }
    lv_deinit();
    fs::remove_all(temp);
}
