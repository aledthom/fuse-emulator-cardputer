# Fuse ZX Spectrum

Read PROJECT_SPEC.md before changing application behavior. Preserve the official CardputerZero template presets, desktop simulator and APPLaunch lifecycle.

Read both complete official skills under .agents/skills/cardputer-zero-application and .agents/skills/cardputer-app-publish. The template skills alongside them document its UI, peripherals and packaging.

Develop and test with the linux-x86-64 preset. Reserve ARM64 compilation and packaging for the official AppBuilder infrastructure on GitHub Actions. Obtain approval before installing system packages or global tools, pushing source, publishing a release or submitting to the store. Store submission also requires physical-device acceptance and the skill’s prepublish check against the actual ARM64 artifact.
