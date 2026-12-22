# Fork (Warpzone private builds): cross-compile for Windows x86_64 with
# llvm-mingw (clang, libc++, UCRT) from .tools/llvm-mingw; the C++ runtime is
# linked statically, so the exe needs only the DLLs shipped beside it.
get_filename_component(_root "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR AMD64)
set(_tc "${_root}/.tools/llvm-mingw")
set(CMAKE_C_COMPILER "${_tc}/bin/x86_64-w64-mingw32-clang")
set(CMAKE_CXX_COMPILER "${_tc}/bin/x86_64-w64-mingw32-clang++")
set(CMAKE_RC_COMPILER "${_tc}/bin/x86_64-w64-mingw32-windres")
set(CMAKE_AR "${_tc}/bin/llvm-ar")
set(CMAKE_RANLIB "${_tc}/bin/llvm-ranlib")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-static-libstdc++ -static-libgcc")
set(CMAKE_FIND_ROOT_PATH "${_tc}/x86_64-w64-mingw32" ${D2COUCH_DEPS_PREFIX})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
# winreg.h flags mingw-w64 doesn't define (install.cpp; values from the Windows SDK).
set(CMAKE_CXX_FLAGS_INIT "-DRRF_SUBKEY_WOW6464KEY=0x00010000 -DRRF_SUBKEY_WOW6432KEY=0x00020000")
set(CMAKE_CXX_STANDARD_LIBRARIES "-lbcrypt -luuid")   # FFmpeg's avutil (random seed); FOLDERID_* (userdir)
