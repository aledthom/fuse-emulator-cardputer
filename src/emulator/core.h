// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
int core_start(int argc, char** argv);
void core_frame(void);
void core_pause(int paused);
void core_stop(void);
void core_key(int key, int down);
void core_set_joystick(int mode);
void core_joystick(int button, int down);
int core_load(const char* path);
int core_save(const char* path);
int core_check_roms(const char* id);
int core_machine(const char* id);
const char* core_machine_id(void);
const char* core_machine_name(void);
int core_reset(void);
int core_tape_toggle(void);
int core_tape_rewind(void);
int core_tape_playing(void);
void core_audio(int enabled);
extern uint8_t core_pixels[192][256];
extern char core_message[512];
#ifdef __cplusplus
}
#endif
