# SPDX-License-Identifier: GPL-3.0-or-later
# Diablo 2 Couch (fork only): anonymous fault reports to Warpzone, header only
# (fault_report.hpp). The couch co-op itself is upstream's (apps/d2d/lobby,
# party, the shared camera).
add_library(couch INTERFACE)
target_include_directories(couch INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(couch INTERFACE cxx_std_${CMAKE_CXX_STANDARD})

# The Warpzone server a build reports faults to when the launcher names none
# (fault_report.hpp). scripts/build-release.sh passes https://warpzone.gg.
set(D2COUCH_WARPZONE_SERVER "" CACHE STRING "Warpzone server URL for fault reports (empty: only WARPZONE_SERVER)")
if(D2COUCH_WARPZONE_SERVER)
    target_compile_definitions(couch INTERFACE "D2COUCH_WARPZONE_SERVER=\"${D2COUCH_WARPZONE_SERVER}\"")
endif()

# libwarpzone (the Warpzone client library, C ABI; MIT/Apache-2.0): accounts,
# sync, glyphs, warp mode (apps/d2d/couch_wz.cpp). A prebuilt static library
# for this platform; scripts/build-deps.sh puts it into .state/deps/<plat>/.
string(TOLOWER "${CMAKE_SYSTEM_NAME}" _couch_plat)
set(D2COUCH_LIBWARPZONE_DIR "${PROJECT_SOURCE_DIR}/.state/deps/${_couch_plat}/libwarpzone" CACHE PATH "libwarpzone package (include/, lib/)")
# A plain path, not find_library: cross toolchains restrict its search to their sysroot.
set(D2COUCH_LIBWARPZONE "${D2COUCH_LIBWARPZONE_DIR}/lib/libwarpzone.a")
if(NOT EXISTS "${D2COUCH_LIBWARPZONE}" OR NOT EXISTS "${D2COUCH_LIBWARPZONE_DIR}/include/warpzone.h")
    message(FATAL_ERROR "libwarpzone not found in D2COUCH_LIBWARPZONE_DIR (${D2COUCH_LIBWARPZONE_DIR}): run scripts/build-deps.sh")
endif()
add_library(couch_warpzone STATIC IMPORTED GLOBAL)
set_target_properties(couch_warpzone PROPERTIES IMPORTED_LOCATION "${D2COUCH_LIBWARPZONE}")
target_include_directories(couch_warpzone SYSTEM INTERFACE "${D2COUCH_LIBWARPZONE_DIR}/include")
if(ANDROID)   # its NATIVE_LIBS.txt; bionic has pthread, util and rt in libc
    target_link_libraries(couch_warpzone INTERFACE log dl m)
elseif(APPLE)   # universal static library; CoreFoundation for the system language
    target_link_libraries(couch_warpzone INTERFACE "-framework CoreFoundation" iconv m)
elseif(WIN32)
    target_link_libraries(couch_warpzone INTERFACE kernel32 advapi32 ntdll userenv ws2_32 bcrypt dbghelp)
else()
    target_link_libraries(couch_warpzone INTERFACE pthread dl m util rt)
endif()
target_link_libraries(couch INTERFACE couch_warpzone)
