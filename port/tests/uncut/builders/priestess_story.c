/* uncut_priestess_story.c: the talk with the Priestess, her end at each gallery, the reward, and the
 * cameras of the fight. The test makes a small undrct17 with the objects that the scenes name, and a
 * small nighta4 (common/dumah_scene.h). The built room goes through the game's
 * loader, and its scenes run in EVENT.c. The stubs write what they do into a trace. */
#include "uncut_priestess_rooms.h"
#define TRACE_SIZE 16384
#include "../common/dumah_scene.h"

enum { ROOM_INDEX, UNIT_COUNT, DUMAH_INDEX = UNIT_COUNT, IMAGE_COUNT };
enum { RAZIEL_ID = 50 };

static Image images[IMAGE_COUNT];
static SoundFile dumah_sounds[2];           /* the .snf and the .smf */
static int added;

enum { SOUTH, NORTH, SIDES };

static void make_images(void)
{
    static const short nothing[] = { DO, DONE };
    Image *im = &images[ROOM_INDEX];

    level(im, "undrct17", 1);
    intro(im, "priests", 1, PRIESTESS_ID, -4400, 3300, 3100);
    intro(im, "marker", 1, RAZIEL_ID, 400, 3300, 10);
    intro(im, "wrshp", 5, WORSHIPPER_1, 3350, 650, 3200);
    intro(im, "wrshp", 6, WORSHIPPER_2, 3300, 1150, 3200);
    scene(im, 1, NULL, 0, nothing, COUNT(nothing));
    scene(im, PRIESTESS_FIGHT_EVENT, NULL, 0, nothing, COUNT(nothing));
    finish(im);
    make_dumah(&images[DUMAH_INDEX], 0xBE, 0);
    memset(dumah_sounds, 0, sizeof(dumah_sounds));
    snf(&dumah_sounds[0], 900, DUMAH_SFX, SHARED_SFX);
    smf(&dumah_sounds[1], 900, 8, 0x33);
    smf(&dumah_sounds[1], DUMAH_SFX, 12, 0x44);
    smf(&dumah_sounds[1], SHARED_SFX, 4, 0x55);
}

static unsigned char *built;
static long built_size;
static Bank built_bank;
static PriestessShots shots;

static int build(char *report, size_t size)
{
    const Bank dumah_bank = { dumah_sounds[0].data, dumah_sounds[1].data, dumah_sounds[0].size, dumah_sounds[1].size };
    Drm d[IMAGE_COUNT] = { { 0 } };
    int ok, i;

    free(built);
    free(built_bank.snf);
    free(built_bank.smf);
    built = NULL;
    ok = bank_seed(&built_bank, &dumah_bank);

    for (i = 0; i < IMAGE_COUNT; i++)
    {
        long length;
        unsigned char *file = file_of(&images[i], &length);

        ok = level_load(&d[i], file, length) && ok;
        free(file);
    }

    if (ok)
    {
        Stage s;

        stage_open(&s, &d[ROOM_INDEX], STORY_OBJECTS, CAMERA_ID, FIRST_NUMBER);
        ok = priestess_story(&s, &shots, &d[DUMAH_INDEX], &built_bank, &dumah_bank) && stage_close(&s);
    }

    built = ok ? drm_save(&d[ROOM_INDEX], &built_size) : NULL;
    added = (built != NULL);

    for (i = 0; i < IMAGE_COUNT; i++)
    {
        drm_free(&d[i]);
    }

    snprintf(report, size, "%s", "");

    return added;
}

/* --- the game around the event code --- */

enum { INSTANCES = 7 };

/* the builder's header has these names too, for files */
#define find_intro  find_game_intro
#define find_event  find_game_event
/* a worshipper comes here, so its stub is not that of all scenes */
#define INSTANCE_IntroduceInstance  no_intro
#include "../common/event_game.h"
#undef INSTANCE_IntroduceInstance

static int voice_length(int number)
{
    return (number == 434) ? 300 : 60;
}

Instance *INSTANCE_IntroduceInstance(Intro *in, short streamUnitID)
{
    static Instance made;

    CHECK(streamUnitID == levels[ROOM_INDEX]->streamUnitID);
    note("comes %ld", in->UniqueID);
    return &made;
}

static void build_and_start(const char *name)
{
    static const Prop prop[INSTANCES] =
    {
        { ROOM_INDEX, PRIESTESS_ID }, { ROOM_INDEX, HOST_ID }, { ROOM_INDEX, BLAST_ID },
        { ROOM_INDEX, GALLERY_ID + SOUL }, { ROOM_INDEX, GALLERY_ID + FLASH }, { ROOM_INDEX, GALLERY_ID + GALLERY_OBJECTS + SOUL }, { ROOM_INDEX, GALLERY_ID + GALLERY_OBJECTS + FLASH }
    };
    char report[8];

    scenario = name;
    make_images();
    CHECK(build(report, sizeof(report)));
    load_unit(ROOM_INDEX, built, built_size);
    start_units(prop);
}

static void play(int event, int frames)
{
    find_event(ROOM_INDEX, event)->processingPuppetShow = 1;        /* as a CALL */
    run(frames);
}

/* --- the scenarios --- */

static int step(void)
{
    return find_event(ROOM_INDEX, PRIESTESS_FIGHT_EVENT)->eventVariables[0];
}

/* a camera path, by its number */
static Intro *path(int number)
{
    int i;

    for (i = 0; i < levels[ROOM_INDEX]->numIntros; i++)
    {
        Intro *in = &levels[ROOM_INDEX]->introList[i];

        if ((strcmp(in->name, "campath") == 0) && (in->intronum == number))
        {
            return in;
        }
    }

    CHECK(!"no such path");
    return NULL;
}

static void check_talk(void)
{
    static const short zero[3] = { 0, 0, 0 };

    build_and_start("the talk");
    levels[ROOM_INDEX]->fogFar = 0;
    play(PRIESTESS_TALK_EVENT, 520);
    CHECK((step() == 0) && (levels[ROOM_INDEX]->fogFar == 12200));      /* only in the shot of the hall */
    run(100);
    CHECK(levels[ROOM_INDEX]->fogFar == levels[ROOM_INDEX]->holdFogFar);
    run(280);
    CHECK(step() == PRIESTESS_CALLED);
    expect("post raziel 4000e 1\n"
           "post raziel 40014 0\n"
           "wait 1\n"
           "position raziel 400 3300 10\n"
           "rotation raziel 0 0 0\n"
           "post priests#1 4000e 1\n"
           "position priests#1 -2917 3396 3200\n"
           "rotation priests#1 0 0 1024\n"
           "animation priests#1 0 frames 0 mode 2\n"
           "post raziel 4000f\n"
           "camera campath#44 campath#45\n"
           "wait 20\n"
           "voice 314\n"
           "wait 49\n"
           "animation priests#1 6 frames 0 mode 1\n"
           "camera campath#46 campath#47\n"
           "wait 66\n"
           "animation priests#1 2 frames 0 mode 1\n"
           "camera campath#48 campath#49\n"
           "wait 26\n"
           "animation priests#1 3 frames 0 mode 1\n"
           "wait 80\n"
           "animation priests#1 0 frames 0 mode 2\n"
           "camera campath#50 campath#51\n"
           "wait 8\n"
           "voice 227\n"
           "wait 121\n"
           "camera campath#52 campath#53\n"
           "wait 8\n"
           "voice 297\n"
           "wait 35\n"
           "animation priests#1 6 frames 0 mode 1\n"
           "wait 71\n"
           "camera campath#54 campath#55\n"
           "wait 70\n"
           "animation priests#1 0 frames 0 mode 2\n"
           "wait 30\n"
           "camera campath#56 campath#57\n"
           "wait 6\n"
           "voice 259\n"
           "wait 153\n"
           "post priests#1 4000e 0\n"
           "post priests#1 1000017 1\n"      /* she signals */
           "camera campath#58 campath#59\n"
           "wait 50\n"
           "post raziel 40010 0\n");         /* the next scene gives him back */
    check_point(path(44), 0, zero, 1450, 3100, 120);        /* the first camera, and the last target */
    check_point(path(44), 68, zero, 1300, 3130, 135);
    check_point(path(59), 50, zero, -2960, 3370, 3580);
}

/* where the scene is at each door, and the first numbers of its objects */
static const struct
{
    const char *name;
    int event;
    short her[3], far[3], feet[3], close[3], blow[3], edge[3];
    int doorRotation, hallRotation;
    int camera, soul;
} end[SIDES] =
{
    { "her end in the south", PRIESTESS_SOUTH_EVENT, { 1600, -940, 3200 }, { -940, -940, 3200 }, { 100, -940, 3200 }, { 1040, -940, 3200 },
      { 1200, -940, 3200 }, { 850, 60, 3200 }, 1024, 2048, 60, 20 },
    { "her end in the north", PRIESTESS_NORTH_EVENT, { 4850, 2330, 3200 }, { 4850, 4870, 3200 }, { 4850, 3830, 3200 }, { 4850, 2890, 3200 },
      { 4850, 2730, 3200 }, { 850, 6740, 3200 }, 0, 0, 87, 21 }
};

static char expected[4096];
static int camera;              /* the next one of the gallery */

static void line(const char *format, ...)
{
    size_t used = strlen(expected);
    va_list args;

    va_start(args, format);
    used += (size_t)vsnprintf(expected + used, sizeof(expected) - used, format, args);
    va_end(args);
    CHECK(used < sizeof(expected));
}

static void stands(const char *who, const short at[3], int rotation)
{
    line("position %s %d %d %d\nrotation %s 0 0 %d\n", who, at[0], at[1], at[2], who, rotation);
}

static void walks(const short to[3])
{
    line("walk raziel %d %d %d\n", to[0], to[1], to[2]);
}

/* a cut to the next set-up, and the ticks after it */
static void cut(int ticks)
{
    line("camera campath#%d campath#%d\nwait %d\n", camera, camera + 1, ticks);
    camera += 2;
}

static void check_ends(void)
{
    int k;

    for (k = 0; k < SIDES; k++)
    {
        const int soul = end[k].soul;

        build_and_start(end[k].name);
        play(end[k].event, 930);
        CHECK(step() == 0);
        run(20);
        CHECK(step() == PRIESTESS_DIES);                    /* the battle music ends with the blow (music_change.c) */
        run(850);
        CHECK(step() == PRIESTESS_DEFEATED);
        CHECK(find_event(ROOM_INDEX, 1)->eventVariables[0] == 1);           /* the switches work */
        CHECK(find_event(ROOM_INDEX, 1)->eventVariables[PRIESTESS_DOOR_EXISTS] == 1);       /* a save without it is from before undrct25's door */
        CHECK((props[3 + 2 * k].flags & 0x800) && (gameTrackerX.wipeTime == 15));

        camera = end[k].camera;
        expected[0] = 0;
        line("post raziel 4000e 1\npost raziel 40014 0\nwait 1\n");
        stands("raziel", end[k].far, end[k].doorRotation);
        line("post priests#1 4000e 1\n");
        stands("priests#1", end[k].her, end[k].doorRotation);
        cut(94);                                            /* she knocks */
        walks(end[k].feet);
        line("wait 6\n");
        cut(60);
        line("post priests#1 1000017 7\n");                 /* she pleads */
        cut(85);
        line("animation priests#1 11 frames 0 mode 2\n");
        cut(8);
        walks(end[k].close);                                /* in one walk */
        line("wait 77\n");
        cut(8);
        line("voice 331\nwait 55\nanimation priests#1 12 frames 0 mode 1\nwait 50\nanimation priests#1 13 frames 0 mode 2\nwait 53\n");
        cut(86);                                            /* she stays in the pose in which she faces him */
        cut(8);
        line("voice 335\nwait 101\n");
        cut(64);
        line("animation priests#1 14 frames 0 mode 2\n");
        cut(82);
        cut(4);
        line("voice 176\nwait 89\n");
        stands("raziel", end[k].blow, end[k].doorRotation);
        line("animation raziel 90 frames 0 mode 1\n");
        cut(6);
        line("post priests#1 40017 6\nwait 19\nanimation raziel 0 frames 10 mode 2\nwait 52\n");      /* the death from a hit */
        line("shock 1 8192 3 16384\neffect comblst#20 5 shown\nwait 1\neffect walsoul#%d 6 shown\nspline walsoul#%d frame 0\n", soul, soul);
        line("sound %d 2 start\nsound %d 3 start\nplay walsoul#%d to 204\nwait 20\n", REWARD_SOUND_ID, REWARD_SOUND_ID, soul);
        walks(end[k].edge);
        line("wait 66\npost raziel 4000e 1\nwait 1\npost raziel 40014 0\nwait 1\n");       /* or the walk turns him again */
        stands("raziel", end[k].edge, end[k].hallRotation);
        line("focus walsoul#%d\ncamera campath#%d -\nwait 2\nsound %d 1 pitch 6 7\nwait 76\n", soul, camera, REWARD_SOUND_ID);
        line("effect comblst#20 7 shown\nwait 4\neffect comblst#20 8 shown\nhost animation raziel boshost#20 7 frame 0 mode 1\nplay walsoul#%d to 254\n", soul);
        line("wait 3\nfocus raziel\ncamera campath#%d campath#%d\nwait 16\neffect comblst#%d 2 shown\nwait 29\n", camera + 1, camera + 4, soul + 1);
        line("voice 434\nwait 101\ncamera campath#%d campath#%d\nwait 199\ncamera campath#%d campath#%d\n", camera + 2, camera + 4, camera + 3, camera + 4);
        line("wait 8\nanimation raziel 8 frames 0 mode 2\nwait 110\npost raziel 40015 128\n");
        /* a save has them as gone, since the entrance */
        line("dead %d 0\ndead %d 0\ncomes %d\ncomes %d\ncamera restore\npost raziel 4000e 0\n", WORSHIPPER_1, WORSHIPPER_2, WORSHIPPER_1, WORSHIPPER_2);
        expect(expected);
    }
}

/* The places at the two doors. One gallery is the mirror of the other: the camera is on the outer side in both. Only the
 * second camera is always on his left. */
static void check_places(void)
{
    static const short zero[3] = { 0, 0, 0 };
    static const struct { int side, camera, frame; short at[3]; } point[] =
    {
        { SOUTH, 0, 0, { 840, -2090, 3680 } }, { NORTH, 0, 0, { 6000, 3090, 3680 } },
        { SOUTH, 2, 0, { -1130, -610, 3285 } }, { NORTH, 2, 0, { 5180, 5060, 3285 } },
        { SOUTH, 2, 60, { -360, -610, 3285 } }, { NORTH, 2, 60, { 5180, 4290, 3285 } },
        { SOUTH, 20, 0, { 750, -2140, 3840 } }, { NORTH, 20, 0, { 6050, 3180, 3840 } },
        /* they look at his head where he stops */
        { SOUTH, 15, 0, { 1010, -940, 3590 } }, { NORTH, 19, 0, { 4850, 2920, 3590 } },
        /* the blow's camera looks after her soul: to a place of each gallery */
        { SOUTH, 21, 165, { 900, -40, 4180 } }, { NORTH, 21, 165, { 3950, 2760, 4180 } },
        /* the reward's */
        { SOUTH, 22, 0, { -322, 5996, 3700 } }, { NORTH, 22, 0, { 1286, 796, 3700 } },
        { SOUTH, 23, 150, { 1000, 1260, 3560 } }, { NORTH, 23, 150, { 700, 5540, 3560 } },
        { SOUTH, 24, 200, { 850, 1360, 3560 } }, { NORTH, 25, 0, { 1010, 5540, 3750 } }
    };
    static const struct { int side, frame; short at[3]; } soul[] =
    {
        /* out of her body, round the hall from her side of it, and to Raziel's chest */
        { SOUTH, 0, { 1600, -940, 3350 } }, { SOUTH, 50, { 482, 1996, 4100 } }, { SOUTH, 254, { 850, 60, 3539 } },
        { NORTH, 0, { 4850, 2330, 3350 } }, { NORTH, 50, { 1882, 3396, 4100 } }, { NORTH, 254, { 850, 6740, 3539 } }
    };
    int i;

    build_and_start("the places at the two doors");

    for (i = 0; i < COUNT(point); i++)
    {
        check_point(path(end[point[i].side].camera + point[i].camera), point[i].frame, zero, point[i].at[0], point[i].at[1], point[i].at[2]);
    }

    for (i = 0; i < COUNT(soul); i++)
    {
        check_point(find_intro(ROOM_INDEX, GALLERY_ID + soul[i].side * GALLERY_OBJECTS + SOUL), soul[i].frame, zero, soul[i].at[0], soul[i].at[1], soul[i].at[2]);
    }

    for (i = 0; i < levels[ROOM_INDEX]->numIntros; i++)
    {
        Intro *in = &levels[ROOM_INDEX]->introList[i];

        /* INSTANCE_IntroduceInstance hides an object with 0x80 */
        CHECK((strcmp(in->name, "campath") != 0) || (in->flags & 0x10000));
        CHECK((strcmp(in->name, "walsoul") != 0) || (in->flags & 0x80));
    }

    CHECK((levels[ROOM_INDEX]->NumberOfSFXMarkers == 1) && (levels[ROOM_INDEX]->SFXMarkerList[0].uniqueID == REWARD_SOUND_ID));
    CHECK(bank_has(&built_bank, DUMAH_SFX) && bank_has(&built_bank, SHARED_SFX));
}

/* The cameras of the fight, as the scenes of the waves cut to them: the gates and her stun, south and north */
static void check_fight_shots(void)
{
    static const short zero[3] = { 0, 0, 0 };
    int side;

    build_and_start("the cameras of the fight");
    check_point(find_intro(ROOM_INDEX, shots.gate.target), 0, zero, -2002, 924, 420);
    check_point(find_intro(ROOM_INDEX, shots.gathers.target), 52, zero, -2917, 3396, 3590);
    check_point(find_intro(ROOM_INDEX, shots.casts.target), 53, zero, -1840, 3110, 2060);
    check_point(find_intro(ROOM_INDEX, shots.servant.target), 0, zero, -625, 2306, 400);
    check_point(find_intro(ROOM_INDEX, shots.barrier.target), 0, zero, -2917, 3396, 3470);
    check_point(find_intro(ROOM_INDEX, shots.balconyStun.target), 0, zero, -2917, 3396, 3470);

    for (side = SOUTH; side < SIDES; side++)
    {
        /* the second wave from the hall's middle, the third from its other end */
        check_point(find_intro(ROOM_INDEX, shots.wide[0][side].target), 0, zero, 450, (side == SOUTH) ? 600 : 6127, 350);
        check_point(find_intro(ROOM_INDEX, shots.wide[1][side].eye), 0, zero, 500, (side == SOUTH) ? 6350 : 377, 1000);
        check_point(find_intro(ROOM_INDEX, shots.wide[1][side].target), 0, zero, 498, (side == SOUTH) ? 900 : 5827, 450);
        check_point(find_intro(ROOM_INDEX, shots.stun[side].target), 0, zero, 850, (side == SOUTH) ? 0 : 6800, 3470);
    }
}

/* --- refusals --- */

static void other_marker(int num) { put32(images[ROOM_INDEX].body + (long)get32(images[ROOM_INDEX].body + offsetof(Level, introList)) + INTRO_SIZE + 0x10, (unsigned long)num); }
static void other_magic(int magic) { make_dumah(&images[DUMAH_INDEX], magic, 0); }
static void stranger_in_scene(int stranger) { make_dumah(&images[DUMAH_INDEX], 0xBE, stranger); }
static void lacking_statement(int statement) { spoiled = statement; make_dumah(&images[DUMAH_INDEX], 0xBE, 0); spoiled = 0; }

static const Refusal refusals[] =
{
    { "no marker 1 in the room", other_marker, 2, "" }, { "nighta4's marker has no sound data", other_magic, 0, "" },
    { "nighta4's scene has Dumah in a block", stranger_in_scene, 1, "" }
};

int main(void)
{
    int i;

    check_talk();
    check_ends();
    check_places();
    check_fight_shots();

    for (i = 0; i < COUNT(refusals); i++)
    {
        check_refusal(&refusals[i]);
    }

    for (i = 0; i < 2 * COUNT(dumah_blocks); i++)
    {
        check_refusal(&(Refusal){ "nighta4's scene lacks an end of a block", lacking_statement, dumah_blocks[i / 2][i % 2], "" });
    }

    free_units();
    free(built);
    free(built_bank.snf);
    free(built_bank.smf);
    return 0;
}
