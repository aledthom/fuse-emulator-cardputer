# Fuse Emulator for Cardputer Zero

Develop a native ZX Spectrum emulator for the Cardputer Zero using the Fuse emulation core and a new LVGL frontend.

## Application identity

- Debian package: fuse-emulator-cardputer
- GitHub repository: fuse-emulator-cardputer
- Launcher name: Fuse ZX Spectrum
- Preferred executable: fuse-cardputer
- Initial version: 0.1.0

## Official resources

Application template:
https://github.com/CardputerZero/Template

Official development and publishing skills:
https://github.com/CardputerZero/skill

AppBuilder and czdev:
https://github.com/CardputerZero/AppBuilder

Fuse upstream:
https://fuse-emulator.sourceforge.net/

Debian Fuse source packaging:
https://salsa.debian.org/berto/fuse-emulator.git

## Initialisation

Inspect the current project directory.

If the project has not already been initialised, use the official czdev new command or initialise it from the CardputerZero template.

Ensure the following official skills are available in .agents/skills:

- cardputer-zero-application
- cardputer-app-publish

Retrieve the complete skill directories, including scripts, assets and references, if they are missing.

Read and follow both skills throughout development.

Where skill instructions conflict with the current AppBuilder documentation, investigate and follow the current authoritative implementation.

Preserve the template's CMake presets, desktop simulator, application lifecycle and packaging infrastructure.

## Development environment constraints

The development machine is x86-64 Linux.

Do not install an ARM cross-compilation toolchain, ARM sysroot, Rust toolchain, Docker or other large development environments locally.

Do not install system packages or global tools without explicit approval.

Check existing tools and dependencies first.

Use the template's native desktop simulator for local development and testing:

```bash
cmake --preset linux-x86-64
cmake --build --preset linux-x86-64-dbg
```

Use GitHub Actions and the official CardputerZero AppBuilder infrastructure for ARM64 compilation and Debian packaging.

If additional target dependencies are required, configure them in the remote build environment using supported AppBuilder mechanisms.

Do not require a local ARM build.

## Emulator architecture

Create a new native LVGL frontend for Fuse, conceptually equivalent to the existing fuse-emulator-sdl and fuse-emulator-gtk packages.

Do not wrap the existing Fuse SDL executable.

Do not use SDL for native device display or keyboard input. SDL is acceptable as the template's desktop simulation backend.

Reuse existing compiled Debian packages and libraries wherever possible.

Investigate whether a compatible precompiled Fuse emulation core exists. If not, compile only the necessary Fuse source components.

Investigate upstream core/frontend separation and choose a suitable pinned Fuse version based on actual source architecture and dependency compatibility.

Reuse compatible system packages, including:

- fuse-emulator-common
- libspectrum runtime and development libraries
- ALSA
- zlib
- Other required shared libraries
- Appropriately licensed Spectrum ROM packages

Do not assume fuse-emulator-common contains a compiled emulation core.

Avoid rebuilding dependencies already available in compatible Debian repositories.

Do not require fuse-emulator-sdl or fuse-emulator-gtk at runtime.

Keep upstream Fuse modifications minimal and maintainable.

## Known device behaviour

The following command successfully runs the existing Fuse SDL application on the physical Cardputer Zero:

```bash
SDL_VIDEODRIVER=kmsdrm \
SDL_RENDER_DRIVER=software \
fuse-sdl
```

However, its menus are too small and some physical keyboard symbols are incorrectly mapped.

Use this as evidence that DRM/KMS works on the device, not as a requirement to retain SDL.

Follow the official application skill's framebuffer discovery and keyboard integration guidance. Do not hard-code /dev/fb0.

## Display

The Cardputer Zero LCD is 320×170.

The ZX Spectrum active display is 256×192, excluding borders.

Implement three switchable display modes.

### Pixel accurate

- Virtual resolution: 256×192.
- No scaling.
- Horizontally centred with 32-pixel margins.
- Vertical viewport: 170 pixels.
- Pan range: 0–22 pixels.
- Default pan offset: 11 pixels.

### Squished

- Resolution: 256×170.
- Horizontally centred.
- Compress the vertical axis only.
- Entire active display visible.
- No panning.

### Zoomed

- Virtual resolution: 320×240.
- Scale both axes by 1.25.
- Preserve the original 4:3 aspect ratio and square pixel proportions.
- Fill the entire LCD width.
- Vertical viewport: 170 pixels.
- Pan range: 0–70 pixels.
- Default pan offset: 35 pixels.

### Common requirements

- Nearest-neighbour scaling by default.
- Efficient rendering using persistent buffers and precomputed coordinate mappings where appropriate.
- Switch display modes without resetting the emulator.
- Configurable incremental vertical panning.
- Shortcuts for top, centre and bottom alignment.
- Persist display preferences.
- Hide Spectrum borders by default.
- Preserve Spectrum colours, FLASH attributes and emulation timing.
- Full-screen gameplay without permanent navigation bars.

Use LVGL for display presentation and menus, with a single owner of the physical display.

## Native interface

Create readable LVGL menus optimised for 320×170 and operated entirely with the physical keyboard.

Include:

- Resume emulation.
- Load games, tapes, snapshots and supported disk images.
- File browser and recent files.
- Tape controls.
- Save and load state.
- Display settings.
- Keyboard and joystick settings.
- Machine selection.
- Audio settings.
- Reset.
- Exit to launcher.

Follow the official application skill's navigation and escape-key conventions.

Use appropriately sized fonts and avoid unnecessary screen clutter.

## Keyboard input

Implement a dedicated translation layer between Cardputer keyboard events and the ZX Spectrum keyboard matrix.

Inspect the template input implementation and official keyboard mapping resources, including:

/usr/share/keymaps/tca8418_keypad_m5stack_keymap.map

Support:

- Letters and numbers.
- CAPS SHIFT.
- SYMBOL SHIFT.
- Printed punctuation and symbols.
- Cardputer function-layer combinations.
- Backspace and cursor keys.
- Correct key press and release handling.
- Simultaneous key combinations.
- Kempston and Sinclair joystick emulation.
- Configurable emulator shortcuts.

Separate gameplay input from LVGL menu navigation.

Ensure the template's navigation bindings do not consume normal Spectrum gameplay keys.

Release emulated keys when opening menus, changing input context or losing focus.

Provide a keyboard diagnostic screen or utility to assist with physical-device testing.

Do not assume the Fn key generates an independent evdev event.

## Emulation and audio

Preserve upstream Fuse emulation accuracy and timing.

Support at least Spectrum 48K and 128K.

Reuse upstream tape, snapshot, machine and peripheral functionality wherever practical.

Use native ALSA audio where supported.

Handle pausing and resuming without timing or audio synchronisation problems.

## Local testing

Build and test the x86-64 desktop simulator.

Implement automated tests for:

- All three display modes.
- Viewport calculations and panning.
- Keyboard matrix translation.
- Modifier combinations and key releases.
- Menu/gameplay input context switching.
- Settings persistence.
- Application lifecycle.

Ensure the desktop simulator supports loading and running actual Spectrum software, rather than merely demonstrating the menus.

Use appropriately licensed test software or ROMs.

Do not claim hardware testing that has not occurred.

## Remote ARM64 build

Prepare the project for the official CardputerZero AppBuilder CI workflow.

Configure app-builder.json and any required GitHub Actions workflows according to current official documentation.

Use supported remote build mechanisms for all ARM64 compilation.

After obtaining approval to create or push to the GitHub repository:

1. Push the application source.
2. Trigger the supported remote build workflow.
3. Monitor the build.
4. Investigate and resolve compilation or packaging failures.
5. Retrieve the generated arm64 Debian package.
6. Validate its architecture, dependencies, contents and launcher metadata.

If the official AppBuilder environment cannot provide a required target library, investigate a minimal custom CI solution rather than installing a local ARM toolchain.

## Packaging and store preparation

Follow both official CardputerZero skills.

Provide:

- Valid APPLaunch desktop entry.
- Terminal=false.
- Application-specific square PNG icon.
- Exactly four clean 320×170 application screenshots.
- Store metadata.
- PUBLISH.md.
- Correct Debian dependency declarations.
- Installation and troubleshooting documentation.
- GPL-compatible licensing and corresponding source availability.

The package must be installable using APT so dependencies can be resolved automatically.

Run the publishing skill's mandatory prepublish validation script against the actual ARM64 package.

Do not submit the application to the store before physical-device acceptance testing and explicit user approval.

After approval, use the current czdev publishing workflow and report the submission PR URL.

## Execution

Begin by inspecting the project, official skills, Fuse source architecture and existing development environment.

Record important architecture and dependency decisions.

Proceed with implementation, local compilation and automated testing. Do not stop after producing a plan.

Ask for approval only when necessary for system installations, external publication, credentials or other consequential actions.

The intended deliverable is a functioning native LVGL Fuse frontend, complete source repository and remotely built, store-compatible ARM64 Debian package.
