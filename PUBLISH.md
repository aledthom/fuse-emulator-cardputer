# Application Store publish record

## Package

| Field | Value |
| --- | --- |
| Package | fuse-emulator-cardputer |
| Version and architecture | 0.1.1, arm64 |
| Validated AppBuilder artifact | dist/fuse-emulator-cardputer_0.1.1-1_arm64.deb |
| Maintainer | aledthom &lt;36575630+aledthom@users.noreply.github.com&gt; |
| APPLaunch entry | /usr/share/APPLaunch/applications/fuse-emulator-cardputer.desktop |
| Executable | /usr/bin/fuse-cardputer |
| Desktop mode | Terminal=false |
| Packaged icon | /usr/share/APPLaunch/share/images/fuse-emulator-cardputer.png |

## Source and listing

The source owner and expected uploader is **aledthom**, with a GitHub noreply email. [Source repository](https://github.com/aledthom/fuse-emulator-cardputer)

**Fuse ZX Spectrum** uses the listing category **Emulators**. The requested share code is **FUSE**. The worldwide registry contained 399 assigned codes on 2026-12-17 and had no entry for FUSE. Verify availability at submission. The listing copy and permission flags are in app-builder.json. The 256 × 256 icon is in assets/images/fuse-emulator-cardputer.png. The four clean 320 × 170 desktop simulator captures are store/screenshots/spectrum.png, menu.png, display.png and controls.png.

## Validated build

AppBuilder produced a 783,912-byte Debian package from commit `290bd4338106cbcbe12dd1fc0ecad58a8302fc22`. The SHA-256 of the downloaded .deb is `0f6e33abc78b8e4c7d5264871a736aab53064d8fb739f01119b4f2c7801af7be`. [Build and test run](https://github.com/aledthom/fuse-emulator-cardputer/actions/runs/50034195192) · [Download CI artifact](https://github.com/aledthom/fuse-emulator-cardputer/actions/runs/50034195192/artifacts/17105694153)

APT installed the package on the native ARM64 CI runner. Inspection of the downloaded payload confirmed an AArch64 ELF executable, mode 0755 on the archive root, the launcher entry and the expected square PNG. The official prepublish check passed on this exact package. Local x86-64 tests verified F/Z/X/C menu navigation, the four corresponding Spectrum keyboard matrix bits, snapshot switching and recovery from missing or short ROM banks. Both models reached their Amstrad boot menus with Debian’s original ROMs. Opening a DSK image from 48K mode switched to +3.

## Acceptance and submission

- [x] Local x86-64 compilation and simulator tests.
- [x] Four application screenshots captured and inspected.
- [x] ARM64 package retrieved, control fields, dependencies, executable and icon inspected, and the publishing skill’s actual-package check passed.
- [ ] Verify 0.1.1 on a physical Cardputer Zero for bare menu arrows and +2A/+3 boot.
- [ ] Complete device checks for launcher entry/return, key legends and simultaneous presses, audio, tape, snapshots, three viewport modes and long Esc.
- [ ] User approval to publish and submit.

After device acceptance and approval, run the official skill’s prepublish_check.py against the exact artifact, then submit with czdev publish and record the PR URL here. Status is **unsubmitted**.
