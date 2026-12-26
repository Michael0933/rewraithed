# 32-bit WebAssembly with threads. MacOS.cmake gives WASI_SDK_PREFIX.
set(CMAKE_SYSTEM_NAME WASI)
set(CMAKE_C_COMPILER "${WASI_SDK_PREFIX}/bin/clang")
set(CMAKE_CXX_COMPILER "${WASI_SDK_PREFIX}/bin/clang++")
set(CMAKE_AR "${WASI_SDK_PREFIX}/bin/llvm-ar")
set(CMAKE_RANLIB "${WASI_SDK_PREFIX}/bin/llvm-ranlib")
set(CMAKE_C_COMPILER_TARGET wasm32-wasip1-threads)
set(CMAKE_CXX_COMPILER_TARGET wasm32-wasip1-threads)
# The game's threads share volatile variables and need x86's order of access. WebAssembly has no
# volatile. This option makes each access atomic.
set(CMAKE_C_FLAGS_INIT "-pthread -fms-volatile")
set(CMAKE_CXX_FLAGS_INIT "-pthread -fms-volatile")
set(CMAKE_TRY_COMPILE_PLATFORM_VARIABLES WASI_SDK_PREFIX)
