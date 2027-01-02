add_executable(test_memory native/memory.c "${PORT_DIR}/src/native/psx_memory_win32.c" "${LINUX_DIR}/src/startup.c")
target_compile_options(test_memory PRIVATE -UNDEBUG)
target_include_directories(test_memory PRIVATE "${PORT_DIR}/include")
target_link_libraries(test_memory PRIVATE winhttp)
add_test(NAME memory COMMAND ${PORT_TEST_RUNNER} $<TARGET_FILE:test_memory>)

add_executable(test_bc7 native/bc7.c "${PORT_DIR}/src/bc7.c")
target_compile_options(test_bc7 PRIVATE -UNDEBUG)
target_include_directories(test_bc7 PRIVATE "${PORT_DIR}/include")
add_test(NAME bc7 COMMAND ${PORT_TEST_RUNNER} $<TARGET_FILE:test_bc7>)

add_executable(test_proto_disc native/proto_disc.c "${PORT_DIR}/shared/proto_disc.c" "${PORT_DIR}/shared/proto_areas.c"
    "${PORT_DIR}/shared/proto_convert.c" "${PORT_DIR}/shared/game_folders.c")
target_compile_options(test_proto_disc PRIVATE -UNDEBUG -Wno-format-truncation "SHELL:-include '${LINUX_DIR}/include/port/linux_crt.h'")
target_compile_definitions(test_proto_disc PRIVATE PORT_NATIVE)
target_include_directories(test_proto_disc PRIVATE "${PORT_DIR}/shared" common)
target_link_libraries(test_proto_disc PRIVATE psycross winhttp)
add_test(NAME proto_disc COMMAND ${PORT_TEST_RUNNER} $<TARGET_FILE:test_proto_disc>)

include(software.cmake)
set_target_properties(test_software PROPERTIES EXCLUDE_FROM_ALL FALSE)
add_test(NAME software COMMAND ${PORT_TEST_RUNNER} $<TARGET_FILE:test_software>)

add_test(NAME publish_release COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/ci/publish_release.sh")
add_test(NAME update COMMAND "${CMAKE_BINARY_DIR}/launcher/test_update")
add_test(NAME launcher COMMAND "${CMAKE_BINARY_DIR}/launcher/test_launcher")
set_tests_properties(launcher PROPERTIES TIMEOUT 60 ENVIRONMENT
    "QT_QPA_PLATFORM=offscreen;SDL_VIDEODRIVER=dummy;LD_LIBRARY_PATH=${CMAKE_BINARY_DIR}/launcher/test_curl")

# game_regression(<name> <source> "<game modules>" [SOURCES <file>...] [WRAP <function>...] [HASM] [PARTIAL] [RETAIL])
# Recompile the selected modules of each game with a trap on unhandled zero divisors.
# HASM: link the game's assembly and its C versions. PARTIAL: the modules name functions of others, which the test does not call.
# RETAIL: no July test, as -uncut needs the retail game. daylight, warp_gates and room_change have one, as they
# also check the game without -uncut, and spirit_glyph for the July files that its fixups change.
function(game_regression name source modules)
    cmake_parse_arguments(PARSE_ARGV 3 arg "HASM;PARTIAL;RETAIL" "" "SOURCES;WRAP")
    if("STATE" IN_LIST modules)
        list(APPEND modules menu_messages)      # CIRC_Alloc calls it
    endif()
    set(variants retail jly14)
    if(arg_RETAIL)
        set(variants retail)
    endif()
    foreach(variant IN LISTS variants)
        set(game_target rewraithed)
        if(variant STREQUAL "jly14")
            set(game_target rewraithed-jly14)
        endif()
        get_target_property(game_sources ${game_target} SOURCES)
        set(test_sources "")
        foreach(module IN LISTS modules)
            foreach(path IN LISTS game_sources)
                if(path MATCHES "/${module}(-JLY14)?[.]c$")
                    list(APPEND test_sources "${path}")
                    get_source_file_property(options "${path}" TARGET_DIRECTORY ${game_target} COMPILE_OPTIONS)
                    if(options)
                        set_source_files_properties("${path}" PROPERTIES COMPILE_OPTIONS "${options}")
                    endif()
                endif()
            endforeach()
        endforeach()
        set(test_target test_${name}_${variant})
        add_executable(${test_target} "${source}" ${test_sources} ${arg_SOURCES} "${LINUX_DIR}/src/psx_rng.c")
        set_property(TARGET ${test_target} PROPERTY C_STANDARD 11)
        target_include_directories(${test_target} PRIVATE "$<TARGET_PROPERTY:${game_target},INCLUDE_DIRECTORIES>" "${PORT_DIR}/src")
        target_compile_definitions(${test_target} PRIVATE "$<TARGET_PROPERTY:${game_target},COMPILE_DEFINITIONS>")
        # Ubuntu's gcc sets _FORTIFY_SOURCE. The checked functions of <unistd.h> get their names from __asm__, which
        # port/prefix.h removes, so a test that includes this header does not link.
        target_compile_options(${test_target} PRIVATE "$<TARGET_PROPERTY:${game_target},COMPILE_OPTIONS>"
            -UNDEBUG -U_FORTIFY_SOURCE -ffunction-sections -fdata-sections)
        if(NOT arg_SOURCES MATCHES "startup")
            target_compile_options(${test_target} PRIVATE
                -fsanitize=integer-divide-by-zero -fsanitize-undefined-trap-on-error)
        endif()
        target_link_options(${test_target} PRIVATE -Wl,--gc-sections -no-pie)
        foreach(function IN LISTS arg_WRAP)
            target_link_options(${test_target} PRIVATE -Wl,--wrap=${function})
        endforeach()
        if(arg_PARTIAL)
            target_link_options(${test_target} PRIVATE -Wl,--unresolved-symbols=ignore-all)
        endif()
        if(arg_HASM)
            target_link_libraries(${test_target} PRIVATE hasm_${variant})
        endif()
        target_link_libraries(${test_target} PRIVATE psycross winhttp)
        add_test(NAME ${name}_${variant} COMMAND ${PORT_TEST_RUNNER} $<TARGET_FILE:${test_target}>)
        set_tests_properties(${name}_${variant} PROPERTIES TIMEOUT 10)
    endforeach()
endfunction()

if(TARGET rewraithed-jly14)
    # the C versions of the game's assembly, for the tests with HASM
    foreach(variant IN ITEMS retail jly14)
        set(game_target rewraithed)
        if(variant STREQUAL "jly14")
            set(game_target rewraithed-jly14)
        endif()
        add_library(hasm_${variant} STATIC "${PORT_DIR}/src/hasm/hasm_math.c" "${PORT_DIR}/src/hasm/hasm_quat.c"
            "${PORT_DIR}/src/hasm/hasm_collide.c" "${PORT_DIR}/src/hasm/hasm_bsp.c" "${PORT_DIR}/src/hasm/hasm_vm.c"
            "${PORT_DIR}/src/hasm/hasm_transform.c" "${PORT_DIR}/src/hasm/hasm_draw_model.c"
            "${PORT_DIR}/src/hasm/hasm_terrain.c" "${PORT_DIR}/src/hasm/hasm_polygon.c"
            "${PORT_DIR}/src/hasm/hasm_split_model.c" common/no_sines.c)
        set_property(TARGET hasm_${variant} PROPERTY C_STANDARD 11)
        target_include_directories(hasm_${variant} PRIVATE "$<TARGET_PROPERTY:${game_target},INCLUDE_DIRECTORIES>")
        target_compile_definitions(hasm_${variant} PRIVATE "$<TARGET_PROPERTY:${game_target},COMPILE_DEFINITIONS>")
        target_compile_options(hasm_${variant} PRIVATE "$<TARGET_PROPERTY:${game_target},COMPILE_OPTIONS>"
            -ffunction-sections -fdata-sections)
    endforeach()

    set_source_files_properties(
        "${LINUX_DIR}/src/psx_rng.c"
        "${LINUX_DIR}/src/startup.c"
        "${PORT_DIR}/shared/area_convert.c"
        "${PORT_DIR}/shared/e3_levels.c"
        "${PORT_DIR}/shared/proto_areas.c"
        "${PORT_DIR}/shared/proto_convert.c"
        "${PORT_DIR}/shared/defiance_level.c"
        "${PORT_DIR}/shared/game_folders.c"
        "${PORT_DIR}/shared/lost_levels.c"
        "${PORT_DIR}/shared/mod_list.c"
        "${PORT_DIR}/shared/proto_disc.c"
        "${PORT_DIR}/shared/settings.c"
        "${PORT_DIR}/shared/subtitle_files.c"
        "${PORT_DIR}/shared/voice_files.c"
        "${PORT_DIR}/src/native/disc_folder_win32.c"
        "${PORT_DIR}/src/native/mods_folder_win32.c"
        "${PORT_DIR}/src/native/replace_file.c"
        PROPERTIES COMPILE_DEFINITIONS "PORT_NATIVE;_GNU_SOURCE"
    )
    set_source_files_properties(native/rng_contract_host.c PROPERTIES COMPILE_DEFINITIONS PORT_NATIVE)   # libc's rand
    set_source_files_properties(game/frame_flip.c PROPERTIES COMPILE_DEFINITIONS _GNU_SOURCE)     # a signal's registers
    # code that runs in play
    game_regression(hunter_flame game/hunter_flame.c "hunter;MATH3D" PARTIAL)
    game_regression(warp_gates game/warp_gates.c "warpgate_hooks;STREAM" PARTIAL)
    game_regression(reaver game/reaver.c "REAVER;FX" HASM PARTIAL)
    game_regression(reaver_hold game/reaver_hold.c "" PARTIAL)     # includes ATTACK.c
    game_regression(reaver_hits game/reaver_hits.c "uncut_glyphs;uncut_imbue;uncut_reaver;uncut_reaver_blast;uncut_spirit;uncut_force;REAVER;MONMSG;MONSTER;MONLIB;MATH3D;STATE;aluka" PARTIAL
        WRAP MonsterMessage MON_PlayAnim MON_PlayAnimFromList MON_AnimPlaying MON_SetUpKnockBack)
    game_regression(worshipper_knives game/worshipper_knives.c "WORSHIP;HUMAN" PARTIAL)
    game_regression(second_hit game/second_hit.c "STATE;MATH3D" PARTIAL WRAP G2EmulationSwitchAnimation)
    game_regression(menu_messages game/menu_messages.c "INSTANCE;MATH3D;MONAPI;MONMSG;STATE" HASM PARTIAL)
    game_regression(path_camera game/path_camera.c "CAMERA;SPLINE;MATH3D;VM" HASM PARTIAL)
    game_regression(room_change game/room_change.c "load_hooks;GAMELOOP;STRMLOAD" PARTIAL WRAP SDL_GetTicks)
    game_regression(saved_room game/saved_room.c "canyon_doors;uncut_imbue;event_variable;hints;uncut_sacrifice;uncut_saves;INSTANCE;SCRIPT;SPLINE;SAVEINFO;MATH3D" HASM PARTIAL)
    game_regression(daylight game/daylight.c
        "daylight;GAMELOOP;STREAM;MONLIB;RAZIEL;RAZLIB;SOUND;AADLIB;event_variable;music_change;uncut_priestess;SAVEINFO;VM;warpgate_hooks" HASM PARTIAL)
    game_regression(object_sounds game/object_sounds.c "GAMELOOP;INSTANCE;SOUND;STREAM;gpu_hooks" HASM PARTIAL)
    game_regression(save_menu game/save_menu.c "memcard;uncut_saves;mcardx;mcardx_table;mcardx_data;game_data;MEMCARD;MENU;SAVEINFO" PARTIAL)
    game_regression(lost_rooms game/lost_rooms.c "mod_files;uncut_files;area_convert;lost_levels;mods_folder_win32;disc_folder_win32;LOAD3D" PARTIAL
        WRAP CdSearchFile lost_levels_ready lost_levels_find_remaster LOAD_InitCdLoader_psx LOAD_GetBigFileEntryByHash_psx)
    game_regression(e3_levels game/e3_levels.c "area_convert;e3_levels;lost_levels;proto_areas;proto_disc;proto_convert;game_folders;defiance_level" RETAIL PARTIAL
        WRAP GetModuleFileNameA port_fopen)
    game_regression(path_signal game/path_signal.c "path_signal;SIGNAL" PARTIAL)
    game_regression(speech_volume game/speech_volume.c "MENUDEFS;SOUND;VOICEXA" SOURCES "${PORT_DIR}/src/spu.c")
    foreach(variant IN ITEMS retail jly14)
        # no fault: with -fsanitize, GCC does not see that putCdCommand gets at most the 4 bytes of its room
        target_compile_options(test_speech_volume_${variant} PRIVATE -Wno-stringop-overflow)
    endforeach()
    game_regression(music_change game/music_change.c "event_variable;music_change;uncut_priestess;SOUND;AADLIB;AADSEQEV;AADSQCMD;RAZIEL" PARTIAL WRAP port_event_variable)
    game_regression(frame_flip game/frame_flip.c "GAMELOOP;MAIN;hasm_system" PARTIAL WRAP PutDispEnv DrawSync)
    set(settings_sources "${PORT_DIR}/shared/settings.c" "${PORT_DIR}/shared/mod_list.c" "${PORT_DIR}/shared/game_folders.c")
    game_regression(game_options game/game_options.c "game_options;language;MENU;MENUDEFS;MENUUTIL" PARTIAL SOURCES ${settings_sources})
    game_regression(modern_controls game/modern_controls.c "game_options;language;modern_controls;input_hooks;gpu_hooks;CAMERA;GAMEPAD;MENU;MENUDEFS;MATH3D" HASM PARTIAL
        SOURCES ${settings_sources} WRAP SDL_GetKeyboardFocus SDL_SetRelativeMouseMode SDL_GetRelativeMouseState)
    game_regression(hints game/hints.c "hints;event_variable;language;uncut_content;EVENT" PARTIAL)
    game_regression(button_icons game/button_icons.c "button_icons;button_art;FONT" PARTIAL WRAP SDL_GetKeyFromScancode DrawSync)
    game_regression(control_settings native/control_settings.c "" SOURCES ${settings_sources} PARTIAL
        WRAP SDL_ShowSimpleMessageBox port_settings_path SDL_GetKeyboardState SDL_GetMouseFocus SDL_GetMouseState
        SDL_GameControllerGetButton SDL_GameControllerGetAxis SDL_GameControllerGetType)
    game_regression(cutscene_skip game/cutscene_skip.c "cutscene_hooks;GAMEPAD" PARTIAL WRAP SDL_GetTicks)
    game_regression(skip_prompt game/skip_prompt.c "skip_prompt;small_text;FONT" PARTIAL WRAP SDL_GetTicks PsyX_PortSetExtTexture)
    game_regression(achievements game/achievements.c "achievements;cutscene_hooks;GAMELOOP;STREAM" RETAIL PARTIAL
        WRAP SDL_GetTicks GAMELOOP_DisplayFrame_psx PreloadAllConnectedUnits STREAM_LoadMainVram)
    target_link_libraries(test_achievements_retail PRIVATE rcheevos)
    game_regression(achievement_list game/achievement_list.c "achievement_list;event_variable;replace_file;uncut_glyphs;uncut_reaver;uncut_reaver_blast;SAVEINFO;EVENT;MONMSG;MONSTER;MONLIB;SLUAGH;STATE" RETAIL
        HASM PARTIAL WRAP MON_PlayAnim MON_SetUpKnockBack)
    game_regression(achievement_menu game/achievement_menu.c "achievement_list;event_variable;achievement_menu;language;small_text;replace_file;FONT;MENU;MENUDEFS;MENUUTIL" RETAIL PARTIAL)
    game_regression(subtitles game/subtitles.c "subtitles;language;game_options;small_text;subtitle_files;voice_files;area_convert;lost_levels;LOCALSTR;FONT;MENU;MENUDEFS;MENUUTIL;VOICEXA" PARTIAL SOURCES ${settings_sources}
        WRAP GetModuleFileNameA port_fopen)
    game_regression(voices game/voices.c "voices;voice_files;subtitle_files;area_convert;lost_levels;main_hooks;spu;cd_drive;VOICEXA" PARTIAL SOURCES ${settings_sources}
        WRAP GetModuleFileNameA port_fopen CdSearchFile SDL_OpenAudioDevice)
    foreach(variant IN ITEMS retail jly14)
        target_compile_options(test_voices_${variant} PRIVATE -Wno-stringop-overflow)     # as test_speech_volume
    endforeach()
    game_regression(debug_menu game/debug_menu.c "DEBUG" PARTIAL)

    game_regression(melchiah native/melchiah.c "skinbos;MONAPI;MATH3D;STATE")
    game_regression(rng native/rng_contract.c "skinbos" SOURCES native/rng_contract_peer.c native/rng_contract_host.c)
    game_regression(psyq_extra native/psyq_extra.c "psyq_extra")
    game_regression(hasm native/hasm.c "VM;MATH3D" HASM PARTIAL)
    foreach(variant IN ITEMS retail jly14)
        target_link_libraries(test_hasm_${variant} PRIVATE rewraithed_hasm_reference)
        set_tests_properties(hasm_${variant} PROPERTIES TIMEOUT 120)     # millions of comparisons, slow in Debug
    endforeach()
    game_regression(arithmetic native/arithmetic.c "SOUL" SOURCES "${LINUX_DIR}/src/startup.c")
    game_regression(audio_sequencer native/audio_arithmetic.c "AADLIB;AADSEQEV;AADSQCMD;AADSFX;AADVOICE;MATH3D"
        SOURCES "${PORT_DIR}/src/spu.c" "${LINUX_DIR}/src/startup.c")

    # C++, with PsyCross's headers. They conflict with the game's
    add_library(pgxp_test OBJECT native/pgxp.cpp)
    target_compile_options(pgxp_test PRIVATE -UNDEBUG)
    target_include_directories(pgxp_test PRIVATE "${PORT_DIR}/include")
    target_link_libraries(pgxp_test PRIVATE psycross)
    game_regression(pgxp native/pgxp_clip.c "DRAW" SOURCES $<TARGET_OBJECTS:pgxp_test> HASM PARTIAL)
endif()

include(uncut/tests.cmake)
