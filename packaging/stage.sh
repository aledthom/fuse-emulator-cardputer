#!/bin/sh
set -eu
# AppBuilder stages under mktemp -d. The archive root is a public directory.
chmod 0755 "$STAGE" "$STAGE/DEBIAN"
DESTDIR="$STAGE" cmake --install build/cp0-native --config Release --prefix /usr --strip
install -m 644 cmake/templates/conffiles.in "$STAGE/DEBIAN/conffiles"
