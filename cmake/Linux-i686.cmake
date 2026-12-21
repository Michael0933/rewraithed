# The games are 32-bit (CMakeLists.txt); searches Arch's and Debian's 32-bit libraries.
set(CMAKE_C_FLAGS_INIT "-m32 -march=i686")
set(CMAKE_CXX_FLAGS_INIT "-m32 -march=i686")
set(ENV{PKG_CONFIG_LIBDIR} "/usr/lib32/pkgconfig:/usr/lib/i386-linux-gnu/pkgconfig:/usr/share/pkgconfig")
list(PREPEND CMAKE_LIBRARY_PATH /usr/lib32 /usr/lib/i386-linux-gnu)
list(APPEND CMAKE_IGNORE_PATH /usr/lib /usr/lib64 /lib /lib64)
