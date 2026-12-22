# Building the Warpzone packages

The packages are d2d alone (`-DD2COUCH_QT_LAUNCHER=OFF`, apps/couch_warpzone.cmake): the
Warpzone launcher installs, updates and starts it and shows the release notes. Sentry is
built without a backend (`-DD2COUCH_SENTRY_BACKEND=none`). CI builds them for every tag
(`.github/workflows/release.yml`); the same scripts work on a desktop.

| Step | Command | Result |
|---|---|---|
| Libraries (once per platform) | `scripts/build-deps.sh linux` / `windows` / `macos` | SDL3, OpenAL Soft (+ zlib, FFmpeg cross configure) and libwarpzone in `.state/deps/<platform>/` |
| Build, test, package | `scripts/build-release.sh linux` / `windows` / `macos` | `build-<platform>/d2d-<ver>-Linux-x86_64.tar.gz` / `-Windows-AMD64.zip` / `-macOS-<arch>.tar.gz` |
| Android APK | `scripts/build-android.sh` | `build-android/d2d-<ver>-android.apk` |

`.tools/` and `.state/` are git-ignored. Toolchains:

- **Linux**: clang and libc++ in `.tools/llvm` (an LLVM release, or a link to
  `/usr/lib/llvm-23` from apt.llvm.org), CMake 4 in `.tools/cmake` (or `CMAKE=<cmake>`).
  libc++ is linked statically, so the binary needs only the system's glibc (2.35+; CI
  builds on Debian 12). SDL3, OpenAL Soft and libatomic sit in `lib/`.
- **Windows**: cross-compiled on Linux with [llvm-mingw](https://github.com/mstorsjo/llvm-mingw)
  (UCRT) in `.tools/llvm-mingw`; SDL3.dll and OpenAL32.dll beside d2d.exe, Windows 10+.
- **macOS**: Apple's clang, Ninja and CMake (`CMAKE=$(command -v cmake)`), for the Mac's own
  architecture (`MAC_ARCH`), macOS 13.3+. Ad-hoc signed, not notarized. Releases are built on
  GitHub's Intel runner for now (its Apple Silicon runners were not available).
- **Android**: the NDK, build-tools, platform 35 and a JDK 17 in `.tools/android/`
  (`sdk/ndk/<r27+>`, `sdk/build-tools/<35+>`, `sdk/platforms/android-35`, `jdk/`), or
  `ANDROID_SDK`, `ANDROID_NDK` and `JAVA_HOME`. The APK (package `gg.warpzone.diablo2_couch`)
  has no Qt launcher: `StartActivity` (apps/d2d/android/couch) copies the game files in once
  and starts SDL's activity. Release APKs are signed with the project's key
  (`ANDROID_KEYSTORE`, `ANDROID_KEYSTORE_PASSWORD`); without it a local build makes its own
  key in `.state/android/` — Android then refuses to update an installed release with it.

libwarpzone comes from the [Warpzone platform's releases](https://github.com/warpzone-gg/warpzone/releases)
at the version pinned in `scripts/libwarpzone.sh`, checked against their `SHA256SUMS`.
Builds report crashes to `WARPZONE_DEFAULT_SERVER` (default `https://warpzone.gg`).

Versions: the tag `v0.0.<n>` is the version (`git describe --match v0.0.*`); only a tag's
own build reports crashes. Release notes are the `## v<ver>` section of CHANGELOG.md,
written for players.
