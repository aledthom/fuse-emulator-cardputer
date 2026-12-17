/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "core.h"
#include "display.h"
#include <stdio.h>

unsigned long cardputer_frames;
uint8_t core_pixels[192][256];
char core_message[512];

static void plot_byte(int col, int y, unsigned data, unsigned ink, unsigned paper) {
    col -= DISPLAY_BORDER_WIDTH_COLS;
    y -= DISPLAY_BORDER_HEIGHT;
    if ((unsigned)col >= 32 || (unsigned)y >= 192)
        return;
    for (int bit = 0; bit < 8; bit++)
        core_pixels[y][col * 8 + bit] = (data & (128U >> bit)) ? ink : paper;
}
