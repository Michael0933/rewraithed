# The tests of what exists only for -uncut. CMakeLists.txt includes this file, so the paths start in port/tests.
# A test of shared code, with and without -uncut, is in game/.
add_executable(test_uncut_map_files uncut/native/uncut_map_files.c "${PORT_DIR}/src/native/uncut_map_files.c" "${PORT_DIR}/src/native/disc_folder_win32.c"
    "${PORT_DIR}/shared/game_folders.c" "${PORT_DIR}/shared/proto_disc.c")
target_compile_options(test_uncut_map_files PRIVATE -Wno-format-truncation "SHELL:-include '${LINUX_DIR}/include/port/linux_crt.h'")
target_compile_definitions(test_uncut_map_files PRIVATE PORT_NATIVE _GNU_SOURCE PORT_RETAIL=1 VERSION_RETAIL)
target_include_directories(test_uncut_map_files PRIVATE "${PORT_DIR}/src" "${PORT_DIR}/shared" common)
target_link_libraries(test_uncut_map_files PRIVATE psycross winhttp)
add_test(NAME uncut_map_files COMMAND ${PORT_TEST_RUNNER} $<TARGET_FILE:test_uncut_map_files>)

if(TARGET rewraithed-jly14)
    # these include files of soul-re, which call functions without a prototype
    set_source_files_properties(uncut/game/crate_menu.c uncut/game/possession_health.c uncut/game/reaver_element.c
        PROPERTIES COMPILE_OPTIONS -Wno-implicit-function-declaration)

    # the port's files that make level files
    set(room_modules "uncut_link;uncut_place;uncut_textures;uncut_script;uncut_image;area_convert;lost_levels;game_folders")
    game_regression(kain2_chrono uncut/builders/kain2_chrono.c "uncut_kain2;uncut_pillars_story;uncut_script;uncut_image;EVENT;LOAD3D;RESOLVE;SPLINE" RETAIL)
    game_regression(guard_scene uncut/builders/guard_scene.c "uncut_guard_scene;uncut_script;uncut_image;EVENT;LOAD3D;RESOLVE;SPLINE" RETAIL)
    game_regression(turel_scene uncut/builders/turel_scene.c
        "uncut_turel_banners;uncut_turel_end;uncut_turel_gate;uncut_turel_intro;uncut_turel_scene;uncut_turel_stand;uncut_turel_water;uncut_february_water;uncut_spirit_cast;${room_modules};ANIMG2;EVENT;LOAD3D;RESOLVE;SPLINE" RETAIL)
    # turel_stand.c includes ANIMG2.c
    game_regression(turel_stand uncut/builders/turel_stand.c "uncut_turel_stand;uncut_spirit_cast;uncut_image;LOAD3D;POOLMMG2;RESOLVE" RETAIL PARTIAL)
    game_regression(lair_retreat uncut/builders/lair_retreat.c
        "uncut_retreat_door;uncut_routes;${room_modules};COLLIDE;EVENT;LOAD3D;RESOLVE;SIGNAL;SPLINE" RETAIL PARTIAL)
    set(kain3_modules "uncut_kain3;uncut_kain3_arena;uncut_kain3_fight;uncut_kain3_hall;uncut_kain3_intro;uncut_kain3_lock;uncut_kain3_scene;uncut_reaver_door;uncut_red_effects;uncut_spirit_cast;uncut_stage;uncut_routes;proto_convert;${room_modules}")
    game_regression(kain3 uncut/builders/kain3.c "${kain3_modules}" RETAIL SOURCES uncut/common/kain3_rooms.c)
    game_regression(kain3_scenes uncut/builders/kain3_scenes.c "${kain3_modules};EVENT;LOAD3D;RESOLVE;SIGNAL;SPLINE" RETAIL PARTIAL SOURCES uncut/common/kain3_rooms.c)
    game_regression(forges uncut/builders/forges.c "uncut_forge_bowl;uncut_forge_scene;uncut_sunlight_forge;uncut_water_forge;${room_modules}" RETAIL)
    # link.c, lair_light.c, lair_retreat.c, smokestack.c and oracle_route.c include the file that they test
    game_regression(link uncut/builders/link.c "proto_convert;${room_modules}" RETAIL)
    game_regression(tiles uncut/builders/tiles.c "uncut_tiles;${room_modules}" RETAIL)
    # lair_light, lair_retreat and turel_scene have a straighten_tiles of their own: their rooms are too small for its counts. The first two have no doors either
    game_regression(smokestack uncut/builders/smokestack.c
        "uncut_canyon_balcony;uncut_february_water;uncut_lair_doors;uncut_lair_scenes;uncut_morlock_caves;${room_modules};CAMERA;EVENT;LOAD3D;MATH3D;RESOLVE;SPLINE;VM" RETAIL HASM PARTIAL)
    game_regression(canyon_balcony uncut/builders/canyon_balcony.c "uncut_canyon_balcony;${room_modules}" RETAIL)
    game_regression(lair_light uncut/builders/lair_light.c "uncut_february_water;uncut_lair_state;${room_modules}" RETAIL)
    game_regression(lair_lava uncut/builders/lair_lava.c "uncut_lair_lava;${room_modules}" RETAIL)
    game_regression(lair_doors uncut/builders/lair_doors.c "uncut_lair_doors;${room_modules}" RETAIL)
    game_regression(lair_scenes uncut/builders/lair_scenes.c "uncut_lair_scenes;${room_modules}" RETAIL)
    game_regression(lair_state uncut/builders/lair_state.c "uncut_lair_state;${room_modules};EVENT;LOAD3D;RESOLVE;SPLINE" RETAIL)
    game_regression(oracle_route uncut/builders/oracle_route.c "uncut_morlock_caves;${room_modules}" RETAIL)
    game_regression(morlock_caves uncut/builders/morlock_caves.c "uncut_morlock_caves;${room_modules}" RETAIL)
    game_regression(spirit_altar uncut/builders/spirit_altar.c "uncut_spirit_altar;uncut_stage;${room_modules};EVENT;LOAD3D;RESOLVE;SPLINE" RETAIL)
    game_regression(citadel_night_rooms uncut/builders/citadel_night.c "uncut_citadel_night;uncut_routes;${room_modules};proto_convert" RETAIL PARTIAL)
    game_regression(last_rush_rooms uncut/builders/last_rush.c "uncut_last_rush;uncut_routes;${room_modules};proto_convert" RETAIL PARTIAL)
    game_regression(spirit_forge uncut/builders/spirit_forge.c "uncut_forge_bowl;uncut_forge_scene;${room_modules}" RETAIL)
    game_regression(fire_forge uncut/builders/fire_forge.c "${room_modules}" RETAIL)
    game_regression(sound_forge uncut/builders/sound_forge.c "uncut_forge_scene;${room_modules}" RETAIL)
    game_regression(sound_bell uncut/builders/sound_bell.c "uncut_sound_bell;${room_modules}" RETAIL)
    game_regression(stone_forge uncut/builders/stone_forge.c "uncut_stone_forge;uncut_forge_scene;${room_modules}" RETAIL)
    game_regression(sound_way uncut/builders/sound_way.c "${room_modules}" RETAIL)
    game_regression(sunlight_way uncut/builders/sunlight_way.c "${room_modules}" RETAIL)
    # tower_window.c includes uncut_tower_window.c
    game_regression(tower_window uncut/builders/tower_window.c "uncut_citadel_night;${room_modules}" RETAIL)
    game_regression(force_altar uncut/builders/force_altar.c "uncut_pillars_story;${room_modules}" RETAIL)
    game_regression(pillars_way uncut/builders/pillars_way.c "${room_modules}" RETAIL)
    # cathedral_pipes.c includes uncut_cathedral_pipes.c
    game_regression(cathedral_pipes uncut/builders/cathedral_pipes.c "uncut_spirit_cast;uncut_stage;${room_modules};CAMERA;EVENT;LOAD3D;MATH3D;RESOLVE;SIGNAL;SPLINE;VM" RETAIL HASM PARTIAL)
    # cathedral_reed.c includes uncut_cathedral_reed.c
    game_regression(cathedral_reed uncut/builders/cathedral_reed.c "uncut_stage;${room_modules};EVENT;LOAD3D;RESOLVE;SPLINE" RETAIL PARTIAL)
    # pinnacle.c includes uncut_pinnacle.c
    game_regression(pinnacle uncut/builders/pinnacle.c "uncut_pinnacle_pipes;uncut_pinnacle_scene;uncut_pinnacle_view;uncut_pinnacle_walls;uncut_squares;uncut_stage;${room_modules};EVENT;LOAD3D;RESOLVE;SPLINE" RETAIL PARTIAL)
    # pipe_views.c includes uncut_pipe_views.c
    game_regression(pipe_views uncut/builders/pipe_views.c "uncut_stage;uncut_view_room;${room_modules};LOAD3D;RESOLVE" RETAIL PARTIAL)
    # ending.c includes uncut_ending_views.c
    game_regression(ending uncut/builders/ending.c
        "uncut_ending;uncut_ending_bridge;uncut_ending_lake;uncut_stage;uncut_view_room;${room_modules};EVENT;LOAD3D;RESOLVE;SPLINE" RETAIL PARTIAL)
    game_regression(pinnacle_view uncut/builders/pinnacle_view.c "uncut_pinnacle_view;uncut_stage;${room_modules};EVENT;LOAD3D;RESOLVE;SPLINE" RETAIL PARTIAL)
    game_regression(pillars_story uncut/builders/pillars_story.c "uncut_pillars_story;${room_modules};EVENT;LOAD3D;RESOLVE;SIGNAL;SPLINE" RETAIL PARTIAL)
    game_regression(story_lines uncut/builders/story_lines.c "uncut_stage;uncut_story_lines;${room_modules};EVENT;LOAD3D;RESOLVE;SAVEINFO;SPLINE" RETAIL PARTIAL)
    game_regression(morlock_water uncut/builders/morlock_water.c
        "uncut_february_water;uncut_morlock_water;${room_modules};EVENT;LOAD3D;PIPE3D;RESOLVE;SAVEINFO;SPLINE" RETAIL PARTIAL)
    # undercity.c includes uncut_undercity_rooms.c
    game_regression(undercity uncut/builders/undercity.c
        "uncut_citadel_night;uncut_undercity;uncut_undercity_water;uncut_routes;${room_modules};proto_convert;CAMERA;COLLIDE;EVENT;INSTANCE;LOAD3D;MATH3D;RESOLVE;SAVEINFO;SIGNAL;SPLINE" RETAIL HASM PARTIAL WRAP area_convert_sixteen_colours)
    # retreat_seal.c includes uncut_retreat_seal.c
    game_regression(retreat_seal uncut/builders/retreat_seal.c "uncut_reaver_door;uncut_stage;${room_modules};EVENT;LOAD3D;RESOLVE;SPLINE" RETAIL PARTIAL)
    # under_priestess.c includes uncut_under_priestess.c
    game_regression(under_priestess uncut/builders/under_priestess.c "uncut_squares;uncut_stage;${room_modules};EVENT;LOAD3D;RESOLVE;SPLINE" RETAIL PARTIAL)
    set_tests_properties(undercity_retail pinnacle_retail PROPERTIES TIMEOUT 30)       # 5 s on a free machine
    game_regression(priestess_story uncut/builders/priestess_story.c "uncut_priestess_story;uncut_stage;${room_modules};EVENT;LOAD3D;RESOLVE;SPLINE" RETAIL)
    game_regression(priestess_scene uncut/builders/priestess_scene.c "uncut_priestess_scene;uncut_stage;${room_modules};EVENT;LOAD3D;RESOLVE;VM" RETAIL HASM PARTIAL)
    game_regression(ids uncut/builders/ids.c "uncut_ids;uncut_script;uncut_image" RETAIL)
    game_regression(priestess_object uncut/builders/priestess_object.c
        "uncut_priestess_object;uncut_spirit_cast;uncut_script;uncut_image;ANIMG2;HUMAN;INSTANCE;LOAD3D;RESOLVE" RETAIL PARTIAL)
    game_regression(voice_sound uncut/builders/voice_sound.c "uncut_voice_sound;uncut_script;uncut_image" RETAIL PARTIAL WRAP CdSearchFile)
    game_regression(lost_music uncut/builders/lost_music.c "uncut_lost_music;uncut_image;LOAD3D;RESOLVE;SOUND;event_variable;music_change;uncut_priestess" RETAIL PARTIAL
        WRAP LOAD_DoesFileExist)
    game_regression(spirit_cast_anim uncut/builders/spirit_cast_anim.c
        "uncut_spirit_cast;uncut_image;uncut_script;LOAD3D;RESOLVE;ANIMG2;ANMG2ILF;POOLMMG2" RETAIL)
    game_regression(monster_clip uncut/builders/monster_clip.c
        "uncut_monster_clip;uncut_spirit_cast;uncut_image;LOAD3D;RESOLVE;MONLIB" RETAIL PARTIAL)

    game_regression(boss_music uncut/builders/boss_music.c "uncut_boss_music;uncut_forge_music;uncut_fire_glyph_music;uncut_priestess_music;uncut_music;AADLIB;AADSEQEV;AADSQCMD" RETAIL PARTIAL)
    game_regression(forge_music uncut/builders/forge_music.c "uncut_forge_music;uncut_fire_glyph_music;uncut_priestess_music;uncut_music;AADLIB;AADSEQEV;AADSQCMD" RETAIL PARTIAL)
    game_regression(glyph_music uncut/builders/glyph_music.c "uncut_glyph_music;uncut_forge_music;uncut_fire_glyph_music;uncut_priestess_music;uncut_music;AADLIB;AADSEQEV;AADSQCMD" RETAIL PARTIAL)
    game_regression(solved_music uncut/builders/solved_music.c "uncut_solved_music;uncut_music;AADLIB;AADSEQEV;AADSQCMD" RETAIL PARTIAL)
    game_regression(ramp_clips uncut/builders/ramp_clips.c "uncut_ramp_clips;uncut_spirit_cast;uncut_image;LOAD3D;RESOLVE" RETAIL PARTIAL)

    game_regression(reaver_icons uncut/builders/reaver_icons.c
        "uncut_reaver_icons;uncut_image;LOAD3D;RESOLVE;VRAM;GLYPH;FX;CAMERA" RETAIL PARTIAL WRAP FX_DrawModel)
    game_regression(spirit_relic uncut/builders/spirit_relic.c "uncut_spirit_relic;uncut_image;LOAD3D;RESOLVE" RETAIL PARTIAL)

    # all builders with the player's own files (REWRAITHED_TEST_FILES), or skipped
    game_regression(disc uncut/disc/disc.c
        "achievement_pictures;cd_drive;uncut_boss_music;uncut_glyph_music;uncut_music;uncut_forge_music;uncut_fire_glyph_music;uncut_priestess_music;uncut_solved_music;uncut_canyon_balcony;uncut_cathedral_pipes;uncut_cathedral_reed;uncut_citadel_night;uncut_content;event_variable;uncut_february_water;uncut_force_altar;uncut_fire_forge;uncut_forge_bowl;uncut_forge_scene;uncut_sunlight_forge;uncut_water_forge;uncut_glyphs;uncut_guard_scene;uncut_ids;uncut_kain2;uncut_kain3;uncut_kain3_arena;uncut_kain3_fight;uncut_kain3_hall;uncut_kain3_intro;uncut_kain3_lock;uncut_kain3_scene;uncut_stage;uncut_lair_doors;uncut_lair_lava;uncut_lair_light;uncut_lair_scenes;uncut_lair_state;uncut_lair_retreat;uncut_last_rush;uncut_lost_music;uncut_monster_clip;uncut_morlock_caves;uncut_morlock_water;uncut_oracle_route;uncut_pillars_story;uncut_pillars_way;uncut_pinnacle;uncut_pinnacle_pipes;uncut_pinnacle_scene;uncut_pinnacle_view;uncut_pinnacle_walls;uncut_pipe_views;uncut_view_room;uncut_ending;uncut_ending_bridge;uncut_ending_lake;uncut_ending_views;uncut_squares;uncut_under_priestess;uncut_priestess_scene;uncut_priestess_story;uncut_priestess_object;uncut_voice_sound;uncut_ramp_clips;uncut_reaver_door;uncut_reaver_icons;uncut_red_effects;uncut_retreat_door;uncut_retreat_seal;uncut_routes;uncut_smokestack;uncut_sound_bell;uncut_sound_forge;uncut_sound_way;uncut_spirit_altar;uncut_spirit_cast;uncut_spirit_forge;uncut_spirit_relic;uncut_stone_forge;uncut_story_lines;uncut_sunlight_way;uncut_tiles;uncut_tower_window;uncut_turel_banners;uncut_turel_end;uncut_turel_gate;uncut_turel_intro;uncut_turel_scene;uncut_turel_stand;uncut_turel_water;uncut_undercity;uncut_undercity_rooms;uncut_undercity_water;${room_modules};proto_convert;proto_disc;ANIMG2;LOAD3D;RESOLVE;STREAM;warpgate_hooks" RETAIL PARTIAL
        WRAP lost_levels_folder)
    set_tests_properties(disc_retail PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)

    # code that runs in play
    game_regression(turel_boss uncut/game/turel_boss.c "uncut_turel;uncut_turel_death;uncut_turel_shot;uncut_turel_throw;uncut_force;uncut_reaver;MONAPI;MONTABLE;REAVER;MATH3D;STATE;ANIMG2;POOLMMG2" RETAIL
        WRAP MonsterMessage MonsterCollide MonsterQuery MonsterProcess port_psx_rand G2Anim_GetSegChannelValue
            G2EmulationInstanceQueryPassedFrame G2EmulationInstanceSwitchAnimationAlpha
            G2EmulationInstanceSetAnimSpeed G2EmulationInstanceQueryAnimation G2EmulationInstanceQueryFrame)
    game_regression(turel_bolt uncut/game/turel_bolt.c "uncut_turel;uncut_turel_death;uncut_turel_shot;uncut_turel_throw;uncut_force;uncut_reaver;uncut_ramp;COLLIDE;PHYSOBS;PHYSICS;REAVER;MATH3D;STATE" RETAIL HASM PARTIAL
        WRAP G2EmulationInstanceQueryPassedFrame G2EmulationInstanceQueryAnimation G2EmulationInstanceSetAnimation
            G2EmulationInstanceSetMode)
    game_regression(force_projectile uncut/game/force_projectile.c "uncut_glyphs;uncut_force;uncut_reaver;uncut_reaver_bolt;qol;PHYSOBS;REAVER;EVENT;FX;MATH3D;MONMSG;STATE;roninbss" RETAIL
        PARTIAL)
    game_regression(force_throw uncut/game/force_throw.c "uncut_glyphs;uncut_force;uncut_reaver;PHYSOBS;REAVER;MONAPI;MONMSG;MONTABLE;MONLIB;MONSTER;PHYSICS;MATH3D;STATE;VM" RETAIL
        HASM PARTIAL WRAP G2EmulationInstancePlayAnimation G2EmulationInstanceSwitchAnimationAlpha G2EmulationInstanceSetAnimSpeed)
    game_regression(turel_evade uncut/game/turel_evade.c
        "uncut_turel;uncut_turel_death;uncut_turel_shot;uncut_turel_throw;uncut_turel_route;MONAPI;MONTABLE;MONLIB;MONSTER;MATH3D;PHYSICS;STATE;ANIMG2;INSTNCG2;POOLMMG2;QUATVM;TIMERG2;VM" RETAIL
        HASM PARTIAL WRAP MON_DefaultInit MON_TestForTerrainImpale MonsterProcess port_psx_rand)
    game_regression(scene_block uncut/game/scene_block.c "uncut_scene_block;uncut_image;LOAD3D;RESOLVE" RETAIL PARTIAL WRAP DrawSync)
    game_regression(turel_route uncut/game/turel_route.c "uncut_turel_route;MATH3D" RETAIL)
    game_regression(spirit_glyph uncut/game/spirit_glyph.c
        "uncut_spirit;uncut_priestess;uncut_glyphs;uncut_imbue;uncut_reaver;uncut_force;GLYPH;FX;COLLIDE;MONLIB;MONSTER;HUMAN;SOUL;ANIMG2;ANMG2ILF;MATH3D;STATE;POOLMMG2;aluka"
        WRAP _FX_BuildSplinters MON_MonsterGlow FX_DoInstanceTwoSegmentGlow)
    game_regression(boss_glyphs uncut/game/boss_glyphs.c
        "uncut_spirit;uncut_glyphs;uncut_reaver;uncut_priestess;uncut_turel;uncut_turel_death;uncut_turel_shot;uncut_turel_throw;GLYPH;MONAPI;MONLIB;MONMSG;MONTABLE;MATH3D;STATE;kain;roninbss;alukabss;walboss;walbosb;skinbos" RETAIL
        PARTIAL WRAP MON_SwitchStateDoEntry)
    game_regression(ramp uncut/game/ramp.c "uncut_ramp;PHYSOBS;PHYSICS;COLLIDE;MATH3D;STATE" RETAIL HASM PARTIAL
        WRAP G2EmulationInstancePlayAnimation PHYSICS_CheckLineInWorldMask)
    game_regression(crate_menu uncut/game/crate_menu.c "uncut_crate_menu;INSTANCE;PHYSOBS;STATE" RETAIL HASM PARTIAL      # includes RAZIEL.c
        WRAP G2EmulationInstanceInitSection G2EmulationQueryAnimation G2EmulationQueryFrame StateSwitchStateCharacterData)
    game_regression(glyphs_release uncut/game/glyphs_release.c "uncut_glyphs" RETAIL)
    game_regression(spirit_pickup uncut/game/spirit_pickup.c "uncut_spirit;uncut_priestess;uncut_glyphs;RAZIEL;STATE" RETAIL HASM PARTIAL)
    game_regression(forge_voices uncut/game/forge_voices.c "uncut_content" RETAIL PARTIAL)
    game_regression(priestess uncut/game/priestess.c "uncut_glyphs;uncut_priestess;uncut_priestess_voice;uncut_force;HUMAN;MATH3D;MONAPI;MONLIB;MONMSG;MONSTER;MONTABLE;STATE;VM" RETAIL HASM PARTIAL
        WRAP G2EmulationInstanceSwitchAnimationAlpha G2EmulationInstanceSetAnimSpeed G2EmulationInstancePlayAnimation
            G2EmulationInstanceQueryPassedFrame)
    game_regression(possession uncut/game/possession.c "uncut_possession;uncut_possession_bolt;event_variable;hints;uncut_content;uncut_sacrifice;uncut_force;uncut_ramp;EVENT;MATH3D;PHYSOBS;VM" RETAIL HASM PARTIAL)
    game_regression(possession_hit uncut/game/possession_hit.c "uncut_possession;MATH3D;MONAPI;MONLIB;MONMSG;MONSENSE;MONSTER;MONTABLE;PHYSICS;SLUAGH;STATE" RETAIL HASM PARTIAL
        WRAP G2EmulationInstancePlayAnimation G2EmulationInstanceQueryPassedFrame G2EmulationInstanceSwitchAnimationAlpha MON_ChooseCombatMove)
    game_regression(possession_health uncut/game/possession_health.c "uncut_lair_lava;uncut_possession_bolt" RETAIL PARTIAL)
    game_regression(ending_play uncut/game/ending_play.c "uncut_ending_play;uncut_view_room;LIST;LOAD3D;MATH3D" RETAIL PARTIAL)
    game_regression(last_rush uncut/game/last_rush.c "event_variable;uncut_last_rush;uncut_citadel_night;GAMELOOP;INSTANCE;MATH3D;MONAPI;MONSENSE;SAVEINFO;STREAM;warpgate_hooks" RETAIL PARTIAL WRAP INSTANCE_IntroduceInstance)
    game_regression(pipe_sound uncut/game/pipe_sound.c "uncut_pipe_sound;EVENT;SOUND" RETAIL PARTIAL)
    game_regression(pipe_blast uncut/game/pipe_blast.c "uncut_pipe_blast;event_variable;CAMERA;INSTANCE;MATH3D" RETAIL HASM PARTIAL)
    game_regression(citadel_night uncut/game/citadel_night.c "uncut_citadel_night;GAMELOOP;INSTANCE;SAVEINFO;STREAM;warpgate_hooks" RETAIL HASM PARTIAL)
    game_regression(reaver_element uncut/game/reaver_element.c "uncut_content;uncut_glyphs;uncut_imbue;uncut_reaver;uncut_spirit;STATE;MATH3D" RETAIL PARTIAL      # includes RAZIEL.c
        WRAP StateSwitchStateData)
    game_regression(reaver_blast uncut/game/reaver_blast.c "uncut_glyphs;uncut_reaver;uncut_reaver_blast;uncut_spirit;INSTANCE;MATH3D;MONAPI;MONLIB;MONMSG;MONSENSE;MONSTER;MONTABLE;PHYSICS;STATE" RETAIL HASM PARTIAL
        WRAP MON_PlayAnim MON_AnimPlaying MON_SetUpKnockBack)
    game_regression(reaver_bolt uncut/game/reaver_bolt.c "uncut_reaver;uncut_reaver_bolt;qol;FX;MATH3D" RETAIL HASM PARTIAL WRAP FX_Die)
    game_regression(kain3_rules uncut/game/kain3_rules.c "uncut_kain3_rules;kain" RETAIL PARTIAL)
    game_regression(kain3_lights uncut/game/kain3_lights.c "uncut_kain3_lights;CAMERA;FX;MATH3D;SPLINE" RETAIL HASM PARTIAL)
    game_regression(imbue_ray uncut/game/imbue_ray.c "uncut_imbue" RETAIL)
endif()
