#!/bin/sh
set -eu
DESTDIR="$STAGE" cmake --install build/cp0-native --config Release --prefix /usr --strip
install -m 644 cmake/templates/conffiles.in "$STAGE/DEBIAN/conffiles"
