# 32-bit WebAssembly with threads. MacOS.cmake gives WASI_SDK_PREFIX.
set(CMAKE_SYSTEM_NAME WASI)
if(CMAKE_HOST_WIN32)     # the Android build (Android.cmake)
    set(_exe .exe)
endif()
set(CMAKE_C_COMPILER "${WASI_SDK_PREFIX}/bin/clang${_exe}")
set(CMAKE_CXX_COMPILER "${WASI_SDK_PREFIX}/bin/clang++${_exe}")
set(CMAKE_AR "${WASI_SDK_PREFIX}/bin/llvm-ar${_exe}")
set(CMAKE_RANLIB "${WASI_SDK_PREFIX}/bin/llvm-ranlib${_exe}")
set(CMAKE_C_COMPILER_TARGET wasm32-wasip1-threads)
set(CMAKE_CXX_COMPILER_TARGET wasm32-wasip1-threads)
# The game's threads share volatile variables and need x86's order of access. WebAssembly has no
# volatile. This option makes each access atomic.
set(CMAKE_C_FLAGS_INIT "-pthread -fms-volatile")
set(CMAKE_CXX_FLAGS_INIT "-pthread -fms-volatile")
set(CMAKE_TRY_COMPILE_PLATFORM_VARIABLES WASI_SDK_PREFIX)
