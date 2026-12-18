# Native multilib build. Keep the host OS so CMake uses the host Python,
# and select the target ABI before compiler checks and FetchContent.
set(CMAKE_C_FLAGS_INIT "-m32 -march=i686")
set(CMAKE_CXX_FLAGS_INIT "-m32 -march=i686")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-m32")

# On Arch and CachyOS pkg-config and find_library otherwise prefer lib64.
set(ENV{PKG_CONFIG_LIBDIR} "/usr/lib32/pkgconfig:/usr/share/pkgconfig")
list(PREPEND CMAKE_LIBRARY_PATH /usr/lib32)
list(APPEND CMAKE_IGNORE_PATH /usr/lib /usr/lib64 /lib /lib64)
