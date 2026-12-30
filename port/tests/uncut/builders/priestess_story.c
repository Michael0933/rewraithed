/* uncut_priestess_story.c: the talk with the Priestess, her end at each gallery, and the
 * reward. The test makes a small undrct17 with the objects that the scenes name, and a
 * small nighta4 (common/dumah_scene.h). The built room goes through the game's
 * loader, and its scenes run in EVENT.c. The stubs write what they do into a trace. */
#include "uncut_priestess.h"
#include "uncut_routes.h"
#include "../common/dumah_scene.h"

enum { ROOM_INDEX, UNIT_COUNT, DUMAH_INDEX = UNIT_COUNT, IMAGE_COUNT };
enum { RAZIEL_ID = 50 };

static Image images[IMAGE_COUNT];
static SoundFile dumah_sounds[2];           /* the .snf and the .smf */
static int added;

/* the room's new intros: those of all, then those of each gallery (the enums of the builder) */
enum { HOST_ID = PRIESTESS_GUARD + 2, BLAST_ID, SOUND_ID, HER_SPOT_ID, HER_HEAD_ID, TALK_ID, SIDE_ID = TALK_ID + 16, SIDE_INTROS = 27 };
enum { HER_PLACE, RAZIEL_PLACE, BLOW_PLACE, EDGE, SOUL, FLASH, END_CAMERA, ORBIT_CAMERA = END_CAMERA + 16, DASH_CAMERA, PAN_CAMERA, FRONT_CAMERA };
enum { SOUTH, NORTH, SIDES };

static void make_images(void)
{
    static const short nothing[] = { DO, DONE };
    Image *im = &images[ROOM_INDEX];

    level(im, "undrct17", 1);
    intro(im, "priests", 1, PRIESTESS_ID, -4400, 3300, 3100);
    intro(im, "marker", 1, RAZIEL_ID, 400, 3300, 10);
    intro(im, "wrshp", 5, PRIESTESS_GUARD, 3350, 650, 3200);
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

    ok = ok && priestess_story(&d[ROOM_INDEX], &d[DUMAH_INDEX], &built_bank, &dumah_bank);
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
/* the guard comes here, so its stub is not that of all scenes */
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
        { ROOM_INDEX, SIDE_ID + SOUL }, { ROOM_INDEX, SIDE_ID + FLASH }, { ROOM_INDEX, SIDE_ID + SIDE_INTROS + SOUL }, { ROOM_INDEX, SIDE_ID + SIDE_INTROS + FLASH }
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

static void check_talk(void)
{
    static const short zero[3] = { 0, 0, 0 };

    build_and_start("the talk");
    play(PRIESTESS_TALK_EVENT, 700);
    CHECK(find_event(ROOM_INDEX, PRIESTESS_FIGHT_EVENT)->eventVariables[0] == 0);
    run(200);
    CHECK(find_event(ROOM_INDEX, PRIESTESS_FIGHT_EVENT)->eventVariables[0] == PRIESTESS_CALLED);
    expect("post raziel 4000e 1\n"
           "post raziel 40014 0\n"
           "wait 1\n"
           "position raziel 400 3300 10\n"
           "rotation raziel 0 0 0\n"
           "post priests#1 4000e 1\n"
           "position priests#1 -2917 3396 3200\n"
           "rotation priests#1 0 0 1024\n"
           "post raziel 4000f\n"
           "camera campath#25 campath#33\n"
           "wait 20\n"
           "voice 314\n"
           "wait 46\n"
           "camera campath#26 campath#34\n"
           "animation priests#1 6 frames 0 mode 1\n"
           "wait 64\n"
           "camera campath#27 campath#35\n"
           "animation priests#1 2 frames 0 mode 1\n"
           "wait 26\n"
           "animation priests#1 3 frames 0 mode 1\n"
           "wait 80\n"
           "camera campath#28 campath#36\n"
           "animation priests#1 0 frames 0 mode 2\n"
           "wait 8\n"
           "voice 227\n"
           "wait 119\n"
           "camera campath#29 campath#37\n"
           "wait 6\n"
           "voice 297\n"
           "wait 37\n"
           "animation priests#1 6 frames 0 mode 1\n"
           "wait 56\n"
           "camera campath#30 campath#38\n"
           "wait 100\n"
           "camera campath#31 campath#39\n"
           "wait 6\n"
           "voice 259\n"
           "wait 151\n"
           "camera campath#32 campath#40\n"
           "post priests#1 4000e 0\n"
           "post priests#1 1000017 1\n"      /* she signals */
           "wait 38\n"
           "post raziel 40010 0\n");         /* the next scene gives him back */
    check_point(find_intro(ROOM_INDEX, TALK_ID), 0, zero, 1000, 3640, 120);             /* the first camera, and the last target */
    check_point(find_intro(ROOM_INDEX, TALK_ID + 15), 1, zero, -2917, 3396, 3650);
}

/* where the scene is at each door, and the numbers of its cameras */
static const struct
{
    const char *name;
    int event;
    short her[3], raziel[3], blow[3], edge[3];
    int doorRotation, hallRotation;
    int soul;                   /* the number of its intro. The others follow. */
} end[SIDES] =
{
    { "her end in the south", PRIESTESS_SOUTH_EVENT, { 1600, -940, 3200 }, { 890, -940, 3200 }, { 1030, -940, 3200 }, { 850, 60, 3200 }, 1024, 2048, 45 },
    { "her end in the north", PRIESTESS_NORTH_EVENT, { 4850, 2330, 3200 }, { 4850, 3040, 3200 }, { 4850, 2900, 3200 }, { 850, 6740, 3200 }, 0, 0, 72 }
};

static char expected[4096];

static void line(const char *format, ...)
{
    size_t used = strlen(expected);
    va_list args;

    va_start(args, format);
    used += (size_t)vsnprintf(expected + used, sizeof(expected) - used, format, args);
    va_end(args);
    CHECK(used < sizeof(expected));
}

static void put_line(const char *who, const short at[3], int rotation)
{
    line("position %s %d %d %d\nrotation %s 0 0 %d\n", who, at[0], at[1], at[2], who, rotation);
}

static void check_ends(void)
{
    int k;

    for (k = 0; k < SIDES; k++)
    {
        const int soul = end[k].soul, flash = soul + 1, camera = soul + 2, target = camera + 8, reward = target + 8;

        build_and_start(end[k].name);
        play(end[k].event, 700);
        CHECK(find_event(ROOM_INDEX, PRIESTESS_FIGHT_EVENT)->eventVariables[0] == 0);
        run(1300);
        CHECK(find_event(ROOM_INDEX, PRIESTESS_FIGHT_EVENT)->eventVariables[0] == PRIESTESS_DEFEATED);
        CHECK(find_event(ROOM_INDEX, 1)->eventVariables[0] == 1);           /* the switches work */
        CHECK(find_event(ROOM_INDEX, 1)->eventVariables[PRIESTESS_DOOR_EXISTS] == 1);       /* a save without it is from before undrct25's door */
        CHECK((props[3 + 2 * k].flags & 0x800) && (gameTrackerX.wipeTime == 15));

        expected[0] = 0;
        line("post raziel 4000e 1\npost raziel 40014 0\nwait 1\n");
        put_line("raziel", end[k].raziel, end[k].doorRotation);
        line("post priests#1 4000e 1\n");
        put_line("priests#1", end[k].her, end[k].doorRotation);
        line("animation priests#1 11 frames 0 mode 2\ncamera campath#%d campath#%d\nwait 15\nvoice 331\nwait 67\n", camera, target);
        line("camera campath#%d campath#%d\nanimation priests#1 12 frames 0 mode 1\nwait 96\n", camera + 1, target + 1);
        line("camera campath#%d campath#%d\nanimation priests#1 13 frames 0 mode 2\nwait 82\n", camera + 2, target + 2);
        line("camera campath#%d campath#%d\nwait 8\nvoice 335\nwait 101\n", camera + 3, target + 3);
        line("camera campath#%d campath#%d\nwait 68\n", camera + 2, target + 2);
        line("camera campath#%d campath#%d\nanimation priests#1 14 frames 0 mode 1\nwait 86\n", camera + 3, target + 3);
        line("camera campath#%d campath#%d\nanimation priests#1 13 frames 0 mode 2\nwait 4\nvoice 176\nwait 85\n", camera + 4, target + 4);
        line("camera campath#%d campath#%d\n", camera + 5, target + 5);
        put_line("raziel", end[k].blow, end[k].doorRotation);
        /* the death from a hit, with the blow */
        line("animation raziel 90 frames 0 mode 1\nwait 1\npost priests#1 40017 6\nwait 24\nanimation raziel 0 frames 10 mode 2\nwait 3\n");
        line("camera campath#%d campath#%d\nwait 50\ncamera campath#%d campath#%d\n", camera + 6, target + 6, camera + 7, target + 7);
        line("shock 1 8192 3 16384\neffect comblst#21 5 shown\nwait 1\neffect walsoul#%d 6 shown\nspline walsoul#%d frame 0\n", soul, soul);
        line("sound %d 2 start\nsound %d 3 start\nplay walsoul#%d to 204\nwait 60\n", SOUND_ID, SOUND_ID, soul);
        put_line("raziel", end[k].edge, end[k].hallRotation);
        line("focus walsoul#%d\ncamera campath#%d -\nwait 2\nsound %d 1 pitch 6 7\nwait 104\n", soul, reward, SOUND_ID);
        line("effect comblst#21 7 shown\nwait 4\neffect comblst#21 8 shown\nhost animation raziel boshost#20 7 frame 0 mode 1\nplay walsoul#%d to 254\n", soul);
        line("wait 3\nfocus raziel\ncamera campath#%d campath#%d\nwait 16\neffect comblst#%d 2 shown\nwait 29\n", reward + 1, reward + 4, flash);
        line("voice 434\nwait 101\ncamera campath#%d campath#%d\nwait 199\ncamera campath#%d campath#%d\n", reward + 2, reward + 4, reward + 3, reward + 4);
        line("wait 8\nanimation raziel 8 frames 0 mode 2\nwait 110\npost raziel 40015 128\ncomes %d\ncamera restore\npost raziel 4000e 0\n", PRIESTESS_GUARD);
        expect(expected);
    }

    scenario = "both ends have the same statements";
    CHECK(find_event(ROOM_INDEX, end[SOUTH].event)->actionList[0]->sizeOfPcodeStream == find_event(ROOM_INDEX, end[NORTH].event)->actionList[0]->sizeOfPcodeStream);
    CHECK(memcmp(find_event(ROOM_INDEX, end[SOUTH].event)->actionList[0]->data, find_event(ROOM_INDEX, end[NORTH].event)->actionList[0]->data,
                 (size_t)find_event(ROOM_INDEX, end[NORTH].event)->actionList[0]->sizeOfPcodeStream * 2) == 0);
}

/* The places at the two doors. South: the wide cameras are on her other side. */
static void check_places(void)
{
    static const short zero[3] = { 0, 0, 0 };
    static const struct { int side, intro, frame; short at[3]; } point[] =
    {
        { SOUTH, END_CAMERA, 0, { 230, -1353, 3650 } }, { NORTH, END_CAMERA, 0, { 4437, 3700, 3650 } },
        { SOUTH, END_CAMERA + 5, 0, { 1230, -2027, 3720 } }, { NORTH, END_CAMERA + 5, 0, { 5937, 2700, 3720 } },
        { SOUTH, END_CAMERA + 8 + 5, 0, { 1250, -937, 3480 } }, { NORTH, END_CAMERA + 8 + 5, 0, { 4847, 2680, 3480 } },
        { SOUTH, ORBIT_CAMERA, 0, { -322, 5996, 3700 } }, { NORTH, ORBIT_CAMERA, 0, { 1286, 796, 3700 } },
        { SOUTH, DASH_CAMERA, 150, { 1000, 1260, 3560 } }, { NORTH, DASH_CAMERA, 150, { 700, 5540, 3560 } },
        { SOUTH, PAN_CAMERA, 200, { 850, 1360, 3560 } }, { NORTH, FRONT_CAMERA, 0, { 1010, 5540, 3750 } },
        /* out of her body, round the hall from her side of it, and to Raziel's chest */
        { SOUTH, SOUL, 0, { 1600, -940, 3350 } }, { SOUTH, SOUL, 50, { 482, 1996, 4100 } }, { SOUTH, SOUL, 254, { 850, 60, 3539 } },
        { NORTH, SOUL, 0, { 4850, 2330, 3350 } }, { NORTH, SOUL, 50, { 1882, 3396, 4100 } }, { NORTH, SOUL, 254, { 850, 6740, 3539 } }
    };
    int i;

    build_and_start("the places at the two doors");
    CHECK(levels[ROOM_INDEX]->numIntros == images[ROOM_INDEX].introCount + SIDE_ID + SIDES * SIDE_INTROS - HOST_ID - 1 + 2 * PRIESTESS_SHOTS);      /* the sound marker is not an intro */

    for (i = 0; i < COUNT(point); i++)
    {
        check_point(find_intro(ROOM_INDEX, SIDE_ID + point[i].side * SIDE_INTROS + point[i].intro), point[i].frame, zero, point[i].at[0], point[i].at[1], point[i].at[2]);
    }

    /* The cameras of the fight. Each looks at one of the six cells, from in front, or at her. */
    for (i = 0; i < PRIESTESS_SHOTS; i++)
    {
        static const short seen[PRIESTESS_SHOTS][2] = { { 500, -100 }, { 3000, 900 }, { 3000, 5900 }, { 500, 6900 }, { -2000, 5900 }, { -2000, 900 }, { -2917, 3396 }, { 850, 0 }, { 850, 6800 }, { -2917, 3396 }, { -2917, 3396 }, { -2000, 900 }, { -2000, 900 } };
        SVector from, to;
        SplineDef def = { 0 };
        int x, y;

        CHECK(SplineGetData(find_intro(ROOM_INDEX, PRIESTESS_CAMERAS + i)->multiSpline->positional, &def, &from) != 0);
        def = (SplineDef){ 0 };
        CHECK(SplineGetData(find_intro(ROOM_INDEX, PRIESTESS_CAMERAS + PRIESTESS_SHOTS + i)->multiSpline->positional, &def, &to) != 0);
        x = seen[i][0] - from.x;
        y = seen[i][1] - from.y;
        CHECK((abs(to.x - seen[i][0]) < 600) && (abs(to.y - seen[i][1]) < 600) && (x * x + y * y < 4600 * 4600));
        CHECK(((i < 6) || (i >= PRIESTESS_SPELL_STRIKES)) == (from.z < 2000));
        /* the hall's middle is behind it, or near */
        CHECK((x * (seen[i][0] - 500) + y * (seen[i][1] - 3400)) > 0);
    }

    for (i = 0; i < levels[ROOM_INDEX]->numIntros; i++)
    {
        Intro *in = &levels[ROOM_INDEX]->introList[i];

        /* INSTANCE_IntroduceInstance hides an object with 0x80 */
        CHECK((strcmp(in->name, "campath") != 0) || (in->flags & 0x10000));
        CHECK((strcmp(in->name, "walsoul") != 0) || (in->flags & 0x80));
    }

    CHECK((levels[ROOM_INDEX]->NumberOfSFXMarkers == 1) && (levels[ROOM_INDEX]->SFXMarkerList[0].uniqueID == SOUND_ID));
    CHECK(bank_has(&built_bank, DUMAH_SFX) && bank_has(&built_bank, SHARED_SFX));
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
