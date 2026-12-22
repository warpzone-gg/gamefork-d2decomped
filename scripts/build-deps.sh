#!/bin/sh
# Fork (Warpzone packages): build d2d's libraries for one platform into
# .state/deps/<platform>/ — SDL3 and OpenAL Soft (shared, shipped beside d2d),
# for Windows also zlib (static) and a prepared FFmpeg source tree whose
# configure cross-compiles (d2d's Bink-only FFmpeg, apps/d2d/CMakeLists.txt),
# and libwarpzone (scripts/libwarpzone.sh). Sources are downloaded once into
# .state/deps/src. Usage: build-deps.sh linux|windows|macos
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
PLAT=${1:?linux, windows or macos}
JOBS=${JOBS:-2}
CMAKE=${CMAKE:-$ROOT/.tools/cmake/bin/cmake}
SRC="$ROOT/.state/deps/src"
OUT="$ROOT/.state/deps/$PLAT"
PREFIX="$OUT/prefix"
SDL_V=3.4.18 AL_V=1.24.3 ZLIB_V=1.3.2 FF_V=9.0.2
FF_SHA=8c3850283eb25fa026482078a04051e0be17347b09ef81a0849bec15a96e002e
mkdir -p "$SRC" "$OUT"

fetch() {   # url file
    if [ ! -s "$SRC/$2" ]; then curl -fsSL -o "$SRC/$2.part" "$1"; mv "$SRC/$2.part" "$SRC/$2"; fi
}
fetch "https://github.com/libsdl-org/SDL/releases/download/release-$SDL_V/SDL3-$SDL_V.tar.gz" "SDL3-$SDL_V.tar.gz"
fetch "https://github.com/kcat/openal-soft/archive/refs/tags/$AL_V.tar.gz" "openal-soft-$AL_V.tar.gz"
fetch "https://github.com/madler/zlib/releases/download/v$ZLIB_V/zlib-$ZLIB_V.tar.gz" "zlib-$ZLIB_V.tar.gz"
fetch "https://ffmpeg.org/releases/ffmpeg-$FF_V.tar.xz" "ffmpeg-$FF_V.tar.xz"
SUM=sha256sum; command -v sha256sum >/dev/null || SUM="shasum -a 256"   # macOS
echo "$FF_SHA  $SRC/ffmpeg-$FF_V.tar.xz" | $SUM -c --status -
for t in "SDL3-$SDL_V" "openal-soft-$AL_V" "zlib-$ZLIB_V"; do
    [ -d "$SRC/$t" ] || tar xzf "$SRC/$t.tar.gz" -C "$SRC"
done
[ -d "$SRC/ffmpeg-$FF_V" ] || tar xJf "$SRC/ffmpeg-$FF_V.tar.xz" -C "$SRC"

case $PLAT in
    linux) common="-DCMAKE_TOOLCHAIN_FILE=$ROOT/scripts/toolchains/linux-clang.cmake" ;;
    windows) common="-DCMAKE_TOOLCHAIN_FILE=$ROOT/scripts/toolchains/windows-llvm-mingw.cmake" ;;
    # The Mac's own architecture (MAC_ARCH: arm64 or x86_64), macOS 13.3+ (std::to_chars
    # for floats), Apple's clang; install names @rpath/<lib> for d2d's lib/.
    macos) common="-DCMAKE_OSX_ARCHITECTURES=${MAC_ARCH:-$(uname -m)} -DCMAKE_OSX_DEPLOYMENT_TARGET=13.3 -DCMAKE_INSTALL_NAME_DIR=@rpath" ;;
    *) echo "unknown platform $PLAT" >&2; exit 1 ;;
esac
common="-G Ninja -DCMAKE_BUILD_TYPE=Release $common -DCMAKE_INSTALL_PREFIX=$PREFIX"

build() {   # name source args...
    name=$1 src=$2; shift 2
    [ -f "$OUT/$name.done" ] && return 0
    "$CMAKE" -S "$src" -B "$OUT/build-$name" $common "$@"
    "$CMAKE" --build "$OUT/build-$name" -j "$JOBS"
    "$CMAKE" --install "$OUT/build-$name"
    touch "$OUT/$name.done"
}

# No libusb for HIDAPI: a Mac's comes from Homebrew and would not be in the package.
[ "$PLAT" = macos ] && { common="$common -DSDL_HIDAPI_LIBUSB=OFF"; MACOSX_DEPLOYMENT_TARGET=13.3; export MACOSX_DEPLOYMENT_TARGET; }
build sdl3 "$SRC/SDL3-$SDL_V" -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF \
    -DSDL_WAYLAND_LIBDECOR=OFF -DSDL_X11_XTEST=OFF
# fmt 11.1 relies on a transitive <cstdlib> libc++ 23 dropped.
AL_CXX="-DCMAKE_CXX_FLAGS=-stdlib=libc++ -include cstdlib"
[ "$PLAT" = macos ] && AL_CXX="-DCMAKE_CXX_FLAGS=-include cstdlib"
# Cross builds see only their own prefix's pkg-config files, not the build machine's
# (OpenAL would take Linux's PipeWire for a Windows build).
[ "$PLAT" = windows ] && { PKG_CONFIG_LIBDIR="$PREFIX/lib/pkgconfig"; export PKG_CONFIG_LIBDIR; }
build openal "$SRC/openal-soft-$AL_V" -DALSOFT_EXAMPLES=OFF -DALSOFT_UTILS=OFF \
    -DALSOFT_INSTALL_EXAMPLES=OFF -DALSOFT_INSTALL_UTILS=OFF -DALSOFT_INSTALL_CONFIG=OFF \
    -DALSOFT_INSTALL_HRTF_DATA=OFF -DALSOFT_TESTS=OFF "$AL_CXX"

if [ "$PLAT" = windows ]; then
    build zlib "$SRC/zlib-$ZLIB_V" -DZLIB_BUILD_SHARED=OFF -DZLIB_BUILD_TESTING=OFF
    # d2d's ExternalProject runs <source>/configure with its Bink-only options;
    # this configure adds the cross-compile ones and hands over to FFmpeg's.
    mkdir -p "$OUT/ffmpeg-cross"
    T="$ROOT/.tools/llvm-mingw/bin"   # absolute: make runs later without it in PATH
    cat > "$OUT/ffmpeg-cross/configure" <<EOF
#!/bin/sh
exec "$SRC/ffmpeg-$FF_V/configure" "\$@" --enable-cross-compile --target-os=mingw32 --arch=x86_64 \\
    --cross-prefix=$T/x86_64-w64-mingw32- --cc=$T/x86_64-w64-mingw32-clang --cxx=$T/x86_64-w64-mingw32-clang++ \\
    --ar=$T/llvm-ar --ranlib=$T/llvm-ranlib --nm=$T/llvm-nm
EOF
    chmod +x "$OUT/ffmpeg-cross/configure"
fi
case $PLAT in
    linux) WZT=x86_64-linux-gnu ;; windows) WZT=x86_64-windows-gnu ;; macos) WZT=universal-apple-darwin ;;
esac
"$ROOT/scripts/libwarpzone.sh" "$WZT" "$OUT/libwarpzone"
echo "deps for $PLAT in $PREFIX"
