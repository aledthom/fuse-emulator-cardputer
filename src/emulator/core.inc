/* SPDX-License-Identifier: GPL-2.0-or-later
 * Included in fuse.c to keep the upstream startup and shutdown routines private.
 */
#include "core.h"
extern unsigned long cardputer_frames;
int core_start(int argc, char** argv) {
    int status = fuse_init(argc, argv);
    fuse_progname = "fuse-cardputer";
    return status;
}
void core_frame(void) {
    unsigned long before = cardputer_frames;
    while (before == cardputer_frames && !fuse_exiting) {
        z80_do_opcodes();
        event_do_events();
    }
}
void core_stop(void) {
    fuse_end();
}
void core_pause(int paused) {
    if (paused)
        fuse_emulation_pause();
    else
        fuse_emulation_unpause();
}
void core_key(int key, int down) {
    if (down)
        keyboard_press(key);
    else
        keyboard_release(key);
}
void core_set_joystick(int mode) {
    settings_current.joystick_keyboard_output = mode == 1   ? JOYSTICK_TYPE_KEMPSTON
                                                : mode == 2 ? JOYSTICK_TYPE_SINCLAIR_1
                                                            : JOYSTICK_TYPE_NONE;
    settings_current.joy_kempston = mode == 1;
    periph_update();
}
void core_joystick(int button, int down) {
    joystick_press(JOYSTICK_KEYBOARD, button, down);
}
int core_load(const char* path) {
    return utils_open_file(path, 1, NULL);
}
int core_save(const char* path) {
    return snapshot_write(path);
}
int core_check_roms(const char* id) {
    if (!id || (strcmp(id, "plus2a") && strcmp(id, "plus3")))
        return 0;
    const char* banks[] = {settings_current.rom_plus3_0, settings_current.rom_plus3_1,
                           settings_current.rom_plus3_2, settings_current.rom_plus3_3};
    for (int i = 0; i < 4; ++i) {
        FILE* file = fopen(banks[i], "rb");
        int valid = file && !fseek(file, 0, SEEK_END) && ftell(file) == 16384;
        if (file)
            fclose(file);
        if (!valid) {
            snprintf(core_message, sizeof(core_message),
                     "Need plus3-%d.rom (16 KiB). Install spectrum-roms or supply all four +3 ROM banks.", i);
            return 1;
        }
    }
    return 0;
}
int core_machine(const char* id) {
    if (core_check_roms(id))
        return 1;
    libspectrum_machine previous = machine_current->machine;
    if (!machine_select_id(id))
        return 0;
    machine_select(previous);
    return 1;
}
const char* core_machine_id(void) {
    return machine_current->id;
}
const char* core_machine_name(void) {
    switch (machine_current->machine) {
    case LIBSPECTRUM_MACHINE_48: return "48K";
    case LIBSPECTRUM_MACHINE_128: return "128K";
    case LIBSPECTRUM_MACHINE_PLUS2A: return "+2A";
    case LIBSPECTRUM_MACHINE_PLUS3: return "+3";
    default: return libspectrum_machine_name(machine_current->machine);
    }
}
int core_reset(void) {
    return core_check_roms(machine_current->id) || machine_reset(1);
}
int core_tape_toggle(void) {
    return tape_present() ? tape_toggle_play(0) : 1;
}
int core_tape_rewind(void) {
    return tape_present() ? tape_rewind() : 1;
}
int core_tape_playing(void) {
    return tape_is_playing();
}
void core_audio(int enabled) {
    settings_current.sound = enabled;
}
