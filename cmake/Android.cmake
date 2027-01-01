# The Android side of the build, in place of the rest of CMakeLists.txt. As on macOS (MacOS.cmake),
# the game needs 4-byte pointers and the system is 64-bit: MacOS-game.cmake compiles the game to
# 32-bit WebAssembly, w2c2 converts that to C, and this file compiles the C for ARM, into the
# libmain.so that SDL's activity loads. port/macos/src/host.cpp is the host here too, with the
# differences in port/android/src. tools/build_android.py starts this and makes the APK.
if(NOT ANDROID_ABI MATCHES "^(arm64-v8a|x86_64)$")     # x86_64 for the emulator
    message(FATAL_ERROR "The Android build is for arm64-v8a, or x86_64 to test in the emulator.")
endif()
set(PORT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/port")
set(MACOS_DIR "${PORT_DIR}/macos")
set(ANDROID_PORT_DIR "${PORT_DIR}/android")
set(PSYCROSS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/PsyCross")
include(cmake/Linux.cmake)
include(cmake/Dependencies.cmake)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set_source_files_properties("${LINUX_DIR}/src/winhttp.c" PROPERTIES COMPILE_OPTIONS
    "-include;${ANDROID_PORT_DIR}/src/android_crt.h")

# The converter and the WebAssembly compiler run on this computer.
if(CMAKE_HOST_WIN32)
    set(_wasi x86_64-windows)
    set(_wasi_hash URL_HASH SHA256=1b7b1a913800d15a033e70ec0d2ea5809023e683e08d0d57fd88c752545935ab)
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    set(_wasi arm64-macos)
    set(_wasi_hash URL_HASH SHA256=257b6c4cf1fa06006418c59e7c53a5ccf7d7020a8f18698ddef5550c17db3109)
else()
    set(_wasi x86_64-linux)
    set(_wasi_hash URL_HASH SHA256=92848e3c1e3ba924d88489232ab916af7e7ff143ae9dd5f0e437ee0ba4e88d72)
endif()
FetchContent_Declare(wasi_sdk
    URL https://github.com/WebAssembly/wasi-sdk/releases/download/wasi-sdk-35/wasi-sdk-35.0-${_wasi}.tar.gz
    ${_wasi_hash}
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_Declare(w2c2
    URL https://github.com/turbolent/w2c2/archive/b0df88f5f877aed16eae32b1699c55cd0b4d2027.tar.gz
    URL_HASH SHA256=5d41f60d030e4d07276fe83bc1b427659cbf3075c1d02ca999bd41b13f2d2098
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR none     # each part has its own CMakeLists.txt
)
FetchContent_MakeAvailable(wasi_sdk w2c2)
foreach(part IN ITEMS wasi futex)
    add_subdirectory("${w2c2_SOURCE_DIR}/${part}" "${CMAKE_BINARY_DIR}/${part}" EXCLUDE_FROM_ALL)
endforeach()
target_compile_definitions(w2c2wasi PRIVATE pthread_create=host_thread_create)
# The WebAssembly build uses only its headers
set_property(DIRECTORY "${openal_SOURCE_DIR}" PROPERTY EXCLUDE_FROM_ALL TRUE)

set(_tools "${CMAKE_BINARY_DIR}/host-tools")
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${w2c2_SOURCE_DIR}/w2c2" -B "${_tools}" -DCMAKE_BUILD_TYPE=Release
    OUTPUT_QUIET COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${_tools}" --config Release --target w2c2
    OUTPUT_QUIET COMMAND_ERROR_IS_FATAL ANY)
find_program(W2C2 w2c2 PATHS "${_tools}/Release" "${_tools}" NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH REQUIRED)

# --- the game as WebAssembly --------------------------------------------------
set(INNER "${CMAKE_BINARY_DIR}/wasm32")
execute_process(COMMAND "${CMAKE_COMMAND}" -G "${CMAKE_GENERATOR}" -S "${PROJECT_SOURCE_DIR}" -B "${INNER}"
    --toolchain "${PROJECT_SOURCE_DIR}/cmake/MacOS-wasm32.cmake" -DWASI_SDK_PREFIX=${wasi_sdk_SOURCE_DIR}
    -DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM} -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}
    -DREWRAITHED_ANDROID_GAME=ON -DREWRAITHED_ANDROID_DS=${REWRAITHED_ANDROID_DS}
    "-DWASM_C_LAUNCHER=${Python3_EXECUTABLE};-I;${ANDROID_PORT_DIR}/compile.py"
    -Dsdl2_SOURCE_DIR=${sdl2_SOURCE_DIR} -Dopenal_SOURCE_DIR=${openal_SOURCE_DIR} -Dpl_mpeg_SOURCE_DIR=${pl_mpeg_SOURCE_DIR}
    -Dstb_vorbis_SOURCE_DIR=${stb_vorbis_SOURCE_DIR}
    COMMAND_ERROR_IS_FATAL ANY)
set(program rewraithed)     # the US release
add_custom_target(wasm32 COMMAND "${CMAKE_COMMAND}" --build "${INNER}" --target ${program}
    BYPRODUCTS "${INNER}/${program}.wasm" USES_TERMINAL)

# --- the game as an ARM library -----------------------------------------------
set(PARTS 24)     # files, for a parallel build
math(EXPR _last "${PARTS} - 1")
set(folder "${CMAKE_BINARY_DIR}/converted")
set(parts "")
foreach(part RANGE ${_last})
    list(APPEND parts "${folder}/part${part}.c")
endforeach()
add_custom_command(
    OUTPUT ${parts} "${folder}/main.cpp" "${folder}/wrappers.inc"
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${folder}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${folder}"
    COMMAND "${W2C2}" -f 100 "${INNER}/${program}.wasm" "${folder}/game.c"
    COMMAND Python3::Interpreter -I "${MACOS_DIR}/convert.py" "${folder}" ${PARTS}
    DEPENDS "${INNER}/${program}.wasm" wasm32 "${MACOS_DIR}/convert.py"
    COMMENT "Converting ${program} to C"
    VERBATIM
)
add_library(host_glad STATIC "${PSYCROSS_DIR}/src/render/glad.c")
target_include_directories(host_glad PRIVATE "${PSYCROSS_DIR}/include" "${PSYCROSS_DIR}/include/PsyX")

add_library(main SHARED "${folder}/main.cpp" ${parts} "${ANDROID_PORT_DIR}/src/android_gl.cpp"
    "${ANDROID_PORT_DIR}/src/android_main.cpp")
target_include_directories(main SYSTEM PRIVATE "${w2c2_SOURCE_DIR}/w2c2" "${w2c2_SOURCE_DIR}/wasi")
target_include_directories(main PRIVATE "${folder}" "${PORT_DIR}/include" "${MACOS_DIR}/src" "${ANDROID_PORT_DIR}/src"
    "${PSYCROSS_DIR}/include")
target_compile_features(main PRIVATE cxx_std_17)
if(REWRAITHED_ANDROID_DS)
    target_compile_definitions(main PRIVATE PORT_ANDROID_PANEL)
endif()
# Without contraction, an ARM processor rounds as x86 does. Converted C is too slow to play at -O0.
target_compile_options(main PRIVATE -ffp-contract=off
    "$<$<COMPILE_LANGUAGE:C>:SHELL:-include '${MACOS_DIR}/include/port/macos_arithmetic.h' -w $<$<CONFIG:Debug>:-O1>>")
set_source_files_properties("${folder}/main.cpp" PROPERTIES COMPILE_OPTIONS "-include;${ANDROID_PORT_DIR}/src/android_host.h")
# All of SDL: Java finds its functions by their names.
target_link_libraries(main PRIVATE w2c2wasi w2c2futex winhttp mfplat
    -Wl,--whole-archive SDL2::SDL2-static -Wl,--no-whole-archive host_glad log)
target_link_options(main PRIVATE -Wl,-z,max-page-size=16384)

# for tools/build_android.py
file(WRITE "${CMAKE_BINARY_DIR}/sdl2_source.txt" "${sdl2_SOURCE_DIR}")
