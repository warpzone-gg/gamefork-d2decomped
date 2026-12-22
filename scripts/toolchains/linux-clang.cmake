# Fork (Warpzone private builds): clang + libc++ from .tools/llvm, libc++
# linked statically so the binary needs only the system's glibc.
get_filename_component(_root "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(CMAKE_C_COMPILER "${_root}/.tools/llvm/bin/clang")
set(CMAKE_CXX_COMPILER "${_root}/.tools/llvm/bin/clang++")
set(CMAKE_CXX_FLAGS_INIT "-stdlib=libc++")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-stdlib=libc++ -static-libstdc++ -fuse-ld=lld")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-stdlib=libc++ -static-libstdc++ -fuse-ld=lld -Wl,--exclude-libs,ALL -Wl,--no-undefined")
set(CMAKE_AR "${_root}/.tools/llvm/bin/llvm-ar")
set(CMAKE_RANLIB "${_root}/.tools/llvm/bin/llvm-ranlib")
set(CMAKE_CXX_STANDARD_LIBRARIES "-l:libc++abi.a -lpthread")   # libc++.a needs its ABI library
