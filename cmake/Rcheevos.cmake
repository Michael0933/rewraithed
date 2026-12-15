# rcheevos (MIT, third_party/rcheevos): RetroAchievements' client library,
# for the US release's achievement set in casual mode (port/src/achievements.c).
# The game hashes the disc itself, so rhash's disc readers are left out; only
# its MD5 is needed (the server API signs unlocks with it).
set(RCHEEVOS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/rcheevos")
if(NOT EXISTS "${RCHEEVOS_DIR}/src/rc_client.c")
    message(FATAL_ERROR "rcheevos submodule missing: run 'git submodule update --init'.")
endif()

file(GLOB _rc_runtime "${RCHEEVOS_DIR}/src/rcheevos/*.c")
file(GLOB _rc_api "${RCHEEVOS_DIR}/src/rapi/*.c")
add_library(rcheevos STATIC
    ${_rc_runtime}
    ${_rc_api}
    "${RCHEEVOS_DIR}/src/rc_client.c"
    "${RCHEEVOS_DIR}/src/rc_compat.c"
    "${RCHEEVOS_DIR}/src/rc_util.c"
    "${RCHEEVOS_DIR}/src/rc_version.c"
    "${RCHEEVOS_DIR}/src/rhash/md5.c"
)
target_include_directories(rcheevos PUBLIC "${RCHEEVOS_DIR}/include")
target_compile_definitions(rcheevos PRIVATE _CRT_SECURE_NO_WARNINGS)
if(MSVC)
    target_compile_options(rcheevos PRIVATE /W1)
endif()
