/* uncut_lair_scenes.c: the sounds of the Smokestack's doors, dials and device, and its scenes. The
 * rooms are small ones of the test's own, with scripts in the form of the Lost Levels'. The times that the
 * builder does not look for are the test's own. */
#include "uncut_routes.h"
#include "../../common/check.h"
#include "../common/small_room.h"

#include <stdlib.h>

enum { WORDS = 300 };

static const Piece4 wall = { { { 0, 0, 0 }, { 100, 0, 0 }, { 100, 0, 100 }, { 0, 0, 100 } }, 0, NULL };

#define WIPE(n)         GAME, ATTR(ATTR_SCREENWIPE), 11, (n), END
#define HOLD            PLAYER, ATTR(ATTR_STOPCONTROL), END
#define FREE            PLAYER, ATTR(ATTR_STARTCONTROL), END
#define PLAYTO(o, n)    OBJ(o), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(n), SET
#define FRAME(o, n)     OBJ(o), ATTR(ATTR_SPLINE), ATTR(ATTR_FRAME), NUM(n), SET
#define ONE(o, a)       OBJ(o), ATTR(a), NUM(1), SET
#define STARTS(o, n)    SOUND(o, n, ATTR_START), END

/* a bank with the sfx `id`, then those after it. Each wave has its own length */
static void make_bank(Bank *bank, int id, int sounds)
{
    int i, at = 16;

    bank->snfSize = 0x14 + 2 * sounds + 2;
    bank->smfSize = 16 + sounds * 24 + sounds * (sounds + 1) / 2;
    bank->snf = (unsigned char *)calloc(1, (size_t)bank->snfSize);
    bank->smf = (unsigned char *)calloc(1, (size_t)bank->smfSize);
    bank->snf[0x0A] = bank->smf[8] = (unsigned char)sounds;

    for (i = 0; i < sounds; i++)
    {
        bank->snf[0x14 + i * 2] = bank->smf[at] = (unsigned char)(id + i);
        bank->snf[0x15 + i * 2] = bank->smf[at + 1] = (unsigned char)((id + i) >> 8);
        bank->smf[at + 0x14] = (unsigned char)(i + 1);
        at += 24 + i + 1;
    }
}

static void free_bank(Bank *bank)
{
    free(bank->snf);
    free(bank->smf);
    memset(bank, 0, sizeof(*bank));
}

static int sounds_in(const Bank *bank)
{
    return bank->snf[0x0A];
}

static int has_words(Drm *d, int event, long field, int action, const short *want, int words)
{
    short got[WORDS];

    return (words_of(d, event, field, action, got, WORDS) == words) && (memcmp(got, want, (size_t)words * sizeof(*want)) == 0);
}

/* the first word `from` of the action is `to` now */
static void change_word(Drm *d, int event, int action, int from, int to)
{
    long at = ptr(d, ptr(d, ptr(d, find_event(d, event) + E_ACTIONS) + action * 4) + CODE_WORDS);

    while (g16(d, at) != from)
    {
        at += 2;
    }

    p16(d, at, to);
}

static void rename_intro(Drm *d, const char *name, int num)
{
    p32(d, find_intro(d, name, num) + I_NUMBER, 9);
}

#define HAS(d, event, action, want)     has_words(d, event, E_ACTIONS, action, want, COUNT(want))

/* --- lair2 --- */

static const SmallObject lair2_objects[] =
{
    { "ldoora", 0, 10, { 0 }, 1 }, { "ldoora", 1, 11, { 0 }, 1 }, { "ldoore", 0, 12, { 0 }, 1 }, { "ldoore", 1, 13, { 0 }, 1 }, { "ldoore", 2, 14, { 0 }, 1 },
    { "campath", 1, 21, { 10, 20, 30 }, 1 }, { "campath", 2, 22, { 10, 20, 30 }, 1 }, { "campath", 3, 23, { 10, 20, 30 }, 1 },
    { "campath", 4, 24, { 10, 20, 30 }, 1 }, { "campath", 5, 25, { 10, 20, 30 }, 1 }, { "campath", 6, 26, { 10, 20, 30 }, 1 }
};

static void make_lair2(Drm *d, const SmallObject *object)
{
    const SmallRoom plan = { "lair2", 0, &wall, 1, object, COUNT(lair2_objects), 0, 0 };
    static const short small[] = { 2, 0, 1 };
    int i;

    small_room(d, &plan);

    for (i = 0; i < 3; i++)
    {
        static const short both[] = { DO, HOLD, PLAYTO(0, 21), PLAYTO(1, 17), CAMERA_START, TIMER(19), CAMERA(ATTR_RESTOREMODE), END, FREE, DONE };
        static const short one[] = { DO, HOLD, TIMER(8), PLAYTO(1, 17), CAMERA_START, TIMER(19), CAMERA(ATTR_RESTOREMODE), END, FREE, DONE };
        const long ev = add_event(d, i + 1);

        event_object(d, ev, EVENT_ID_INSTANCE, 0, g32(d, L_UNIT_ID), (i == 2) ? 99 : 10 + i);
        event_object(d, ev, EVENT_ID_INSTANCE, 0, g32(d, L_UNIT_ID), 12 + small[i]);
        add_action(d, ev, NULL, 0, (i < 2) ? both : one, (i < 2) ? COUNT(both) : COUNT(one), NULL);
    }
}

static void test_levers(void)
{
    static const short to[6][4] =
    {
        { -3500, -2900, 6900, 50 }, { -3470, 4685, 5250, 35 }, { 300, 4800, 8700, 50 }, { 5845, -20, 6100, 35 }, { 766, -3196, 8900, 50 }, { -2930, -5040, 3500, 35 }
    };
    /* the objects 2 and 3 are the event itself and the room's signal */
    static const short with_double[] =
    {
        DO, HOLD, PLAYTO(0, 21), PLAYTO(1, 17), CAMERA_START, STARTS(0, 0), TIMER(24), STARTS(0, 1), TIMER(18), ONE(1, ATTR_HIDE), TIMER(73),
        CAMERA(ATTR_RESTOREMODE), END, FREE, DONE
    };
    static const short alone[] =
    {
        DO, HOLD, TIMER(8), PLAYTO(1, 17), STARTS(1, 0), CAMERA_START, TIMER(42), ONE(1, ATTR_HIDE), TIMER(73), CAMERA(ATTR_RESTOREMODE), END, FREE, DONE
    };
    static const short loaded[] = { LOADED_WITH(3, 2, 1, AND) }, hidden[] = { DO, ONE(1, ATTR_HIDE), DONE };
    Bank sounds = { 0 }, disc;
    Drm d;
    int i, a;

    scenario = "lair2's levers: the cameras go to the doors at once, and one door sounds";
    make_bank(&disc, 273, 3);
    make_lair2(&d, lair2_objects);
    CHECK(lair2_scenes(&d, &sounds, &disc) && (sounds_in(&sounds) == 1) && bank_has(&sounds, 274));

    for (i = 0; i < 3; i++)
    {
        CHECK((i < 2) ? HAS(&d, i + 1, 0, with_double) : HAS(&d, i + 1, 0, alone));
        CHECK(has_words(&d, i + 1, E_CONDITIONS, 1, loaded, COUNT(loaded)) && HAS(&d, i + 1, 1, hidden));       /* also after a return */
    }

    for (i = 0; i < 6; i++)
    {
        const long key = ptr(&d, intro_path(&d, "campath", i + 1));

        CHECK((g16(&d, key) == to[i][3]) && (g16(&d, key + KEY_SIZE) == 0));

        for (a = 0; a < 3; a++)
        {
            CHECK((g16(&d, key + KEY_AT + a * 2) == 10 + a * 10) && (g16(&d, key + KEY_SIZE + KEY_AT + a * 2) == to[i][a]));
            CHECK((g32(&d, key + KEY_OUT + a * 4) == to[i][a] - 10 - a * 10) && (g32(&d, key + KEY_SIZE + KEY_IN + a * 4) == 0));
        }
    }

    drm_free(&d);
    free_bank(&sounds);

    for (i = 0; i < COUNT(lair2_objects) + 4; i++)
    {
        static const char *const what[] = { "no scene", "a scene without its timer", "a camera with another path", "a bank without the sound" };
        SmallObject object[COUNT(lair2_objects)];
        const int k = i - COUNT(lair2_objects);

        scenario = (k < 0) ? "an object of lair2's scenes is not there" : what[k];
        memcpy(object, lair2_objects, sizeof(object));

        if (k < 0)
        {
            object[i].num += 30;
        }

        make_lair2(&d, object);

        switch (k)
        {
        case 0: p16(&d, find_event(&d, 3), 9); break;
        case 1: change_word(&d, 1, 0, ATTR_TIMER, ATTR_VARIABLE); break;
        case 2: p16(&d, intro_path(&d, "campath", 4) + SPLINE_COUNT, 3); break;
        case 3: disc.smf[16 + 24 + 1] = disc.snf[0x16] = 9; break;
        }

        CHECK(!lair2_scenes(&d, &sounds, &disc));

        drm_free(&d);
        free_bank(&sounds);
    }

    free_bank(&disc);
}

/* --- lair4 and mrlock12 --- */

static void test_great_doors(void)
{
    static const SmallObject leaf[] = { { "lairdr", 1, 5, { 0 }, 1 } };
    static const SmallRoom plan4 = { "lair4", 0, &wall, 1, leaf, 1, 0, 0 }, plan12 = { "mrlock12", 0, &wall, 1, NULL, 0, 0, 0 };
    static const short nothing[] = { DO, DONE }, opens4[] = { DO, PLAYTO(0, 50), DONE }, opens12[] = { DO, PLAYTO(0, 100), TIMER(100), OBJ(1), ATTR(ATTR_HIDE), END, DONE };
    static const short with4[] = { DO, STARTS(0, 0), PLAYTO(0, 50), DONE };
    static const short with12[] =
    {
        DO, PLAYTO(0, 100), STARTS(2, 0), TIMER(98), STARTS(2, 1), TIMER(2), SOUND(2, 0, ATTR_STOP), END, OBJ(1), ATTR(ATTR_HIDE), END, DONE
    };
    Bank sounds4 = { 0 }, sounds12 = { 0 }, gate, rolls;
    Drm lair4, mrlock12, ndoor;
    long ev, marker;
    int i, k;

    make_bank(&gate, 272, 4);
    make_bank(&rolls, 180, 60);

    for (k = 0; k < 5; k++)
    {
        static const char *const what[] = { "a great door sounds from its start on", "no scene", "a scene with other actions", "a bank without the sound", "a door without sounds" };
        int ok4, ok12;

        scenario = what[k];
        small_room(&lair4, &plan4);
        small_room(&mrlock12, &plan12);
        sound_object(&ndoor, 221, 181);
        ev = add_event(&lair4, (k == 1) ? 2 : 1);
        event_object(&lair4, ev, EVENT_ID_INSTANCE, 0, g32(&lair4, L_UNIT_ID), 5);

        for (i = 0; i < ((k == 2) ? 2 : 3); i++)
        {
            add_action(&lair4, ev, NULL, 0, (i < 2) ? nothing : opens4, (i < 2) ? COUNT(nothing) : COUNT(opens4), NULL);
        }

        ev = add_event(&mrlock12, (k == 1) ? 1 : 2);
        event_object(&mrlock12, ev, EVENT_ID_TGROUP, 1, g32(&mrlock12, L_UNIT_ID), 0);
        event_object(&mrlock12, ev, EVENT_ID_TGROUP, 2, g32(&mrlock12, L_UNIT_ID), 0);

        for (i = 0; i < 3; i++)
        {
            add_action(&mrlock12, ev, NULL, 0, ((i < 2) || (k == 2)) ? nothing : opens12, ((i < 2) || (k == 2)) ? COUNT(nothing) : COUNT(opens12), NULL);
        }

        if (k == 3)
        {
            gate.smf[16 + 25 + 26] = gate.snf[0x18] = 7;     /* 274 is 263 now */
        }

        if (k == 4)
        {
            p32(&ndoor, ptr(&ndoor, offsetof(Object, soundData)), 0);
        }

        ok4 = lair4_sound(&lair4, &sounds4, &gate);
        ok12 = mrlock12_sound(&mrlock12, &ndoor, &sounds12, &rolls);
        CHECK((ok4 == (k == 0)) && (ok12 == ((k == 0) || (k == 3))));

        if (k == 0)
        {
            CHECK(HAS(&lair4, 1, 2, with4) && HAS(&mrlock12, 2, 2, with12) && HAS(&mrlock12, 2, 0, nothing));
            CHECK((sounds_in(&sounds4) == 1) && bank_has(&sounds4, 274));
            CHECK((sounds_in(&sounds12) == 2) && bank_has(&sounds12, 221) && bank_has(&sounds12, 181));
            marker = ptr(&mrlock12, L_SOUND_LIST);
            CHECK((g32(&mrlock12, L_SOUNDS) == 1) && (g32(&mrlock12, marker + SFXMKR_ID) == 7471) &&
                (find_object(&mrlock12, find_event(&mrlock12, 2), EVENT_ID_INSTANCE, O_ID, 7471) != 0));
            CHECK((g16(&mrlock12, marker + SFXMKR_PLACE) == -15038) && (g16(&mrlock12, marker + SFXMKR_PLACE + 4) == 6400));
        }

        free_bank(&sounds4);
        free_bank(&sounds12);
        drm_free(&lair4);
        drm_free(&mrlock12);
        drm_free(&ndoor);
    }

    free_bank(&gate);
    free_bank(&rolls);
}

/* --- lair9 and its dials --- */

enum { DOOR1 = 31, DOOR2, DOOR3, DEVICE_ID, PART_ID, CAMERA1, CAMERA2, LEVER_ID = 41, DIAL_ID, SINK_ID };

static const SmallObject lair9_objects[] =
{
    { "spldum", 1, DOOR1, { 0 }, 1 }, { "spldum", 2, DOOR2, { 0 }, 1 }, { "spldum", 3, DOOR3, { 0 }, 1 }, { "trifrca", 0, DEVICE_ID }, { "trifrcb", 0, PART_ID },
    { "campath", 1, CAMERA1, { 100, 200, 300 }, 1 }, { "campath", 2, CAMERA2, { 400, 500, 600 }, 1 }
};

static const struct { const char *name; short dialEvent, dndoor, open, close, closeAction, door; } dials[] =
{
    { "lair7", 1, 3, 2, 3, 0, 3 }, { "lair17", 3, 0, 1, 2, 1, 2 }, { "lair21", 1, 2, 2, 3, 0, 1 }
};

static void make_lair9(Drm *d)
{
    static const SmallRoom plan = { "lair9", 0, &wall, 1, lair9_objects, COUNT(lair9_objects), 0, 0 };
    static const short turns[] = { DO, HOLD, CAMERA_START, TIMER(19), CAMERA(ATTR_RESTOREMODE), END, FREE, DONE };
    long ev;

    small_room(d, &plan);
    ev = add_event(d, 1);
    event_object(d, ev, EVENT_ID_INSTANCE, 0, g32(d, L_UNIT_ID), DEVICE_ID);
    add_action(d, ev, NULL, 0, turns, COUNT(turns), NULL);
    ev = add_event(d, 5);
    event_object(d, ev, EVENT_ID_INSTANCE, 0, g32(d, L_UNIT_ID), DEVICE_ID);
    add_action(d, ev, NULL, 0, NULL, 0, NULL);
    add_action(d, ev, NULL, 0, turns, COUNT(turns), NULL);
}

static void make_dial(Drm *d, int room)
{
    static const short turns[] =
    {
        DO, PLAYTO(0, 17), TIMER(8), HOLD, WIPE(-15), CAMERA(ATTR_SMOOTH), NUM(0), SET, CAMERA(ATTR_SPLINE0), OBJ(1), SET, CAMERA_TARGET(2),
        OBJ(3), ATTR(ATTR_ANIMATE), ATTR(ATTR_START), NUM(1), SET, CAMERA_START, TIMER(19), CAMERA(ATTR_RESTOREMODE), END, FREE, WIPE(15), FRAME(4, 21), DONE
    };
    static const short nothing[] = { DO, DONE }, down[] = { DO, PLAYTO(0, 75), DONE }, up[] = { DO, PLAYTO(0, 0), DONE };
    const SmallObject object[] = { { "lrdial", 0, DIAL_ID, { 0 }, 1 }, { "dndoor", dials[room].dndoor, SINK_ID, { 0 }, 1 } };
    const SmallRoom plan = { dials[room].name, 0, &wall, 1, object, COUNT(object), 0, 0 };
    const long unit = hash_unit("lair9");
    const int shown[] = { CAMERA2, CAMERA1, PART_ID, DOOR1 + dials[room].door - 1 };
    long ev;
    int i;

    small_room(d, &plan);
    ev = add_event(d, dials[room].dialEvent);
    event_object(d, ev, EVENT_ID_INSTANCE, 0, g32(d, L_UNIT_ID), DIAL_ID);

    for (i = 0; i < COUNT(shown); i++)
    {
        event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, shown[i]);
    }

    add_action(d, ev, NULL, 0, turns, COUNT(turns), NULL);

    for (i = 0; i < 2; i++)
    {
        ev = add_event(d, (i == 0) ? dials[room].open : dials[room].close);
        event_object(d, ev, EVENT_ID_INSTANCE, 0, g32(d, L_UNIT_ID), SINK_ID);

        if ((i == 1) && (dials[room].closeAction == 1))
        {
            add_action(d, ev, NULL, 0, nothing, COUNT(nothing), NULL);
        }

        add_action(d, ev, NULL, 0, (i == 0) ? down : up, COUNT(down), NULL);
    }
}

/* the UniqueID of object `index` of the event */
static long id_of(Drm *d, int event, int index)
{
    return g32(d, ptr(d, ptr(d, find_event(d, event) + E_OBJECTS) + index * 4) + offsetof(EventInstanceObject, introUniqueID));
}

static void test_dials(void)
{
    enum { HIDDEN = 5, DEVICE, NOISE, EYE, LOOK };       /* the objects that join the event */
    static const short scene[] =
    {
        DO, PLAYTO(0, 17), STARTS(0, 0), ONE(HIDDEN, ATTR_HIDE), TIMER(55), HOLD, WIPE(-15), CAMERA(ATTR_SMOOTH), NUM(0), SET, CAMERA(ATTR_SPLINE0), OBJ(EYE), SET,
        CAMERA_TARGET(LOOK), OBJ(3), ATTR(ATTR_ANIMATE), ATTR(ATTR_START), NUM(1), SET, STARTS(DEVICE, 0), CAMERA_START, TIMER(115), ONE(HIDDEN, ATTR_UNHIDE),
        PLAYTO(4, 75), STARTS(NOISE, 0), TIMER(24), STARTS(NOISE, 1), TIMER(56), CAMERA(ATTR_RESTOREMODE), END, FREE, WIPE(15), FRAME(4, 21), DONE
    };
    static const short once[] = { DO, HOLD, CAMERA_START, STARTS(0, 0), TIMER(115), CAMERA(ATTR_RESTOREMODE), END, FREE, DONE };
    static const short again[] =
    {
        DO, HOLD, CAMERA_START, TIMER(2), STARTS(0, 0), TIMER(35), STARTS(0, 1), TIMER(35), STARTS(0, 0), TIMER(43), CAMERA(ATTR_RESTOREMODE), END, FREE, DONE
    };
    static const short down[] = { DO, PLAYTO(0, 75), STARTS(0, 0), TIMER(24), STARTS(0, 1), DONE }, up[] = { DO, PLAYTO(0, 0), STARTS(0, 0), TIMER(24), STARTS(0, 1), DONE };
    static const short place[3][2][3] =
    {
        { { -760, 1507, -450 }, { 1450, 2020, -850 } }, { { -284, 1680, -450 }, { -2440, 830, -850 } }, { { 1678, -280, -450 }, { 850, -2440, -850 } }
    };
    Drm chamber, room, mrdoora;
    Bank sounds = { 0 }, disc;
    int i, k, n, a;

    make_bank(&disc, 221, 5);
    sound_object(&mrdoora, 222, 222);

    scenario = "lair9's device and doors sound";
    make_lair9(&chamber);
    CHECK(lair9_scenes(&chamber, &mrdoora, &sounds, &disc) && HAS(&chamber, 1, 0, once) && HAS(&chamber, 5, 1, again));
    CHECK((sounds_in(&sounds) == 2) && bank_has(&sounds, 222) && bank_has(&sounds, 224) && (g32(&chamber, L_SOUNDS) == 3));
    free_bank(&sounds);

    scenario = "a camera stands at its first place, and then in front of the door";

    for (i = 0; i < 6; i++)
    {
        static const short frames[] = { 112, 1, 80, 0 };
        const long it = find_intro(&chamber, "campath", 3 + i), keys = ptr(&chamber, intro_path(&chamber, "campath", 3 + i));

        CHECK((it != 0) && (g32(&chamber, it + I_ID) == 7462 + i) && (g32(&chamber, it + I_FLAGS) == 0x10000));

        for (k = 0; k < 4; k++)
        {
            CHECK(g16(&chamber, keys + k * KEY_SIZE) == frames[k]);

            for (a = 0; a < 3; a++)
            {
                CHECK(g16(&chamber, keys + k * KEY_SIZE + KEY_AT + a * 2) == ((k < 2) ? ((i % 2) ? 100 : 400) + a * 100 : place[i / 2][i % 2][a]));
                CHECK((g32(&chamber, keys + k * KEY_SIZE + KEY_OUT + a * 4) == 0) && (g32(&chamber, keys + k * KEY_SIZE + KEY_IN + a * 4) == 0));
            }
        }
    }

    for (i = 0; i < 3; i++)
    {
        scenario = "a dial's scene shows the device, and then the door that it opens";
        n = dials[i].dialEvent;
        make_dial(&room, i);
        CHECK(dial_scene(&room, i, &chamber, &sounds, &disc) && HAS(&room, n, 0, scene));
        CHECK((id_of(&room, n, DEVICE) == DEVICE_ID) && (id_of(&room, n, NOISE) == 7467 + dials[i].door));
        CHECK((id_of(&room, n, EYE) == 7460 + dials[i].door * 2) && (id_of(&room, n, LOOK) == 7461 + dials[i].door * 2));
        CHECK(find_object(&room, find_event(&room, n), EVENT_ID_TGROUP, O_NUMBER, 3) != 0);

        scenario = "the door of the dial's room sounds both ways";
        CHECK(HAS(&room, dials[i].open, 0, down) && HAS(&room, dials[i].close, dials[i].closeAction, up));
        CHECK((sounds_in(&sounds) == 2) && bank_has(&sounds, 222) && bank_has(&sounds, 223));
        free_bank(&sounds);
        drm_free(&room);
    }

    drm_free(&chamber);

    for (i = 0; i < 6; i++)
    {
        static const char *const what[] = { "no scene of one dial", "no scene of all dials", "no camera", "no target", "a camera without a path", "a door without sounds" };

        scenario = what[i];
        make_lair9(&chamber);

        switch (i)
        {
        case 0: p16(&chamber, find_event(&chamber, 1), 2); break;
        case 1: p16(&chamber, find_event(&chamber, 5), 2); break;
        case 2: rename_intro(&chamber, "campath", 2); break;
        case 3: rename_intro(&chamber, "campath", 1); break;
        case 4: cut_pointer(&chamber, find_intro(&chamber, "campath", 2) + I_PATH); break;
        case 5: p32(&mrdoora, ptr(&mrdoora, offsetof(Object, soundData)), 0); break;
        }

        CHECK(!lair9_scenes(&chamber, &mrdoora, &sounds, &disc));
        free_bank(&sounds);
        drm_free(&chamber);
    }

    make_lair9(&chamber);

    for (i = 0; i < 6; i++)
    {
        static const char *const what[] = { "no scene of the dial", "no opening", "no closing", "no dial", "no door in lair9", "no device" };

        scenario = what[i];
        make_dial(&room, 0);

        switch (i)
        {
        case 0: p16(&room, find_event(&room, 1), 9); break;
        case 1: p16(&room, find_event(&room, 2), 9); break;
        case 2: p16(&room, find_event(&room, 3), 9); break;
        case 3: rename_intro(&room, "lrdial", 0); break;
        case 4: rename_intro(&chamber, "spldum", 3); break;
        case 5: p32(&chamber, find_intro(&chamber, "spldum", 9) + I_NUMBER, 3); rename_intro(&chamber, "trifrca", 0); break;
        }

        CHECK(!dial_scene(&room, 0, &chamber, &sounds, &disc));
        free_bank(&sounds);
        drm_free(&room);
    }

    drm_free(&chamber);
    drm_free(&mrdoora);
    free_bank(&disc);
}

static void test_device(void)
{
    Drm device, mrdial;

    scenario = "the device has the second sound of the dial two times, because it starts again while it plays";
    sound_object(&mrdial, 223, 224);
    sound_object(&device, 1, 2);
    CHECK(device_sounds(&device, &mrdial));
    CHECK((g16(&device, ptr(&device, offsetof(Object, soundData)) + 18) == 224) && (g16(&device, ptr(&device, offsetof(Object, soundData)) + 34) == 224));
    CHECK(g32(&device, offsetof(Object, oflags2)) & 4);

    scenario = "a dial without sounds";
    p32(&mrdial, ptr(&mrdial, offsetof(Object, soundData)), 0);
    CHECK(!device_sounds(&device, &mrdial));
    drm_free(&device);
    drm_free(&mrdial);
}

int main(void)
{
    test_levers();
    test_great_doors();
    test_dials();
    test_device();
    puts("PASS lair scenes");

    return 0;
}
