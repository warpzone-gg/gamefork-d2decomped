#!/bin/sh
# libwarpzone (the Warpzone client library, MIT/Apache-2.0) for one target,
# from the Warpzone platform's public release at the pinned version, checked
# against that release's SHA256SUMS:
#   scripts/libwarpzone.sh <target> <dest>
# Targets: x86_64-linux-gnu, x86_64-windows-gnu, universal-apple-darwin,
# aarch64-linux-android. LIBWARPZONE_DIR=<unpacked package> uses that instead.
set -eu
WZ_VERSION=${WZ_VERSION:-0.3.80}
T=${1:?target}
DEST=${2:?destination}
if [ -n "${LIBWARPZONE_DIR:-}" ]; then
    rm -rf "$DEST"; cp -rL "$LIBWARPZONE_DIR" "$DEST"; exit 0
fi
case $T in *windows*) EXT=zip ;; *) EXT=tar.gz ;; esac
NAME=libwarpzone-$WZ_VERSION-$T
URL=https://github.com/warpzone-gg/warpzone/releases/download/v$WZ_VERSION
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
curl -fsSL --retry 3 -o "$TMP/SHA256SUMS" "$URL/SHA256SUMS"
curl -fsSL --retry 3 -o "$TMP/$NAME.$EXT" "$URL/$NAME.$EXT"
SUM=sha256sum; command -v sha256sum >/dev/null || SUM="shasum -a 256"   # macOS
(cd "$TMP" && grep " $NAME.$EXT\$" SHA256SUMS | $SUM -c --status -)
if [ "$EXT" = zip ]; then
    (cd "$TMP" && python3 -c 'import sys, zipfile; zipfile.ZipFile(sys.argv[1]).extractall(".")' "$NAME.$EXT")
else
    tar xzf "$TMP/$NAME.$EXT" -C "$TMP"
fi
rm -rf "$DEST"; mkdir -p "$(dirname "$DEST")"; mv "$TMP/$NAME" "$DEST"
echo "libwarpzone $WZ_VERSION ($T) in $DEST"
