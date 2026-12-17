/* SPDX-License-Identifier: GPL-2.0-or-later
 * Included in fuse.c to keep the upstream startup and shutdown routines private.
 */
#include "core.h"
extern unsigned long cardputer_frames;
int core_start(int argc, char **argv) { int status = fuse_init(argc, argv); fuse_progname = "fuse-cardputer"; return status; }
void core_frame(void) {
  unsigned long before = cardputer_frames;
  while (before == cardputer_frames && !fuse_exiting) {
    z80_do_opcodes();
    event_do_events();
  }
}
void core_stop(void) { fuse_end(); }
void core_pause(int paused) {
  if (paused) fuse_emulation_pause(); else fuse_emulation_unpause();
}
void core_key(int key, int down) {
  if (down) keyboard_press(key); else keyboard_release(key);
}
void core_joystick(int mode, int button, int down) {
  settings_current.joystick_keyboard_output = mode == 1 ? JOYSTICK_TYPE_KEMPSTON : JOYSTICK_TYPE_SINCLAIR_1;
  joystick_press(JOYSTICK_KEYBOARD, button, down);
}
int core_load(const char *path) { return utils_open_file(path, 1, NULL); }
int core_save(const char *path) { return snapshot_write(path); }
int core_machine(const char *id) { return machine_select_id(id); }
const char *core_machine_name(void) { return machine_current->machine == LIBSPECTRUM_MACHINE_48 ? "48K" : libspectrum_machine_name(machine_current->machine); }
int core_reset(void) { return machine_reset(1); }
int core_tape_toggle(void) { return tape_present() ? tape_toggle_play(0) : 1; }
int core_tape_rewind(void) { return tape_present() ? tape_rewind() : 1; }
int core_tape_playing(void) { return tape_is_playing(); }
void core_audio(int enabled) { settings_current.sound = enabled; }
