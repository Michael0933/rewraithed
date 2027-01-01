cmake_minimum_required(VERSION 3.24)

set(CMAKE_OSX_DEPLOYMENT_TARGET 15.0 CACHE STRING "The oldest macOS the build is for")

cmake_host_system_information(RESULT _os QUERY OS_NAME)
if(_os STREQUAL "Linux" AND NOT CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/cmake/Linux-i686.cmake")
endif()

project(rewraithed LANGUAGES C CXX)

# Fixups that only remove text have an empty REPLACE (cmake 3.31 and later warn).
if(POLICY CMP0174)
    cmake_policy(SET CMP0174 NEW)
endif()

# Shown by the launcher; bump with each release (v0.99x is Beta 24).
set(REWRAITHED_VERSION "0.99x")
# For the launcher only: "stable" or the commit of a nightly (.github/workflows/release.yml). Others do not update.
set(REWRAITHED_BUILD "" CACHE STRING "Kind of official build")

# Discord Rich Presence: the Application ID of the "Rewraithed" application
# in the Discord Developer Portal (discord.com/developers/applications).
# Empty leaves Rich Presence out.
set(REWRAITHED_DISCORD_APP_ID "1573080556147576943")

# Macs run no 32-bit programs. Their build starts this one again, for WebAssembly.
if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    include(cmake/MacOS.cmake)
    return()
endif()
# Nor do newer Android devices (tools/build_android.py).
if(ANDROID)
    include(cmake/Android.cmake)
    return()
endif()

# The decompiled game stores pointers in 32-bit fields and links GPU primitives
# through 24-bit addresses, so the port is 32-bit only for now.
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "rewraithed must be built as a 32-bit target (e.g. -A Win32).")
endif()

set(SOULRE_DIR   "${CMAKE_CURRENT_SOURCE_DIR}/soul-re")
set(PSYCROSS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/PsyCross")
set(PORT_DIR     "${CMAKE_CURRENT_SOURCE_DIR}/port")

if(NOT EXISTS "${SOULRE_DIR}/src/Game")
    message(FATAL_ERROR "soul-re submodule missing: run 'git submodule update --init'.")
endif()

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# MSVC run-time checks (/RTC1) stop on reads of uninitialised locals, which
# the decompiled PSX code does in places where the value is never used.
if(MSVC)
    string(REPLACE "/RTC1" "" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
    string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    include(cmake/Linux.cmake)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "WASI")
    include(cmake/MacOS-game.cmake)
else()
    include(cmake/Dependencies.cmake)
endif()
include(cmake/Hasm.cmake)
include(cmake/Rcheevos.cmake)

# The game, once per version: rewraithed.exe plays the US release,
# rewraithed-jly14.exe the July 14 prototype. Game.cmake also prepares the patched
# PsyCross files.
set(GAME_VERSION JLY14)
set(GAME_TARGET rewraithed-jly14)
include(cmake/Game.cmake)
set(GAME_VERSION RETAIL)
set(GAME_TARGET rewraithed)
include(cmake/Game.cmake)

# ANGLE, for the Direct3D 11 renderer (port/psycross/direct3d.cpp)
if(WIN32)
    set(ANGLE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/angle")
    add_custom_target(angle ALL
        COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:rewraithed>"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${ANGLE_DIR}/libEGL.dll" "${ANGLE_DIR}/libGLESv2.dll"
            "$<TARGET_FILE_DIR:rewraithed>"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${ANGLE_DIR}/LICENSE" "$<TARGET_FILE_DIR:rewraithed>/ANGLE-LICENSE.txt"
        VERBATIM
    )
    add_dependencies(rewraithed angle)
    add_dependencies(rewraithed-jly14 angle)
endif()

include(cmake/PsyCross.cmake)
include(cmake/Launcher.cmake)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    linux_targets()
endif()
if(MSVC)
    include(port/tests/hasm_windows.cmake)
    include(port/tests/software.cmake)
    add_executable(test_minimap EXCLUDE_FROM_ALL port/tests/native/minimap.c port/map/minimap_input.c)
    target_include_directories(test_minimap PRIVATE port/include port/shared)
    target_link_libraries(test_minimap PRIVATE SDL2::SDL2-static)
endif()
