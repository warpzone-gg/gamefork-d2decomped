# SPDX-License-Identifier: GPL-3.0-or-later
# Fork: the Warpzone package (-DD2COUCH_QT_LAUNCHER=OFF). The Warpzone launcher
# installs, updates and starts d2d itself and shows the changelog, so this
# package is d2d alone: no Qt launcher, no Qt deploy. Built by
# scripts/build-release.sh, which stages d2d's shared libraries (SDL3, OpenAL
# Soft) in D2COUCH_BUNDLE_DIR.
#   Linux   d2d-<ver>-Linux-x86_64/   d2d, lib/ (DT_RPATH $ORIGIN/lib)
#   Windows d2d-<ver>-Windows-AMD64/  d2d.exe and its DLLs
#   macOS   d2d-<ver>-macOS-<arch>/   d2d, lib/ (LC_RPATH @executable_path/lib)

# The version, as the Qt launcher stamps it (apps/launcher/CMakeLists.txt):
# git describe, "-N-g" shortened to "-g"; a tag's own build is "v0.0.8".
macro(couch_version)
    find_package(Git QUIET)
    set(D2D_VERSION "0.1.0-dev")
    if(GIT_FOUND)
        execute_process(
            COMMAND ${GIT_EXECUTABLE} describe --tags --always --dirty --match "v0.0.*"
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
            OUTPUT_VARIABLE _couch_describe
            OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
        if(_couch_describe)
            string(REGEX REPLACE "-[0-9]+-g" "-g" D2D_VERSION "${_couch_describe}")
        endif()
        if(EXISTS "${CMAKE_SOURCE_DIR}/.git/logs/HEAD")
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/.git/logs/HEAD")
        endif()
    endif()
endmacro()

macro(couch_package)
    string(REGEX REPLACE "^v" "" D2D_VERSION "${D2D_VERSION}")
    set(D2COUCH_BUNDLE_DIR "" CACHE PATH "Shared libraries to ship beside d2d")
    install(TARGETS d2d RUNTIME DESTINATION .)
    install(FILES "${PROJECT_SOURCE_DIR}/LICENSE" "${PROJECT_SOURCE_DIR}/LEGAL.md"
        "${PROJECT_SOURCE_DIR}/README.md" "${PROJECT_SOURCE_DIR}/CHANGELOG.md" DESTINATION .)
    # Our own achievement icons; the descriptor points at them as d2d-*/art/<id>.png.
    install(DIRECTORY "${PROJECT_SOURCE_DIR}/packaging/warpzone/art" DESTINATION .)
    if(WIN32)
        set(_couch_libdir .)
    elseif(APPLE)
        set(_couch_libdir lib)
        set_target_properties(d2d PROPERTIES INSTALL_RPATH "@executable_path/lib")
    else()
        set(_couch_libdir lib)
        set_target_properties(d2d PROPERTIES INSTALL_RPATH "$ORIGIN/lib")
        target_link_options(d2d PRIVATE "LINKER:--disable-new-dtags")
    endif()
    # libwarpzone's licences and notices, as its package asks (components/couch).
    install(FILES "${D2COUCH_LIBWARPZONE_DIR}/LICENSE-MIT" "${D2COUCH_LIBWARPZONE_DIR}/LICENSE-APACHE"
        "${D2COUCH_LIBWARPZONE_DIR}/THIRD-PARTY-NOTICES.html" DESTINATION licenses/libwarpzone)
    if(D2COUCH_BUNDLE_DIR)
        install(DIRECTORY "${D2COUCH_BUNDLE_DIR}/" DESTINATION ${_couch_libdir})
    endif()
    if(APPLE)   # install_name_tool broke d2d's signature: sign everything again, ad hoc
        install(CODE "
            set(dir \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}\")
            file(GLOB libs \"\${dir}/lib/*.dylib\")
            foreach(file IN LISTS libs ITEMS \"\${dir}/d2d\")
                execute_process(COMMAND codesign --force --sign - \"\${file}\" COMMAND_ERROR_IS_FATAL ANY)
            endforeach()")
    endif()
    set(CPACK_PACKAGE_NAME "d2d")
    set(CPACK_PACKAGE_VENDOR "Diablo 2 Couch")
    set(CPACK_PACKAGE_VERSION "${D2D_VERSION}")
    if(APPLE)
        set(_couch_arch "${CMAKE_OSX_ARCHITECTURES}")
        if(NOT _couch_arch)
            set(_couch_arch "${CMAKE_SYSTEM_PROCESSOR}")
        endif()
        set(CPACK_PACKAGE_FILE_NAME "d2d-${D2D_VERSION}-macOS-${_couch_arch}")
    else()
        set(CPACK_PACKAGE_FILE_NAME "d2d-${D2D_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
    endif()
    if(WIN32)
        set(CPACK_GENERATOR "ZIP")
    else()
        set(CPACK_GENERATOR "TGZ")
    endif()
    include(CPack)
endmacro()
