#!/bin/sh
# Dependencies for the AppBuilder native arm64 runner (Raspberry Pi OS trixie).
set -eu
apt-get update
apt-get install -y --no-install-recommends build-essential cmake ninja-build pkg-config dpkg-dev file git ca-certificates python3 patch flex bison libasound2-dev libspectrum-dev libglib2.0-dev libfmt-dev libpng-dev libjpeg-dev libfreetype-dev zlib1g-dev
