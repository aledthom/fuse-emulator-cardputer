# Application Store publish record

## Package

| Field | Value |
| --- | --- |
| Package | fuse-emulator-cardputer |
| Version and architecture | 0.1.2, arm64 |
| Validated AppBuilder artifact | dist/fuse-emulator-cardputer_0.1.2-1_arm64.deb |
| Maintainer | aledthom &lt;36575630+aledthom@users.noreply.github.com&gt; |
| APPLaunch entry | /usr/share/APPLaunch/applications/fuse-emulator-cardputer.desktop |
| Executable | /usr/bin/fuse-cardputer |
| Desktop mode | Terminal=false |
| Packaged icon | /usr/share/APPLaunch/share/images/fuse-emulator-cardputer.png |

## Source and listing

The source owner and expected uploader is **aledthom**, with a GitHub noreply email. [Source repository](https://github.com/aledthom/fuse-emulator-cardputer)

**Fuse ZX Spectrum** uses the listing category **Emulators**. The requested share code is **FUSE**. The worldwide registry contained 399 assigned codes on 2026-12-17 and had no entry for FUSE. Verify availability at submission. The listing copy and permission flags are in app-builder.json. The 256 × 256 icon is in assets/images/fuse-emulator-cardputer.png. The listing uses five 320 × 170 images. The user supplied physical-device captures of Manic Miner gameplay, its title screen and the Spectrum +2A boot menu. The Main menu and Keyboard & joystick images come from the desktop simulator.

## Validated build

AppBuilder produced a 784,216-byte Debian package from commit `66f473902b5a967f81af157cd7c9f79622d583f8`. The SHA-256 of the downloaded .deb is `efe441c6b6b0263e01dc0ca92f5abad8e150310074650d66bd7a285b29bd82b1`. [Build and test run](https://github.com/aledthom/fuse-emulator-cardputer/actions/runs/50041017591) · [Download CI artifact](https://github.com/aledthom/fuse-emulator-cardputer/actions/runs/50041017591/artifacts/17109715768)

APT installed the package with its required `spectrum-roms` dependency on the native ARM64 CI runner. CI verified the four 16 KiB +3 ROM banks. Inspection of the downloaded payload confirmed an AArch64 executable, mode 0755 on the archive root, the launcher entry and the expected square PNG. The official prepublish check passed on this package.

Desktop simulator tests opened a new process with the saved preferences for 48K, 128K, +2A and +3. They also covered a 48K snapshot replacing the prior 128K preference and recovery to 48K when a saved +3 ROM bank is missing.

## Acceptance and submission

- [x] Local x86-64 compilation and simulator tests.
- [x] Five listing images verified, including byte-for-byte checks of the three supplied device captures.
- [x] ARM64 package retrieved, control fields, dependencies, executable and icon inspected, and the publishing skill’s actual-package check passed.
- [ ] Verify the 0.1.2 upgrade and last-machine startup on a physical Cardputer Zero.
- [ ] Complete device checks for launcher entry/return, key legends and simultaneous presses, audio, tape, snapshots, three viewport modes and long Esc.
- [ ] User approval to publish and submit.

After device acceptance and approval, run the official skill’s prepublish_check.py against the exact artifact, then submit with czdev publish and record the PR URL here. Status is **unsubmitted**.
