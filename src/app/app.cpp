/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 * SPDX-License-Identifier: MIT
 */
#include "app.h"
#include "asset_manager.h"
#include "logger.h"
#include "session.h"
#include <cstdlib>
#include <csignal>
#include <filesystem>
#include <fstream>
#if USE_DESKTOP
#include "desktop_simulator_frame.h"
#else
#include "spectrum_input.h"
#if APP_USE_DRM
#include "src/drivers/display/drm/lv_linux_drm.h"
#else
#include "src/drivers/display/fb/lv_linux_fbdev.h"
#endif
#endif

namespace app {
namespace {
volatile std::sig_atomic_t interrupted = 0;
void interrupt(int) {
    interrupted = 1;
}
std::filesystem::path preferences() {
    if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg && *xdg == '/')
        return std::filesystem::path(xdg) / "fuse-cardputer" / "settings";
    if (const char* home = std::getenv("HOME"); home && *home)
        return std::filesystem::path(home) / ".config" / "fuse-cardputer" / "settings";
    return std::filesystem::current_path() / "fuse-cardputer" / "settings";
}
#if !USE_DESKTOP
lv_display_t* deviceDisplay() {
#if APP_USE_DRM
    auto* display = lv_linux_drm_create();
    if (display && lv_linux_drm_set_file(display, APP_DRM_DEVICE, APP_DRM_CONNECTOR_ID) == LV_RESULT_OK)
        return display;
#else
    std::string path = APP_FRAMEBUFFER_DEVICE;
    if (const char* env = std::getenv("LV_LINUX_FBDEV_DEVICE"); env && *env)
        path = env;
    if (path.empty()) {
        std::ifstream devices("/proc/fb");
        int index;
        std::string driver;
        while (devices >> index >> driver)
            if (driver.find("fb_st7789v") != std::string::npos) {
                path = "/dev/fb" + std::to_string(index);
                break;
            }
    }
    if (path.empty()) {
        LOG_ERROR("ST7789V framebuffer missing from /proc/fb");
        return nullptr;
    }
    auto* display = lv_linux_fbdev_create();
    if (display && lv_linux_fbdev_set_file(display, path.c_str()) == LV_RESULT_OK)
        return display;
#endif
    if (display)
        lv_display_delete(display);
    return nullptr;
}
#endif
} // namespace
int Application::run(const char* media) {
    logger::Logger::init();
    logger::Logger::set_tag("fuse-cardputer");
    std::signal(SIGINT, interrupt);
    std::signal(SIGTERM, interrupt);
    lv_init();
    int status = 0;
    {
        Session* active = nullptr;
        auto input = [&active](int id, int key, bool down) {
            if (active)
                active->key(id, key, down);
        };
#if USE_DESKTOP
        AssetManager assets;
        DesktopSimulatorFrame simulator(assets, input);
        auto* display = simulator.display();
#else
        auto* display = deviceDisplay();
        platform::DeviceKeyboard keyboard;
        if (!keyboard.available()) {
            LOG_ERROR("Cannot open Cardputer keyboard");
            status = 1;
        }
#endif
        if (!display) {
            LOG_ERROR("Cannot open display");
            status = 1;
        }
        if (!status) {
            Session session(preferences());
            if (!session.start(media)) {
                LOG_ERROR("Fuse initialization failed. Check FUSE_ROM_DIR.");
                status = 1;
            }
            else {
                active = &session;
                while (!interrupted) {
#if USE_DESKTOP
                    if (!simulator.process_events())
                        break;
#else
                    keyboard.poll(input, session.printedSymbols());
                    if (!keyboard.available())
                        break;
#endif
                    if (!session.tick())
                        break;
                    lv_timer_handler();
                    lv_delay_ms(3);
                }
                active = nullptr;
            }
        }
#if !USE_DESKTOP
        if (display)
            lv_display_delete(display);
#endif
    }
    lv_deinit();
    return status;
}
} // namespace app
