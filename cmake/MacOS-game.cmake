# The WebAssembly side of the macOS build, which MacOS.cmake starts: settings and stand-ins for
# the host's libraries. inner_targets sets the games' options, once the games exist.
set(LINUX_DIR "${PORT_DIR}/linux")
set(MACOS_DIR "${PORT_DIR}/macos")
set(CMAKE_EXECUTABLE_SUFFIX .wasm)
if(NOT WASM_C_LAUNCHER)     # Android.cmake has its own
    set(WASM_C_LAUNCHER "${MACOS_DIR}/compile.sh")
endif()
set(CMAKE_C_COMPILER_LAUNCHER "${WASM_C_LAUNCHER}")
# for the decompiled code, as in cmake/Linux.cmake
set(CMAKE_C_STANDARD 11)
add_compile_options(-fwrapv -fno-strict-aliasing $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>)
# PsyCross and gpu_hooks.c choose SDL, desktop OpenGL and the Linux types by this name.
add_compile_definitions(__linux__ __unix__)

add_library(SDL2::SDL2-static INTERFACE IMPORTED)
target_include_directories(SDL2::SDL2-static INTERFACE "${sdl2_SOURCE_DIR}/include")
add_library(OpenAL::OpenAL INTERFACE IMPORTED)
target_include_directories(OpenAL::OpenAL INTERFACE "${openal_SOURCE_DIR}/include")
foreach(library IN ITEMS mfplat mfuuid ole32)
    add_library(${library} INTERFACE)
endforeach()

# glad's pointers (inside_gl.c). The linker keeps those that the renderer uses.
file(READ "${PSYCROSS_DIR}/include/PsyX/common/glad.h" _functions)
string(REGEX MATCHALL "GLAPI PFN[A-Z0-9_]+ glad_gl[A-Za-z0-9_]+" _functions "${_functions}")
list(FILTER _functions EXCLUDE REGEX "glad_gl(MapBuffer|UnmapBuffer|ShaderSource)$")
list(TRANSFORM _functions REPLACE "GLAPI (.+) glad_(.+)" "GL_FUNCTION(\\1, \\2)")
list(JOIN _functions "\n" _functions)
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/generated/gl_functions.inc" CONTENT "${_functions}\n" @ONLY)

# The C library functions of win32.c go into the game: the host cannot take its FILE or va_list.
set(_win32 "${LINUX_DIR}/src/win32.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_win32}")
file(READ "${_win32}" _text)
string(REGEX MATCH "\nFILE \\*port_fopen.*\nint strcmpi[^\n]*\n" _files "${_text}")
string(REGEX MATCH "\nint port_swprintf.*\n    return written;\n}\n" _swprintf "${_text}")
if("${_files}" STREQUAL "" OR "${_swprintf}" STREQUAL "")
    message(FATAL_ERROR "port_fopen, strcmpi or port_swprintf is no longer in ${_win32}")
endif()
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/generated/crt.c" @ONLY
    CONTENT "#include <windows.h>\n#include <stdarg.h>\n#undef fopen\n#undef freopen\n${_files}${_swprintf}")

# The game's memory: stack, static data from 4 to 16 MB for the 24-bit links
# (port/include/port/memory_map.h), then the heap up to the scratchpad. host.cpp maps the same
# addresses. The linker only warns about a call with a wrong signature, but the call stops the game.
add_library(winhttp STATIC "${MACOS_DIR}/src/inside.c" "${MACOS_DIR}/src/inside_gl.c"
    "${CMAKE_BINARY_DIR}/generated/crt.c")
target_include_directories(winhttp PUBLIC "${LINUX_DIR}/win32"
    PRIVATE "${CMAKE_BINARY_DIR}/generated" "${PSYCROSS_DIR}/include")
target_link_libraries(winhttp PRIVATE SDL2::SDL2-static)
target_link_options(winhttp INTERFACE -Wl,--import-memory,--export-memory,--shared-memory
    -Wl,--initial-memory=528482304,--max-memory=4294967296,-z,stack-size=3145728,--global-base=4194304
    -Wl,--import-undefined,--export=malloc,--fatal-warnings)

if(BUILD_TESTING)
    add_executable(test_macos_border "${PORT_DIR}/tests/native/macos_border.c")
    target_link_libraries(test_macos_border PRIVATE winhttp SDL2::SDL2-static)
endif()

function(inner_targets)
    if(REWRAITHED_ANDROID_GAME)
        target_sources(rewraithed PRIVATE "${PORT_DIR}/android/src/controls.c")
        if(REWRAITHED_ANDROID_DS)
            target_sources(rewraithed PRIVATE "${PORT_DIR}/android/src/companion.c" "${PORT_DIR}/android/src/room_map.c"
                "${PORT_DIR}/map/room_map.c")
            set_source_files_properties("${PORT_DIR}/src/debug_player.c" "${PORT_DIR}/src/warpgate_hooks.c"
                PROPERTIES COMPILE_DEFINITIONS PORT_ANDROID_PANEL)
        else()
            set_property(SOURCE "${PORT_DIR}/psycross/psyx_port.cpp" APPEND PROPERTY COMPILE_DEFINITIONS PORT_ANDROID_TOUCH)
        endif()
        set_source_files_properties("${PORT_DIR}/src/pc_main.c" "${PORT_DIR}/src/modern_controls.c" PROPERTIES COMPILE_DEFINITIONS PORT_ANDROID_CONTROLS)
    endif()
    # Media Foundation and WASAPI, then glad.c, which inside_gl.c replaces
    set_source_files_properties("${PORT_DIR}/src/native/mpeg2_decoder.c" "${PORT_DIR}/src/native/wasapi_exclusive.cpp"
        "${PSYCROSS_DIR}/src/render/glad.c" PROPERTIES HEADER_FILE_ONLY TRUE)
    set_source_files_properties("${LINUX_DIR}/src/psx_rng.c" PROPERTIES COMPILE_DEFINITIONS PORT_NATIVE)
    target_compile_options(psycross PRIVATE "$<$<COMPILE_LANGUAGE:C>:SHELL:-include assert.h>"
        # SDL's settings for unknown systems do not include these.
        "$<$<COMPILE_LANGUAGE:CXX>:SHELL:-include stdlib.h -include math.h -Wno-c++11-narrowing>")
    foreach(game IN ITEMS rewraithed rewraithed-jly14)
        target_sources(${game} PRIVATE "${LINUX_DIR}/src/psx_rng.c")
        target_include_directories(${game} PRIVATE "${LINUX_DIR}/include")
        target_compile_definitions(${game} PRIVATE $<$<CONFIG:Debug>:_DEBUG>)
        get_target_property(options ${game} COMPILE_OPTIONS)
        set_property(TARGET ${game} PROPERTY COMPILE_OPTIONS
            "SHELL:-include '${LINUX_DIR}/include/port/linux_crt.h'" ${options}
            "$<$<COMPILE_LANGUAGE:C>:SHELL:-include '${MACOS_DIR}/include/port/macos_declarations.h'>"
            -Werror=return-type
            $<$<COMPILE_LANGUAGE:C>:-Wno-error=implicit-function-declaration>
            $<$<COMPILE_LANGUAGE:C>:-Wno-error=int-conversion>)
    endforeach()
endfunction()
cmake_language(DEFER CALL inner_targets)
