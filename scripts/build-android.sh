#!/bin/sh
# Fork (Warpzone packages): the Android APK of d2d for the Warpzone
# launcher, arm64, Android 8 (API 26) up, pages of 4 or 16 KB.
#   scripts/build-android.sh   → build-android/d2d-<ver>-android.apk
# Upstream's tools/porter.sh android builds one APK with the Qt launcher; this
# one has no Qt: the Warpzone launcher installs, updates and starts the game,
# and our StartActivity copies the game files in (apps/d2d/android/couch).
# Toolchain in .tools/android (scripts/README.md): sdk/ndk/<NDK 27+>,
# sdk/build-tools/<35+>, sdk/platforms/android-35, jdk/; or ANDROID_SDK,
# ANDROID_NDK, ANDROID_BUILD_TOOLS, ANDROID_JAR and JAVA_HOME. SDL3 3.4.16
# and OpenAL Soft 1.25.2 (the versions and SHA-256 of tools/porter.sh) are
# built once into .state/deps/android/.
# Signed with the release key: ANDROID_KEYSTORE (a PKCS12 file, alias
# diablo2-couch) and ANDROID_KEYSTORE_PASSWORD, else .state/android/release.p12
# (made on the first local build). Android updates an app only with the same
# key: a new key means players uninstall, which deletes their saves.
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
JOBS=${JOBS:-2}
CMAKE=${CMAKE:-$ROOT/.tools/cmake/bin/cmake}
SDK=${ANDROID_SDK:-$ROOT/.tools/android/sdk}
NDK=${ANDROID_NDK:-$(ls -d "$SDK"/ndk/* | sort -V | tail -1)}
TOOLS=${ANDROID_BUILD_TOOLS:-$(ls -d "$SDK"/build-tools/* | sort -V | tail -1)}
ANDROID_JAR=${ANDROID_JAR:-$(ls -d "$SDK"/platforms/* | sort -V | tail -1)/android.jar}
JAVA_HOME=${JAVA_HOME:-$ROOT/.tools/android/jdk}; export JAVA_HOME
PATH="$JAVA_HOME/bin:$ROOT/.tools/bin:$PATH"
DEPS="$ROOT/.state/deps/android"
PREFIX="$DEPS/prefix"
SRC="$ROOT/.state/android/src"
KEYS="$ROOT/.state/android"
B="$ROOT/build-android"
WARPZONE_DEFAULT_SERVER=${WARPZONE_DEFAULT_SERVER:-https://warpzone.gg}
mkdir -p "$ROOT/.tools/bin"
printf '#!/bin/sh\nexec %s "$@" -j%s\n' "$(command -v make)" "$JOBS" > "$ROOT/.tools/bin/make"
chmod +x "$ROOT/.tools/bin/make"
mkdir -p "$ROOT/.state/tmp" "$DEPS" "$SRC" "$KEYS"; TMPDIR="$ROOT/.state/tmp"; export TMPDIR
NDK_ARGS="-DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 -DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON"

fetch() {   # name url sha256 → $SRC/name
    [ -d "$SRC/$1" ] && return
    curl -fsSLo "$SRC/$1.tar.gz" "$2"
    echo "$3  $SRC/$1.tar.gz" | sha256sum -c - >/dev/null
    rm -rf "$SRC/$1.part" && mkdir "$SRC/$1.part"
    tar -xzf "$SRC/$1.tar.gz" -C "$SRC/$1.part" --strip-components=1 && mv "$SRC/$1.part" "$SRC/$1"
}

"$ROOT/scripts/libwarpzone.sh" aarch64-linux-android "$DEPS/libwarpzone"
# SDL's sources also bring its Java side (android-project), needed for every APK.
fetch sdl3 https://github.com/libsdl-org/SDL/releases/download/release-3.4.16/SDL3-3.4.16.tar.gz \
    7322236cd12090c3eb40b9728be4d49c76f66ad17d04369584d4ecad5cf77c68
if [ ! -f "$PREFIX/lib/libSDL3.so" ]; then
    # shellcheck disable=SC2086
    "$CMAKE" -S "$SRC/sdl3" -B "$DEPS/sdl3-build" -G Ninja -DCMAKE_BUILD_TYPE=Release $NDK_ARGS \
        -DCMAKE_INSTALL_PREFIX="$PREFIX" -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF
    "$CMAKE" --build "$DEPS/sdl3-build" --target install -j "$JOBS"
fi
if [ ! -f "$PREFIX/lib/libopenal.a" ]; then   # plays through OpenSL ES
    fetch openal https://github.com/kcat/openal-soft/archive/refs/tags/1.25.2.tar.gz \
        fb27e5839aa11f0e5b9d33756965291fad5d6909ab928ea1f796f4a1a6877894
    # shellcheck disable=SC2086
    "$CMAKE" -S "$SRC/openal" -B "$DEPS/openal-build" -G Ninja -DCMAKE_BUILD_TYPE=Release $NDK_ARGS \
        -DCMAKE_INSTALL_PREFIX="$PREFIX" -DLIBTYPE=STATIC -DALSOFT_UTILS=OFF -DALSOFT_EXAMPLES=OFF \
        -DALSOFT_ENABLE_MODULES=OFF -DALSOFT_BACKEND_WAVE=OFF
    "$CMAKE" --build "$DEPS/openal-build" --target install -j "$JOBS"
fi

# shellcheck disable=SC2086
"$CMAKE" -S "$ROOT" -B "$B" -G Ninja -DCMAKE_BUILD_TYPE=Release $NDK_ARGS \
    -DD2D_GAME_ONLY=ON -DD2D_BUNDLED_STORMLIB=ON -DD2COUCH_QT_LAUNCHER=OFF -DSTORM_SKIP_INSTALL=ON \
    -DCMAKE_FIND_ROOT_PATH="$PREFIX" -DSDL3_DIR="$PREFIX/lib/cmake/SDL3" \
    -DOPENAL_INCLUDE_DIR="$PREFIX/include" -DOPENAL_LIBRARY="$PREFIX/lib/libopenal.a" \
    -DD2COUCH_WARPZONE_SERVER="$WARPZONE_DEFAULT_SERVER" -DD2COUCH_LIBWARPZONE_DIR="$DEPS/libwarpzone"
"$CMAKE" --build "$B" --target d2d -j "$JOBS"

# The version as couch_version() has it: git describe --match v0.0.*, no "v".
VER=$(git -C "$ROOT" describe --tags --always --dirty --match 'v0.0.*' | sed 's/-[0-9]*-g/-g/; s/^v//')
# versionCode: 0.0.23 → 23 (major * 1000000 + minor * 1000 + patch).
CODE=$(echo "$VER" | sed 's/[^0-9.].*//' | { IFS=. read -r a b c; echo $(( ${a:-0} * 1000000 + ${b:-0} * 1000 + ${c:-0} )); })

# The APK: icon and manifest, SDL's and our Java, libmain.so and libSDL3.so
# (stripped, stored unpacked and page-aligned so Android maps them in place).
APK="$B/apk"
rm -rf "$APK" && mkdir -p "$APK/res/mipmap" "$APK/classes" "$APK/gen/gg/warpzone/diablo2_couch" "$APK/lib/arm64-v8a"
cp "$ROOT/assets/icon/d2d.png" "$APK/res/mipmap/ic_launcher.png"
cp -R "$ROOT/assets/icon/android/." "$APK/res/"   # the adaptive icon (API 26+)
"$TOOLS/aapt2" compile --dir "$APK/res" -o "$APK/res.zip"
"$TOOLS/aapt2" link -o "$APK/unaligned.apk" -I "$ANDROID_JAR" --manifest "$ROOT/apps/d2d/android/couch/AndroidManifest.xml" \
    --min-sdk-version 26 --target-sdk-version 35 --version-code "$CODE" --version-name "$VER" "$APK/res.zip"
# The server the build reports faults to (StartActivity).
cat > "$APK/gen/gg/warpzone/diablo2_couch/CouchBuild.java" <<EOF
package gg.warpzone.diablo2_couch;
final class CouchBuild {
    static final String SERVER = "$WARPZONE_DEFAULT_SERVER";
    private CouchBuild() {}
}
EOF
{ find "$SRC/sdl3/android-project/app/src/main/java" -name '*.java'
  find "$ROOT/apps/d2d/android/couch" "$APK/gen" -name '*.java'; } > "$APK/sources"
javac -encoding UTF-8 -nowarn --release 11 -cp "$ANDROID_JAR" -d "$APK/classes" @"$APK/sources"
find "$APK/classes" -name '*.class' > "$APK/class-files"
"$TOOLS/d8" --release --min-api 26 --lib "$ANDROID_JAR" --output "$APK" @"$APK/class-files"
STRIP=$(ls "$NDK"/toolchains/llvm/prebuilt/*/bin/llvm-strip)
for lib in "$B/apps/d2d/libmain.so" "$PREFIX/lib/libSDL3.so"; do
    "$STRIP" -o "$APK/lib/arm64-v8a/${lib##*/}" "$lib"
done
python3 -I - "$APK" <<'EOF'
import os, sys, zipfile
apk = sys.argv[1]
with zipfile.ZipFile(os.path.join(apk, "unaligned.apk"), "a", zipfile.ZIP_STORED) as z:
    z.write(os.path.join(apk, "classes.dex"), "classes.dex")
    for name in sorted(os.listdir(os.path.join(apk, "lib/arm64-v8a"))):
        z.write(os.path.join(apk, "lib/arm64-v8a", name), "lib/arm64-v8a/" + name)
EOF
"$TOOLS/zipalign" -f -P 16 4 "$APK/unaligned.apk" "$APK/aligned.apk"
if [ -n "${ANDROID_KEYSTORE:-}" ]; then
    KS=$ANDROID_KEYSTORE; KS_PASS="env:ANDROID_KEYSTORE_PASSWORD"
else
    KS=$KEYS/release.p12; KS_PASS="file:$KEYS/release.pass"
fi
if [ ! -f "$KS" ]; then
    head -c 24 /dev/urandom | base64 | tr -d '/+=' > "$KEYS/release.pass"; chmod 600 "$KEYS/release.pass"
    keytool -genkeypair -keystore "$KEYS/release.p12" -storetype PKCS12 -storepass:file "$KEYS/release.pass" \
        -alias diablo2-couch -keyalg RSA -keysize 4096 -validity 36500 -dname "CN=Diablo 2 Couch" >/dev/null 2>&1
fi
OUT="$B/d2d-$VER-android.apk"
"$TOOLS/apksigner" sign --ks "$KS" --ks-type PKCS12 --ks-pass "$KS_PASS" \
    --out "$OUT" "$APK/aligned.apk"
rm -f "$OUT.idsig"
"$TOOLS/apksigner" verify "$OUT"
ls -l "$OUT"
