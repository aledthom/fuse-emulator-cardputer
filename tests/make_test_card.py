#!/usr/bin/env python3
"""Generate an original 48K SNA. Its Z80 program paints a colour test card.
SPDX-License-Identifier: GPL-2.0-or-later
"""
from pathlib import Path
import sys

screen = bytearray(6912)
def pixel(x, y):
    offset = ((y & 192) << 5) + ((y & 7) << 8) + ((y & 56) << 2) + x // 8
    screen[offset] |= 128 >> (x % 8)

# A purpose-built pixel alphabet for the calibration labels.
glyphs = {
    'A': (14,17,17,31,17,17,17), 'B': (30,17,17,30,17,17,30),
    'C': (15,16,16,16,16,16,15), 'D': (30,17,17,17,17,17,30),
    'E': (31,16,16,30,16,16,31), 'F': (31,16,16,30,16,16,16),
    'I': (31,4,4,4,4,4,31), 'K': (17,18,20,24,20,18,17),
    'L': (16,16,16,16,16,16,31), 'M': (17,27,21,21,17,17,17),
    'N': (17,25,25,21,19,19,17), 'O': (14,17,17,17,17,17,14),
    'P': (30,17,17,30,16,16,16), 'R': (30,17,17,30,20,18,17),
    'S': (15,16,16,14,1,1,30), 'T': (31,4,4,4,4,4,4),
    'U': (17,17,17,17,17,17,14), 'X': (17,17,10,4,10,17,17),
    'Z': (31,1,2,4,8,16,31), '4': (2,6,10,18,31,2,2),
    '8': (14,17,17,14,17,17,14), ' ': (0,)*7,
}
def lettering(x, y, text, scale=1):
    for c in text:
        for row, bits in enumerate(glyphs[c]):
            for col in range(5):
                if bits & (16 >> col):
                    for dy in range(scale):
                        for dx in range(scale):
                            pixel(x+col*scale+dx, y+row*scale+dy)
        x += 6*scale

for cy in range(24):
    for cx in range(32):
        screen[6144+cy*32+cx] = 0x47
        if 5 <= cy <= 15:
            # EBU-style bands with a monochrome radial grid inset.
            color = (7,6,5,4,3,2,1,0)[cx//4]
            screen[6144+cy*32+cx] = 64 + 8*color + 7
        if 18 <= cy <= 20:
            screen[6144+cy*32+cx] = (7 if cx//4 % 2 else 71)
for y in range(40,128):
    for x in range(256):
        r2 = (x-128)**2 + (y-84)**2
        if 40**2 <= r2 < 41**2 or (r2 < 38**2 and (x==128 or y==84)):
            pixel(x,y)
for y in range(144,160):
    for x in range(256):
        if (x//(1+x//48))%2: pixel(x,y)
lettering(8,18,'SPECTRUM',2)
lettering(195,23,'ZX 48K')
lettering(8,133,'COLOUR BARS')
lettering(8,169,'PIXEL TEST')
for x in range(176,248): pixel(x,173)
screen[6144+21*32+30] |= 128  # FLASH timing probe

# DI; LD HL,8100; LD DE,4000; LD BC,1B00; LDIR. Then sample CAPS/A row
# at port FDFE and mirror A's active-low state into the first screen byte.
code = bytes.fromhex('f3 21 00 81 11 00 40 01 00 1b ed b0 01 fe fd ed 78 e6 01 3d 32 00 40 18 f3')
ram = bytearray(49152)
ram[0x4000:0x4000+len(code)] = code
ram[0x4100:0x4100+6912] = screen
ram[0xbffe:] = (0x8000).to_bytes(2,'little')
header = bytearray(27)
header[23:25] = (0xfffe).to_bytes(2,'little')
header[25] = 1
Path(sys.argv[1]).write_bytes(header+ram)
