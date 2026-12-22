#!/bin/sh
# Fork (Warpzone packages): build the Warpzone package of d2d for one
# platform — d2d without the Qt launcher (the Warpzone launcher installs,
# updates and starts it), its SDL3/OpenAL beside it.
# Linux builds with clang + static libc++ (.tools/llvm, scripts/toolchains)
# and runs the tests; Windows cross-compiles with .tools/llvm-mingw; macOS
# builds with Apple's clang for the Mac's own architecture (arm64 or x86_64).
#   scripts/build-deps.sh <platform>      once: the libraries
#   scripts/build-release.sh <platform>   → build-<platform>/d2d-<ver>-*.{tar.gz,zip}
# The version is `git describe --match v0.0.*`: only a tag's own build
# reports crashes. Fault reports go to the Warpzone server named by
# WARPZONE_DEFAULT_SERVER (default https://warpzone.gg). TESTS=0 skips ctest;
# the tests want Python 3.12+ (PYTHON=<python3>).
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
PLAT=${1:?linux, windows or macos}
JOBS=${JOBS:-2}
CMAKE=${CMAKE:-$ROOT/.tools/cmake/bin/cmake}
CMAKE_BIN=$(dirname "$CMAKE")
DEPS="$ROOT/.state/deps/$PLAT"
PREFIX="$DEPS/prefix"
B="$ROOT/build-$PLAT"
WARPZONE_DEFAULT_SERVER=${WARPZONE_DEFAULT_SERVER:-https://warpzone.gg}
# d2d's FFmpeg ExternalProject runs `make -j<all cores>`; this make keeps it at $JOBS.
MAKE_BIN=$(command -v make)
mkdir -p "$ROOT/.tools/bin"
printf '#!/bin/sh\nexec %s "$@" -j%s\n' "$MAKE_BIN" "$JOBS" > "$ROOT/.tools/bin/make"
chmod +x "$ROOT/.tools/bin/make"
PATH="$ROOT/.tools/bin:$PATH"
# FFmpeg (configure takes the system cc: gcc on Linux) runs test programs from TMPDIR; /tmp may be noexec.
mkdir -p "$ROOT/.state/tmp"; TMPDIR="$ROOT/.state/tmp"; export TMPDIR
[ -f "$DEPS/openal.done" ] || { echo "run scripts/build-deps.sh $PLAT first" >&2; exit 1; }

rm -rf "$B/bundle"; mkdir -p "$B/bundle"
TESTS=${TESTS:-1}
case $PLAT in
linux)
    cp -L "$PREFIX/lib/libSDL3.so.0" "$PREFIX/lib/libopenal.so.1" "$B/bundle/"
    cp -L /usr/lib/x86_64-linux-gnu/libatomic.so.1 "$B/bundle/"   # OpenAL's; not on every distro (Fedora)
    set -- -DCMAKE_TOOLCHAIN_FILE="$ROOT/scripts/toolchains/linux-clang.cmake" \
        -DOPENAL_LIBRARY="$PREFIX/lib/libopenal.so" \
        -DZLIB_USE_STATIC_LIBS=ON -DBZIP2_LIBRARY_RELEASE=/usr/lib/x86_64-linux-gnu/libbz2.a \
        -DD2D_TESTS_SHARED=OFF -DD2D_TESTS_DEBUG_INFO=OFF   # static libbz2 is not PIC; no 180 MB of debug info a test
    ;;
windows)
    cp "$PREFIX/bin/SDL3.dll" "$PREFIX/bin/OpenAL32.dll" "$B/bundle/"
    set -- -DCMAKE_TOOLCHAIN_FILE="$ROOT/scripts/toolchains/windows-llvm-mingw.cmake" \
        -DD2COUCH_DEPS_PREFIX="$PREFIX" \
        -DOPENAL_LIBRARY="$PREFIX/lib/libOpenAL32.dll.a" \
        -DZLIB_ROOT="$PREFIX" -DZLIB_USE_STATIC_LIBS=ON -DCMAKE_DISABLE_FIND_PACKAGE_BZip2=ON \
        -DD2D_BUNDLED_FFMPEG=ON -DD2D_FFMPEG_SOURCE_DIR="$DEPS/ffmpeg-cross" \
        -DD2D_BUILD_TESTS=OFF -DD2D_BUILD_TOOLS=OFF
    TESTS=0
    ;;
macos)
    MACOSX_DEPLOYMENT_TARGET=13.3; export MACOSX_DEPLOYMENT_TARGET   # FFmpeg's configure too
    cp -L "$PREFIX/lib/libSDL3.0.dylib" "$PREFIX/lib/libopenal.1.dylib" "$B/bundle/"
    set -- -DCMAKE_OSX_ARCHITECTURES="${MAC_ARCH:-$(uname -m)}" -DCMAKE_OSX_DEPLOYMENT_TARGET=13.3 \
        -DOPENAL_LIBRARY="$PREFIX/lib/libopenal.dylib" \
        -DD2D_BUILD_TESTS=OFF -DD2D_BUILD_TOOLS=OFF
    TESTS=0
    ;;
*) echo "unknown platform $PLAT" >&2; exit 1 ;;
esac
"$CMAKE" -S "$ROOT" -B "$B" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="$PREFIX" -DOPENAL_INCLUDE_DIR="$PREFIX/include" \
    -DD2COUCH_QT_LAUNCHER=OFF -DD2COUCH_SENTRY_BACKEND=none -DD2D_BUNDLED_STORMLIB=ON -DSTORM_SKIP_INSTALL=ON \
    -DD2COUCH_WARPZONE_SERVER="$WARPZONE_DEFAULT_SERVER" -DD2COUCH_LIBWARPZONE_DIR="$DEPS/libwarpzone" \
    -DD2COUCH_BUNDLE_DIR="$B/bundle" ${PYTHON:+-DPython3_EXECUTABLE="$PYTHON"} "$@"
"$CMAKE" --build "$B" -j "$JOBS"
if [ "$TESTS" = 1 ]; then
    "$CMAKE_BIN/ctest" --test-dir "$B" --output-on-failure -j "$JOBS" ${CTEST_ARGS:-}
fi
rm -f "$B"/d2d-*.tar.gz "$B"/d2d-*.zip
(cd "$B" && "$CMAKE_BIN/cpack" -C Release >/dev/null)
ls -1 "$B"/d2d-*.tar.gz "$B"/d2d-*.zip 2>/dev/null || true
