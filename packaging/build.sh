#!/bin/sh
set -eu
cmake --preset cp0-native -DCM0_SDK_ROOT=/ -DCM0_ALLOW_FETCH_DEPS=OFF -DBUILD_TESTING=OFF
cmake --build --preset cp0-native-rel --parallel 3
