# The macOS side of the build, in place of the rest of CMakeLists.txt. ARM Macs run no 32-bit
# programs, and the game needs 4-byte pointers. MacOS-game.cmake compiles the games to 32-bit
# WebAssembly, w2c2 converts that to C, and this file compiles the C for ARM.
# port/macos/src/host.cpp has the main of each game. The launcher and the libraries are Linux's.
if(NOT CMAKE_SYSTEM_PROCESSOR STREQUAL "arm64")
    message(FATAL_ERROR "rewraithed needs a Mac with Apple silicon, and a CMake that is not run by Rosetta.")
endif()
set(PORT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/port")
set(MACOS_DIR "${PORT_DIR}/macos")
set(PSYCROSS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/PsyCross")
include(cmake/Linux.cmake)
include(cmake/Dependencies.cmake)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

FetchContent_Declare(wasi_sdk
    URL https://github.com/WebAssembly/wasi-sdk/releases/download/wasi-sdk-35/wasi-sdk-35.0-arm64-macos.tar.gz
    URL_HASH SHA256=257b6c4cf1fa06006418c59e7c53a5ccf7d7020a8f18698ddef5550c17db3109
)
FetchContent_Declare(w2c2
    URL https://github.com/turbolent/w2c2/archive/b0df88f5f877aed16eae32b1699c55cd0b4d2027.tar.gz
    URL_HASH SHA256=5d41f60d030e4d07276fe83bc1b427659cbf3075c1d02ca999bd41b13f2d2098
    SOURCE_SUBDIR none     # each part has its own CMakeLists.txt
)
FetchContent_MakeAvailable(wasi_sdk w2c2)
foreach(part IN ITEMS w2c2 wasi futex)
    add_subdirectory("${w2c2_SOURCE_DIR}/${part}" "${CMAKE_BINARY_DIR}/macos/${part}" EXCLUDE_FROM_ALL)
endforeach()
target_compile_definitions(w2c2wasi PRIVATE pthread_create=host_thread_create)
# The WebAssembly build uses only its headers
set_property(DIRECTORY "${openal_SOURCE_DIR}" PROPERTY EXCLUDE_FROM_ALL TRUE)

# --- the games as WebAssembly -------------------------------------------------
set(INNER "${CMAKE_BINARY_DIR}/wasm32")
execute_process(COMMAND "${CMAKE_COMMAND}" -G "${CMAKE_GENERATOR}" -S "${PROJECT_SOURCE_DIR}" -B "${INNER}"
    --toolchain "${PROJECT_SOURCE_DIR}/cmake/MacOS-wasm32.cmake" -DWASI_SDK_PREFIX=${wasi_sdk_SOURCE_DIR}
    -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE} -DBUILD_TESTING=${BUILD_TESTING} -Dsdl2_SOURCE_DIR=${sdl2_SOURCE_DIR}
    -Dopenal_SOURCE_DIR=${openal_SOURCE_DIR} -Dpl_mpeg_SOURCE_DIR=${pl_mpeg_SOURCE_DIR}
    -Dstb_vorbis_SOURCE_DIR=${stb_vorbis_SOURCE_DIR}
    COMMAND_ERROR_IS_FATAL ANY)
set(PROGRAMS rewraithed rewraithed-jly14)
if(BUILD_TESTING)
    list(APPEND PROGRAMS test_macos_border)
endif()
list(TRANSFORM PROGRAMS REPLACE "(.+)" "${INNER}/\\1.wasm" OUTPUT_VARIABLE _wasm_files)
add_custom_target(wasm32 COMMAND "${CMAKE_COMMAND}" --build "${INNER}" BYPRODUCTS ${_wasm_files} USES_TERMINAL)

# --- the games as ARM programs ------------------------------------------------
add_library(host INTERFACE)
target_include_directories(host SYSTEM INTERFACE "${w2c2_SOURCE_DIR}/w2c2" "${w2c2_SOURCE_DIR}/wasi")
target_include_directories(host INTERFACE "${PORT_DIR}/include" "${MACOS_DIR}/src" "${PSYCROSS_DIR}/include")
# Without contraction, an ARM processor rounds as x86 does. Converted C is too slow to play at -O0.
target_compile_options(host INTERFACE -ffp-contract=off
    "$<$<COMPILE_LANGUAGE:C>:SHELL:-include '${MACOS_DIR}/include/port/macos_arithmetic.h' -w $<$<CONFIG:Debug>:-O1>>")
target_compile_features(host INTERFACE cxx_std_17)
add_library(host_glad STATIC "${PSYCROSS_DIR}/src/render/glad.c")
target_include_directories(host_glad PRIVATE "${PSYCROSS_DIR}/include" "${PSYCROSS_DIR}/include/PsyX")
target_link_libraries(host INTERFACE w2c2wasi w2c2futex winhttp mfplat SDL2::SDL2-static host_glad)

set(PARTS 24)     # files per game, for a parallel build
math(EXPR _last "${PARTS} - 1")
foreach(program IN LISTS PROGRAMS)
    set(folder "${CMAKE_BINARY_DIR}/macos/${program}")
    set(parts "")
    foreach(part RANGE ${_last})
        list(APPEND parts "${folder}/part${part}.c")
    endforeach()
    add_custom_command(
        OUTPUT ${parts} "${folder}/main.cpp" "${folder}/wrappers.inc"
        COMMAND "${CMAKE_COMMAND}" -E rm -rf "${folder}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${folder}"
        COMMAND w2c2 -g -f 100 "${INNER}/${program}.wasm" "${folder}/game.c"
        COMMAND Python3::Interpreter -I "${MACOS_DIR}/convert.py" "${folder}" ${PARTS}
        DEPENDS "${INNER}/${program}.wasm" wasm32 w2c2 "${MACOS_DIR}/convert.py"
        COMMENT "Converting ${program} to C"
        VERBATIM
    )
    add_executable(${program} "${folder}/main.cpp" ${parts})
    target_include_directories(${program} PRIVATE "${folder}")
    target_link_libraries(${program} PRIVATE host)
endforeach()
if(BUILD_TESTING)
    # w2c2 adds its own tests: use ctest -L game
    add_test(NAME macos_border COMMAND test_macos_border)
    set_tests_properties(macos_border PROPERTIES TIMEOUT 60 LABELS game ENVIRONMENT "SDL_AUDIODRIVER=dummy;SDL_VIDEODRIVER=dummy")
endif()

# --- the launcher -------------------------------------------------------------
set(OUTPUT_DIR "${CMAKE_BINARY_DIR}")
set(BUILD_TESTING OFF)
add_subdirectory("${LINUX_DIR}/launcher" launcher)

# macos_crt.h for the Linux files, app.c for each program
foreach(library IN ITEMS winhttp launcher_qt test_editor)
    target_include_directories(${library} PRIVATE "${MACOS_DIR}/include")
    target_compile_options(${library} PRIVATE
        "$<$<COMPILE_LANGUAGE:C>:SHELL:-include '${MACOS_DIR}/include/port/macos_crt.h'>")
endforeach()
foreach(program IN LISTS PROGRAMS ITEMS rewraithed-launcher)
    target_sources(${program} PRIVATE "${MACOS_DIR}/src/app.c")
endforeach()

# --- Rewraithed.app (tools/make_release_macos.sh) -----------------------------
# CFBundleVersion takes digits only: v0.99x (Beta 24) is 0.99.24
string(REGEX MATCH "^([0-9.]+)([a-z]?)$" _version "${REWRAITHED_VERSION}")
string(FIND " abcdefghijklmnopqrstuvwxyz" "${CMAKE_MATCH_2}" _letter)
set(BUILD_NUMBER "${CMAKE_MATCH_1}.${_letter}")
configure_file("${MACOS_DIR}/launcher/Info.plist" "${CMAKE_BINARY_DIR}/Info.plist" @ONLY)
