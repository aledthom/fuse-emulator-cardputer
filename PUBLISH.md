# Application Store publish record

## Package

| Field | Value |
| --- | --- |
| Package | fuse-emulator-cardputer |
| Version and architecture | 0.1.0, arm64 |
| Validated AppBuilder artifact | dist/fuse-emulator-cardputer_0.1.0-1_arm64.deb |
| Maintainer | aledthom &lt;36575630+aledthom@users.noreply.github.com&gt; |
| APPLaunch entry | /usr/share/APPLaunch/applications/fuse-emulator-cardputer.desktop |
| Executable | /usr/bin/fuse-cardputer |
| Desktop mode | Terminal=false |
| Packaged icon | /usr/share/APPLaunch/share/images/fuse-emulator-cardputer.png |

## Source and listing

The source owner and expected uploader is **aledthom**, with a GitHub noreply email. [Source repository](https://github.com/aledthom/fuse-emulator-cardputer)

**Fuse ZX Spectrum** is listed under **Emulators**. The requested share code is **FUSE**. The worldwide registry contained 399 assigned codes on 2026-12-17 and had no entry for FUSE. Verify availability at submission. The listing copy and permission flags are in app-builder.json. The 256 × 256 icon is in assets/images/fuse-emulator-cardputer.png. The four clean 320 × 170 desktop simulator captures are store/screenshots/spectrum.png, menu.png, display.png and controls.png.

## Validated build

AppBuilder produced a 782,644-byte Debian package from commit `649805b621133cbcf9195b4458fc18d66d29b814`. The SHA-256 of the downloaded .deb is `8523f7479145854b107d003020b8470eb8f7caac68fa7f4a78d159d0a2d48da0`. [Build and test run](https://github.com/aledthom/fuse-emulator-cardputer/actions/runs/50027650961) · [Download CI artifact](https://github.com/aledthom/fuse-emulator-cardputer/actions/runs/50027650961/artifacts/17103091440)

APT installed the package on the native ARM64 CI runner. Inspection of the downloaded payload confirmed an AArch64 ELF executable, mode 0755 on the archive root, the launcher entry and the expected square PNG. The official prepublish check passed on this exact package. Local x86-64 checks also loaded a generated DSK image on the emulated Spectrum +3 and captured beeper PCM via ALSA’s file output.

## Acceptance and submission

- [x] Local x86-64 compilation and simulator tests.
- [x] Four application screenshots captured and inspected.
- [x] ARM64 package retrieved, control fields, dependencies, executable and icon inspected, and the publishing skill’s actual-package check passed.
- [ ] Physical Cardputer Zero verified for launcher entry/return, key legends and simultaneous presses, audio, tape, snapshots, three viewport modes and long Esc.
- [ ] User approval to publish and submit.

After device acceptance and approval, run the official skill’s prepublish_check.py against the exact artifact, then submit with czdev publish and record the PR URL here. Status is **unsubmitted**.
