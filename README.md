# Fuse ZX Spectrum

Fuse ZX Spectrum runs 48K, 128K, +2A and +3 Spectrum software on the Cardputer Zero’s 320 × 170 LCD. The same LVGL frontend runs inside the official template’s SDL desktop simulator.

![Spectrum colour test running on the emulated Z80](store/screenshots/spectrum.png)

## Install on Cardputer Zero

Download the `fuse-cardputer-arm64` artifact from a successful **Build and test** run and extract the Debian package. On the device, from the directory containing the package, run the following command.

```sh
sudo apt install --no-install-recommends ./fuse-emulator-cardputer_0.1.1-1_arm64.deb
```

Launch **Fuse ZX Spectrum** from APPLaunch. APT resolves libspectrum, ALSA, Fuse shared data and ROMs from the configured repositories. OpenSE BASIC provides a free replacement ROM. Installing Debian’s optional `spectrum-roms` package enables the original 128K editor and improves compatibility with software that calls Sinclair ROM routines. Choose **Machine → ZX Spectrum +2A** or **ZX Spectrum +3** to restart in that model. Both use the same four 16 KiB banks. Install `spectrum-roms` from Debian’s non-free component, or supply your own `plus3-0.rom`, `plus3-1.rom`, `plus3-2.rom` and `plus3-3.rom` in `/usr/share/spectrum-roms/` or a directory selected by `FUSE_ROM_DIR`. [Debian ROM package contents](https://packages.debian.org/trixie/all/spectrum-roms/filelist)

Disk formats that switch machines or require a peripheral ROM need the corresponding ROMs.

## Play

Short **Esc** opens the menu during play and goes back one level in menus. Hold **Esc** for 0.8 seconds to return to the launcher. In menus, use **F** for up, **X** for down, **Z** for back and **C** to select, all without Fn. Arrow keys and Enter also work. During emulation these letters type normally and Fn gives you the arrows. **Load file** browses directories, including mounted media reachable through the parent directory. Tapes, snapshots and supported disk images use Fuse’s file loader. **Recent files** retains the last eight paths.

| Control | Function |
| --- | --- |
| Letters, digits, Enter, Space | Spectrum keyboard |
| Shift / Ctrl | CAPS SHIFT / SYMBOL SHIFT |
| Cardputer SYM combinations | Translate printed SYM legends or use the installed device keymap |
| Backspace / arrows | Delete / Spectrum cursor chords |
| Arrows / Space in joystick mode | Direction / fire, for Kempston or Sinclair 1 |
| Alt + D | Cycle display mode |
| Alt + Up / Down | Pan by the configured step |
| Alt + T / C / B | Top, centre or bottom |
| Print Screen, or F12 on desktop | Save the LCD to Pictures/Screenshots |

**Keyboard & joystick** selects printed keycap legends or the installed device symbol map, switches joystick type or changes the shortcut modifier from Alt to Tab. The diagnostics page displays physical event codes, symbols and releases. Extended-mode punctuation uses its Spectrum keyboard legend and depends on the Spectrum software’s input mode.

Pixel accurate shows the central 170 lines at 1:1, with an initial offset of 11. Squished fits all 192 lines within 170. Zoomed uses the full width at 1.25× and initially centres the 170-line window at offset 35. Mode changes keep the machine running. **Save state** replaces one SZX slot atomically. User preferences, recent paths and the snapshot live under `$XDG_CONFIG_HOME/fuse-cardputer`, normally `~/.config/fuse-cardputer`.

## Build and test on x86-64 Linux

The desktop build uses GCC or Clang with C++17 support, CMake 3.31+, Ninja, GNU Make, pkg-config, Perl, Python 3, patch, flex and bison. Debian development dependencies include `libsdl2-dev libpng-dev libjpeg-dev libfreetype-dev libfmt-dev zlib1g-dev libspectrum-dev libglib2.0-dev libasound2-dev`. Provide `opense-basic` or `spectrum-roms` for runtime tests.

```sh
cmake --preset linux-x86-64
cmake --build --preset linux-x86-64-dbg
ctest --test-dir build/linux-x86-64 -C Debug --output-on-failure
build/linux-x86-64/Debug/fuse-cardputer build/linux-x86-64/spectrum-test-card.sna
```

The test-card generator produces an original machine-code program with empty screen RAM. It executes LDIR to paint the test patterns, then reads the Spectrum keyboard port. The simulator test checks the resulting pixels, FLASH, matrix releases on entering menus and losing focus, snapshot restoration, model selection, menu arrow shortcuts and missing-ROM handling, persisted viewport settings and long-Esc shutdown. To regenerate the four listing screenshots, run `SDL_VIDEODRIVER=dummy build/linux-x86-64/Debug/simulator_test build/linux-x86-64/spectrum-test-card.sna store/screenshots`.

## Core and CI

Debian’s Fuse packages provide separate SDL and GTK executables. The architecture-independent common package provides shared data. The repository carries the checksum-pinned, ROM-free Fuse 1.6.0 Debian source archive, the small frontend patch and the corresponding build instructions. The adapter calls Fuse’s startup and shutdown routines and advances its Z80/event loop until the next frame. Fuse owns machine timing, tape, snapshot, disk, sound and colour/FLASH decoding. LVGL owns the display. The application copies Fuse’s active display using precomputed nearest-neighbour coordinate maps. [Debian Fuse source](https://sources.debian.org/src/fuse-emulator/1.6.0%2Bdfsg1-2/) · [Common package contents](https://packages.debian.org/trixie/all/fuse-emulator-common/filelist)

ARM64 builds run on GitHub’s native ARM runner in Debian trixie, matching the distribution used by the Cardputer image. The official AppBuilder URL-dispatch workflow invokes SCons and requires an SDK layout. This CMake application uses AppBuilder’s other documented workflow, its native ARM packaging hooks, with the official pinned `pack-deb.sh` and the template’s `cp0-native` preset. CI installs target dependencies in the remote container, builds the binary, stages it with CMake and checks the actual Debian artifact. [AppBuilder ARM workflow](https://github.com/CardputerZero/AppBuilder/blob/fe26c8870df71108e4c239cfa6fb0fae77bcca98/.github/workflows/build-debs.yml) · [Packager](https://github.com/CardputerZero/AppBuilder/blob/fe26c8870df71108e4c239cfa6fb0fae77bcca98/scripts/pack-deb.sh)

## Troubleshooting

- **Blank LCD.** Inspect `/proc/fb` for `fb_st7789v`. The device backend discovers this entry. Set `LV_LINUX_FBDEV_DEVICE` to the verified LCD node to override discovery.
- **Keyboard or symbols.** The default evdev path is `/dev/input/by-path/platform-3f804000.i2c-event`. Use `LV_LINUX_KEYBOARD_DEVICE` to select another device. The app reads `/usr/share/keymaps/tca8418_keypad_m5stack_keymap.map` on startup. Use `FUSE_KEYMAP` to select a keymap matching your firmware and printed legends. Fn directions arrive as arrow events.
- **Missing ROM.** Check `/usr/share/spectrum-roms` or set `FUSE_ROM_DIR` to a directory with the relevant ROMs. Start from a terminal to see Fuse’s diagnostic.
- **Audio.** Check the default ALSA playback device and mixer. Fuse can run using its native timer when audio is unavailable. Toggle audio in the menu.
- **Launcher refresh.** If the package is installed and the entry is missing, restart APPLaunch with `sudo systemctl restart APPLaunch.service`.

The combined program is GPL-2.0-or-later. See LICENSE, third_party/fuse/COPYING and the upstream notices inside the source archive. Physical-device acceptance and publication status are recorded in PUBLISH.md.
