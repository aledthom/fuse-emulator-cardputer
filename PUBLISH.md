# Application Store publish record

## Package

| Field | Value |
| --- | --- |
| Package | fuse-emulator-cardputer |
| Version and architecture | 0.1.2, arm64 |
| Validated AppBuilder artifact | dist/fuse-emulator-cardputer_0.1.2-2_arm64.deb |
| Maintainer | aledthom &lt;36575630+aledthom@users.noreply.github.com&gt; |
| APPLaunch entry | /usr/share/APPLaunch/applications/fuse-emulator-cardputer.desktop |
| Executable | /usr/bin/fuse-emulator-cardputer |
| Desktop mode | Terminal=false |
| Packaged icon | /usr/share/APPLaunch/share/images/fuse-emulator-cardputer.png |

## Source and listing

The source owner and expected uploader is **aledthom**, with a GitHub noreply email. [Source repository](https://github.com/aledthom/fuse-emulator-cardputer)

**Fuse ZX Spectrum** uses the listing category **Emulators**. The requested share code is **FUSE**. The worldwide registry contained 409 assigned codes on 2026-12-17 and had no entry for FUSE. Availability was checked again immediately before submission. The listing copy and permission flags are in app-builder.json. The 256 × 256 icon is in assets/images/fuse-emulator-cardputer.png. The listing uses five 320 × 170 images. The user supplied physical-device captures of Manic Miner gameplay, its title screen and the Spectrum +2A boot menu. The Main menu and Keyboard & joystick images come from the desktop simulator.

## Validated build

AppBuilder produced a 784,540-byte Debian package from commit `ccce6486c7ff9b87564f88ca45f088e97032e304`. The SHA-256 of the downloaded .deb is `5e8cfd58d0ac4cc59a45a1bf1b3afb80558b29d1f4afe8451faeb293eb07d4a3`. [Build and test run](https://github.com/aledthom/fuse-emulator-cardputer/actions/runs/50044743166) · [Download CI artifact](https://github.com/aledthom/fuse-emulator-cardputer/actions/runs/50044743166/artifacts/17110719218)

APT installed the package with its required `spectrum-roms` dependency on the native ARM64 CI runner. CI verified the four 16 KiB +3 ROM banks. Inspection of the downloaded payload confirmed an AArch64 executable, mode 0755 on the archive root, the launcher entry and the expected square PNG. The official prepublish check passed on this package.

Desktop simulator tests opened a new process with the saved preferences for 48K, 128K, +2A and +3. They also covered a 48K snapshot replacing the prior 128K preference and recovery to 48K when a saved +3 ROM bank is missing.

## Acceptance and submission

- [x] Local x86-64 compilation and simulator tests.
- [x] Five listing images verified, including byte-for-byte checks of the three supplied device captures.
- [x] ARM64 package retrieved, control fields, dependencies, executable and icon inspected, and the publishing skill’s actual-package check passed.
- [x] The owner accepted the original 0.1.2 build on their Cardputer Zero and confirmed that it remembers the last machine. The second packaging revision updates the installed executable and system configuration paths to satisfy store policy.
- [x] The owner authorized submission as FUSE using the aledthom/packages fork.

Submitted version 0.1.2 for first-release review under share code **FUSE** on 2026-12-17. The PR contains the release manifest, listing metadata, icon and five screenshots. [Store submission PR #1732](https://github.com/CardputerZero/packages/pull/1732) · [Submitted ARM64 package](https://github.com/aledthom/packages/releases/download/czdev-buffer/fuse-emulator-cardputer_0.1.2-2_arm64.deb)

The store validator passed on the corrected build. First-release approval awaits maintainer review and a physical-device video in the PR. [Store validation](https://github.com/CardputerZero/packages/actions/runs/50045171864/job/154277224428)
