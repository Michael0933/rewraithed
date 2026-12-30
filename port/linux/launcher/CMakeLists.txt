# rewraithed-launcher for Linux: the Windows launcher's sources on port/linux/win32
# (built by cmake/Linux.cmake).
cmake_minimum_required(VERSION 3.24)
project(rewraithed-launcher LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(PORT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../..")
set(LINUX_DIR "${PORT_DIR}/linux")
set(RCHEEVOS_DIR "${PORT_DIR}/../third_party/rcheevos/src")

include(FetchContent)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
set(SDL_SHARED OFF CACHE BOOL "")
set(SDL_TEST OFF CACHE BOOL "")
set(SDL_AUDIO OFF CACHE BOOL "")
FetchContent_Declare(SDL2)   # the games' copy
FetchContent_MakeAvailable(SDL2)
target_compile_options(SDL2-static PRIVATE -w)

file(GLOB sources CONFIGURE_DEPENDS "${PORT_DIR}/launcher/*.c" "${PORT_DIR}/shared/*.c")
add_library(launcher_qt STATIC ${sources} win32_qt.cpp "${LINUX_DIR}/src/win32.c" "${LINUX_DIR}/src/winhttp.c"
    "${RCHEEVOS_DIR}/rapi/rc_api_common.c" "${RCHEEVOS_DIR}/rc_util.c" "${RCHEEVOS_DIR}/rc_compat.c")
target_include_directories(launcher_qt PUBLIC "${LINUX_DIR}/win32" "${PORT_DIR}/launcher" "${PORT_DIR}/shared" "${RCHEEVOS_DIR}" "${RCHEEVOS_DIR}/../include" .)
target_compile_definitions(launcher_qt PUBLIC UNICODE _UNICODE REWRAITHED_VERSION=L"${REWRAITHED_VERSION}"
    REWRAITHED_BUILD="${REWRAITHED_BUILD}")
target_compile_options(launcher_qt PRIVATE
    -Wno-format-truncation  # a path that is cut to its buffer names no file
    "$<$<COMPILE_LANGUAGE:C>:SHELL:-DPORT_NATIVE -include '${LINUX_DIR}/include/port/linux_crt.h'>")
target_link_libraries(launcher_qt PUBLIC Qt6::Widgets SDL2-static)

add_executable(rewraithed-launcher main.cpp)
set_target_properties(rewraithed-launcher PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${OUTPUT_DIR}")
target_link_libraries(rewraithed-launcher PRIVATE launcher_qt)
qt_add_resources(rewraithed-launcher launcher_art PREFIX "/" BASE "${PORT_DIR}/../art"
    FILES "${PORT_DIR}/../art/rewraithed-launcher.ico")
include("${PORT_DIR}/../cmake/EditorPlugin.cmake")
editor_plugin(rewraithed-launcher)

# Downloads the real Blender and starts the editor in it (.github/workflows/editor.yml)
add_executable(test_editor EXCLUDE_FROM_ALL ../../tests/launcher/editor.c)
target_compile_definitions(test_editor PRIVATE PORT_NATIVE)
target_link_libraries(test_editor PRIVATE launcher_qt)
editor_plugin(test_editor)

if(BUILD_TESTING)
    add_executable(test_launcher ../../tests/launcher/launcher.cpp)
    target_link_libraries(test_launcher PRIVATE launcher_qt)
    set_target_properties(test_launcher PROPERTIES AUTOMOC ON)
    editor_plugin(test_launcher)
    add_executable(test_update ../../tests/native/update.c)
    target_compile_definitions(test_update PRIVATE PORT_NATIVE)
    target_link_libraries(test_update PRIVATE launcher_qt)
    add_library(test_curl MODULE ../../tests/launcher/curl.c)
    set_target_properties(test_curl PROPERTIES PREFIX "" OUTPUT_NAME libcurl SUFFIX .so.4
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test_curl")
endif()
