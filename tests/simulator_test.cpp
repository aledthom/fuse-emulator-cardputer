// SPDX-License-Identifier: GPL-2.0-or-later
#include "asset_manager.h"
#include "core.h"
#include "desktop_simulator_frame.h"
#include "logger.h"
#include "screenshot_service.h"
#include "session.h"
#include <SDL.h>
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

// Read Fuse's active-low Spectrum keyboard matrix.
extern "C" uint8_t keyboard_read(uint8_t row);

namespace fs = std::filesystem;
int main(int argc, char** argv) {
    assert(argc >= 2);
    if (argc == 4 && std::string(argv[1]) == "--boot") {
        logger::Logger::init();
        lv_init();
        {
            app::AssetManager assets;
            app::DesktopSimulatorFrame desktop(assets, [](int, int, bool) {});
            assert(desktop.display());
            app::Session session(argv[2]);
            assert(session.start(nullptr));
            assert(std::string(core_machine_id()) == argv[3]);
        }
        lv_deinit();
        return 0;
    }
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
    const char* romDir = std::getenv("FUSE_ROM_DIR");
    fs::path installed = romDir ? romDir : "/usr/share/spectrum-roms";
    auto roms = temp / "roms";
    fs::create_directory(roms);
    for (auto name : {"48.rom", "128-0.rom", "128-1.rom", "opense.rom", "opense-stub.rom"})
        if (fs::exists(installed / name))
            fs::copy_file(installed / name, roms / name);

    for (int i = 0; i < 4; ++i) {
        auto name = "plus3-" + std::to_string(i) + ".rom";
        fs::copy_file(installed / name, roms / name);
    }
    assert(setenv("FUSE_ROM_DIR", roms.c_str(), 1) == 0);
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
        auto verifyRelaunch = [&](const char* expected) {
            std::string option = "--boot", file = preferences.string(), machine = expected;
            char* args[] = {argv[0], option.data(), file.data(), machine.data(), nullptr};
            pid_t child;
            assert(posix_spawn(&child, argv[0], nullptr, nullptr, args, environ) == 0);
            int status;
            assert(waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 0);
        };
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
        struct MatrixKey {
            SDL_Keycode key;
            uint8_t row, bit;
        };
        for (MatrixKey letter : {MatrixKey{SDLK_f, 0xfd, 8}, {SDLK_z, 0xfe, 2},
                                 {SDLK_x, 0xfe, 4}, {SDLK_c, 0xfe, 8}}) {
            event(letter.key, true);
            assert(!(keyboard_read(letter.row) & letter.bit));
            event(letter.key, false);
            assert(keyboard_read(letter.row) & letter.bit);
        }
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
        verifyRelaunch("128");
        tap(SDLK_ESCAPE);
        move(2);
        tap(SDLK_RETURN);
        tap(SDLK_RETURN);
        frames(5);
        assert(std::string(core_machine_name()) == "48K");
        verifyRelaunch("48");  // Loading the recent snapshot switched models.
        auto machineMenu = [&] {
            tap(SDLK_ESCAPE);
            for (int i = 0; i < 9; ++i)
                tap(SDLK_x);
            tap(SDLK_f);  // Audio -> Machine.
            tap(SDLK_c);
        };
        auto bank = roms / "plus3-2.rom";
        fs::rename(bank, roms / "saved.rom");
        machineMenu();
        tap(SDLK_x);
        tap(SDLK_x);
        tap(SDLK_c);  // Try +2A without bank 2.
        assert(std::string(core_message).find("plus3-2.rom") != std::string::npos);
        tap(SDLK_z);
        std::ofstream(bank).put(0);
        tap(SDLK_x);
        *core_message = 0;
        tap(SDLK_c);  // Try +3 with a short bank.
        assert(std::string(core_message).find("16 KiB") != std::string::npos);
        tap(SDLK_z);
        tap(SDLK_z);
        tap(SDLK_z);
        frames(3);
        assert(std::string(core_machine_name()) == "48K");
        for (int i = 0; i < 8; ++i)
            assert((core_pixels[48][i * 32 + 1] & 7) == 7 - i);

        fs::rename(roms / "saved.rom", bank);
        machineMenu();
        move(2);
        tap(SDLK_c);
        frames(5);
        assert(std::string(core_machine_name()) == "+2A");
        verifyRelaunch("plus2a");
        auto snapshot = temp / "plus2a.szx";
        assert(core_save(snapshot.c_str()) == 0);
        machineMenu();
        move(3);
        tap(SDLK_c);
        frames(5);
        assert(std::string(core_machine_name()) == "+3");
        verifyRelaunch("plus3");
        fs::rename(bank, roms / "saved.rom");
        verifyRelaunch("48");  // Saved +3 is unavailable, recover to 48K.
        assert(core_load(snapshot.c_str()) != 0);
        assert(std::string(core_machine_name()) == "+3");
        fs::rename(roms / "saved.rom", bank);
        assert(core_load(snapshot.c_str()) == 0);
        assert(std::string(core_machine_name()) == "+2A");
        assert(core_load((media / "card.sna").c_str()) == 0);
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
