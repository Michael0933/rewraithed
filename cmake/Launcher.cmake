# rewraithed-launcher: a small Windows dialog that edits rewraithed.ini and
# starts the game. Built next to rewraithed.exe.

if(NOT WIN32)
    return()
endif()

add_executable(rewraithed-launcher WIN32
    "${PORT_DIR}/launcher/launcher.c"
    "${PORT_DIR}/launcher/controls.c"
    "${PORT_DIR}/launcher/joystick.c"
    "${PORT_DIR}/launcher/qols.c"
    "${PORT_DIR}/launcher/ra_window.c"
    "${PORT_DIR}/launcher/earlier.c"
    "${PORT_DIR}/launcher/mods_window.c"
    "${PORT_DIR}/launcher/update.c"
    "${PORT_DIR}/launcher/update_window.c"
    "${PORT_DIR}/launcher/editor.c"
    "${PORT_DIR}/launcher/editor_window.c"
    "${PORT_DIR}/launcher/popup.c"
    "${PORT_DIR}/shared/settings.c"
    "${PORT_DIR}/shared/game_folders.c"
    "${PORT_DIR}/launcher/find_folder.c"
    "${PORT_DIR}/shared/dc_disc.c"
    "${PORT_DIR}/shared/proto_disc.c"
    "${PORT_DIR}/shared/proto_areas.c"
    "${PORT_DIR}/shared/proto_convert.c"
    "${PORT_DIR}/shared/pc_disc.c"
    "${PORT_DIR}/shared/mod_list.c"
    "${PORT_DIR}/shared/mod_folders.c"
    "${PORT_DIR}/shared/sr2_disc.c"
    "${PORT_DIR}/shared/area_convert.c"
    "${PORT_DIR}/shared/lost_levels.c"
    "${PORT_DIR}/shared/subtitle_files.c"
    "${PORT_DIR}/shared/voice_files.c"
    "${PORT_DIR}/shared/defiance_level.c"
    "${PORT_DIR}/shared/e3_levels.c"
    "${PORT_DIR}/res/launcher.rc"
)

target_include_directories(rewraithed-launcher PRIVATE "${PORT_DIR}/shared" "${PORT_DIR}/launcher" "${RCHEEVOS_DIR}/src")
target_compile_definitions(rewraithed-launcher PRIVATE _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE
    REWRAITHED_VERSION=L"${REWRAITHED_VERSION}" REWRAITHED_BUILD="${REWRAITHED_BUILD}")
target_link_libraries(rewraithed-launcher PRIVATE rcheevos comctl32 winhttp bcrypt advapi32 shell32 ole32 uuid)

# The checks and the install of an update. Not part of the default build:
#   cmake --build build --config Release --target test_update
add_executable(test_update EXCLUDE_FROM_ALL "${PORT_DIR}/tests/native/update.c" "${PORT_DIR}/launcher/update.c")
target_include_directories(test_update PRIVATE "${PORT_DIR}/launcher" "${RCHEEVOS_DIR}/src")
target_compile_definitions(test_update PRIVATE _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE
    REWRAITHED_VERSION=L"${REWRAITHED_VERSION}" REWRAITHED_BUILD="")
target_link_libraries(test_update PRIVATE rcheevos winhttp bcrypt)

# Downloads the real Blender and starts the editor in it (.github/workflows/editor.yml)
add_executable(test_editor EXCLUDE_FROM_ALL
    "${PORT_DIR}/tests/launcher/editor.c"
    "${PORT_DIR}/launcher/editor.c"
    "${PORT_DIR}/launcher/editor_window.c"
    "${PORT_DIR}/launcher/popup.c"
    "${PORT_DIR}/launcher/find_folder.c"
    "${PORT_DIR}/launcher/update.c"
    "${PORT_DIR}/shared/mod_list.c"
    "${PORT_DIR}/shared/settings.c"
    "${PORT_DIR}/shared/game_folders.c"
    "${PORT_DIR}/shared/proto_disc.c"
    "${PORT_DIR}/shared/proto_areas.c"
    "${PORT_DIR}/shared/proto_convert.c"
    "${PORT_DIR}/res/launcher.rc"
)
target_include_directories(test_editor PRIVATE "${PORT_DIR}/shared" "${PORT_DIR}/launcher" "${RCHEEVOS_DIR}/src")
target_compile_definitions(test_editor PRIVATE _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE
    REWRAITHED_VERSION=L"${REWRAITHED_VERSION}" REWRAITHED_BUILD="")
target_link_libraries(test_editor PRIVATE rcheevos winhttp bcrypt advapi32 ole32 uuid)

include(cmake/EditorPlugin.cmake)
editor_plugin(rewraithed-launcher)
editor_plugin(test_editor)

# the game and the launcher go together
add_dependencies(rewraithed-launcher rewraithed rewraithed-jly14)
