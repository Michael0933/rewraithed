/*
 * -uncut: the Smokestack's puzzle with the water (mrlock4). A possessed
 * Turelim pushes the lever across the chasm (uncut_possession.c). The lever
 * unlocks the crank, and the crank raises the water. This file writes into a
 * copy of the Lost Levels' room:
 *
 *  - The crank and the camera on it are at the February prototype's places,
 *    where Raziel can turn it.
 *  - The lever leans to the room until the Turelim pushes it up. Then it is
 *    locked. The scene shows the crank from its front.
 *  - The crank's scene starts with the pull. It waits until the water stands
 *    still, because the end of the move lowers the level again (EVENT.c,
 *    EVENT_ProcessMovingWater).
 *  - The low water is deep enough to swim. In the Lost Levels Raziel stands in it, and no
 *    jump from there gets him out of the pit. The raised water is where it was.
 *  - The low water goes up to the walls, and the raised water has one picture.
 *  - In the spectral realm, where he cannot swim, a ledge's edge is low enough for his jump.
 *  - The falling water is clear, its picture moves, and it sounds as the water
 *    in nighta5 does.
 *  - The room keeps the state of the puzzle, as the disc's rooms with water
 *    do. It has one load action for each value of the puzzle's variable.
 *  - The Turelim comes back each time the room loads (MONLIB.c,
 *    MON_ProcessIntro). Without him, nobody can push the lever.
 *
 * What stays of the scripts is the room's own.
 *
 * Called from uncut_smokestack.c.
 */
#include <stdlib.h>
#include <string.h>

#include "uncut_routes.h"
#include "uncut_script.h"

#define LOST_CRANK_Z    5606    /* the crank's height in the Lost Levels */

/* event 1's variable 0 */
enum { LOCKED = 1, UNLOCKED, RAISED };

#define PUZZLE          1       /* the events */
#define LOAD            2
#define LEVER_SCENE     3
#define CRANK_SCENE     4

#define SOUND_ID        6608    /* UniqueID (lost_levels.c, NEW_UNIQUE_ID) */

/* the terrain groups */
#define OLD_WATER       1       /* the scene moves it */
#define NEW_WATER       2       /* and shows this one when it is up */
#define FALL            3
#define FOAM            4       /* around the foot of the fall */
#define SOLID_FALL      5       /* the fall again, not clear */

/* The lowest water in which he swims and shoots out of it to the ledges beside the pit is 300
 * higher than the Lost Levels'. 40 more make it sure. The doorway to mrlock5 is still too high. */
#define LIFT            340

#define FOAM_LIGHT      20      /* more shows where it ends */
#define CLEAR           2       /* a vertex code's bit for a clear face */
#define PAGE_CLEAR      0x20    /* a texture page's bits for additive colour */

/* the event's own index of an event, a signal or a terrain group of the room */
static int object_of(Drm *d, long ev, int type, int number)
{
    return event_object(d, ev, type, number, g32(d, L_UNIT_ID), 0);
}

/* the words of the event's only action, with room for `more`: malloc'd, or NULL */
static short *only_action(Drm *d, long ev, int more, int *n)
{
    short *w = script_words(d, ptr(d, ptr(d, ev + E_ACTIONS)), n), *longer;

    if ((w == NULL) || (d->body[ev + E_NUMACTIONS] != 1) || (ptr(d, ptr(d, ev + E_CONDITIONS)) == 0) ||
        ((longer = (short *)realloc(w, (size_t)(*n + more) * sizeof(*w))) == NULL))
    {
        free(w);
        return NULL;
    }

    return longer;
}

/* --- the lever --- */

/* The poses of its clip 0, from upright (0) to the lean (15). A lever is upright
 * while it is off, so this one is on until the Turelim pushes it. Its model has no blend
 * of two clips. */
#define LEAN            15
#define UPRIGHT(o)      OBJ(o), ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(1), SET, OBJ(o), ATTR(ATTR_ANIMATE), ATTR(ATTR_START), END
#define PUSHED(o)       OBJ(o), ATTR(ATTR_SWITCHOFF), END, OBJ(o), ATTR(ATTR_DISABLE), END      /* in a room that loads */
#define REACH           8       /* ticks until the Turelim's hands are at it */

/* The room's load action, one time for a crank that is locked and one time for
 * one that is not. */
static int keep_lever(Drm *d, long ev)
{
    const int puzzle = object_of(d, ev, EVENT_ID_EVENT, PUZZLE), crank = room_object(d, ev, "mmcrank", 1);
    const int lever = room_object(d, ev, "lngswch", 1), loaded = object_of(d, ev, EVENT_ID_SIGNAL, -4);
    const short before[] = { LOADED_WITH(loaded, puzzle, UNLOCKED, LESS) }, after[] = { LOADED_WITH(loaded, puzzle, UNLOCKED, AND) };
    const short disable[] = { OBJ(crank), ATTR(ATTR_DISABLE), END }, enable[] = { OBJ(crank), ATTR(ATTR_ENABLE), END };
    const short lock[] = { VARIABLE(puzzle, 0), NUM(LOCKED), SET }, done[] = { DONE };
    const short lean[] = { VARIABLE(puzzle, 0), NUM(LOCKED), SET, OBJ(lever), ATTR(ATTR_SWITCHON), END, POSE(lever, LEAN, ATTR_START) };
    const short pushed[] = { PUSHED(lever) };
    const Edit locked[] = { { lock, COUNT(lock), done, 1, lean, COUNT(lean) } };
    const Edit unlocked[] = { { disable, COUNT(disable), NULL, 0, enable, COUNT(enable) }, { lock, COUNT(lock), NULL, 0, pushed, COUNT(pushed) } };
    int n = 0, m, ok = 0;
    short *w = only_action(d, ev, COUNT(lean), &n), *again = only_action(d, ev, COUNT(pushed), &m);

    if ((w != NULL) && (again != NULL))
    {
        n = edit_words(w, n, locked, COUNT(locked));
        m = edit_words(again, m, unlocked, COUNT(unlocked));
        ok = (n > 0) && (m > 0);
    }

    if (ok)
    {
        set_script(d, ev, E_CONDITIONS, 0, before, COUNT(before));
        set_script(d, ev, E_ACTIONS, 0, w, n);
        add_action(d, ev, after, COUNT(after), again, m, NULL);
    }

    free(w);
    free(again);

    return ok;
}

/* The lever goes up under the Turelim's hands. Then the camera shows the crank. The Lost
 * Levels' scene takes its camera away in the statement after the one that sets it. */
static int push_lever(Drm *d, long ev)
{
    const int puzzle = object_of(d, ev, EVENT_ID_EVENT, PUZZLE), lever = room_object(d, ev, "lngswch", 1);
    const int camera = room_object(d, ev, "campath", 3);
    const short pushed[] = { IF, OBJ(lever), ATTR(ATTR_SWITCHTURNINGOFF), END, VARIABLE(puzzle, 0), NUM(LOCKED), AND, ENDIF };
    const short timer[] = { GAME, ATTR(ATTR_TIMER), ANY, END }, path[] = { CAMERA(ATTR_SPLINE0), OBJ(ANY), SET };
    const short restore[] = { CAMERA(ATTR_RESTOREMODE), END }, control[] = { PLAYER, ATTR(ATTR_STARTCONTROL), END };
    const short push[] =
    {
        OBJ(lever), ATTR(ATTR_DISABLE), END, POSE(lever, LEAN, ATTR_SET), TIMER(REACH),
        POSE(lever, 7, ATTR_SET), TIMER(1), POSE(lever, 6, ATTR_SET), TIMER(1), POSE(lever, 5, ATTR_SET), TIMER(1),
        POSE(lever, 4, ATTR_SET), TIMER(1), POSE(lever, 3, ATTR_SET), TIMER(1),
        POSE(lever, 1, ATTR_START), TIMER(2),         /* the lever's sound is in the clip, at 2 */
        UPRIGHT(lever), TIMER(12)
    };
    const short front[] = { CAMERA(ATTR_SPLINE0), OBJ(camera), SET }, seen[] = { TIMER(45), CAMERA(ATTR_RESTOREMODE), END };
    const Edit edit[] =
    {
        { timer, COUNT(timer), NULL, 0, push, COUNT(push) },
        { path, COUNT(path), NULL, 0, front, COUNT(front) },
        { restore, COUNT(restore), control, COUNT(control), seen, COUNT(seen) }
    };
    int n = 0, ok;
    short *w = only_action(d, ev, COUNT(push) + COUNT(seen), &n);

    n = (w != NULL) ? edit_words(w, n, edit, COUNT(edit)) : -1;
    ok = (n > 0);

    if (ok)
    {
        set_script(d, ev, E_CONDITIONS, 0, pushed, COUNT(pushed));
        set_script(d, ev, E_ACTIONS, 0, w, n);
    }

    free(w);

    return ok;
}

/* --- the crank --- */

#define PULL_SHOWN      80      /* ticks: then his camera goes into his body */
#define RISE            250     /* the move of the water */
#define REST            42      /* and 18 of the fade, as after tower11's */

#define SOUND_TO(o, n, a, by, ticks)    SOUND(o, n, a), (by), (ticks), END

/* The scene from the pull on. Its last statements, from the old water that goes
 * to the crank that is locked, are also a load action. */
static int raise_water(Drm *d, long ev)
{
    const int puzzle = object_of(d, ev, EVENT_ID_EVENT, PUZZLE), crank = room_object(d, ev, "mmcrank", 1);
    const int lever = room_object(d, ev, "lngswch", 1), loaded = object_of(d, ev, EVENT_ID_SIGNAL, -4);
    const int water = object_of(d, ev, EVENT_ID_TGROUP, OLD_WATER), solidFall = object_of(d, ev, EVENT_ID_TGROUP, SOLID_FALL);
    const int sound = event_object(d, ev, EVENT_ID_INSTANCE, 0, g32(d, L_UNIT_ID), SOUND_ID);
    const short pulled[] = { IF, OBJ(crank), ATTR(ATTR_SWITCHTURNINGON), END, VARIABLE(puzzle, 0), NUM(UNLOCKED), AND, ENDIF };
    const short raised[] = { LOADED_WITH(loaded, puzzle, RAISED, AND) }, pushed[] = { PUSHED(lever), DONE };

    const short timer[] = { GAME, ATTR(ATTR_TIMER), ANY, END }, camera[] = { CAMERA(ATTR_SMOOTH), NUM(0), SET };
    const short solid[] = { OBJ(solidFall), ATTR(ATTR_UNHIDE), END }, hide[] = { OBJ(water), ATTR(ATTR_HIDE), END };
    const short move[] = { OBJ(water), ATTR(ATTR_WATERMOVEZ), ANY, RISE, END };
    const short disable[] = { OBJ(crank), ATTR(ATTR_DISABLE), END };
    const short restore[] = { CAMERA(ATTR_RESTOREMODE), END }, bars[] = { GAME, ATTR(ATTR_SCREENWIPE), 11, 15, END };

    const short pull[] = { TIMER(PULL_SHOWN) };
    const short runs[] =        /* the sounds as in city9, whose water runs as long. They end after his pull */
    {
        SOUND(sound, 0, ATTR_START), END, TIMER(6), SOUND_TO(sound, 0, ATTR_SET_PITCH, -250, 508), SOUND_TO(sound, 0, ATTR_SET_VOLUME, -20, 508),
        TIMER(2), SOUND(sound, 1, ATTR_START), END, TIMER(6), SOUND_TO(sound, 1, ATTR_SET_PITCH, -250, 500), SOUND_TO(sound, 1, ATTR_SET_VOLUME, -20, 500),
        TIMER(16), OBJ(crank), ATTR(ATTR_SWITCHOFF), END, PLAYER, ATTR(ATTR_SETACTION), NUM(3), SET, TIMER(60)
    };
    const short rests[] =
    {
        TIMER(RISE), SOUND_TO(sound, 0, ATTR_SET_VOLUME, -60, 55), SOUND_TO(sound, 1, ATTR_SET_VOLUME, -60, 55), TIMER(REST),
        GAME, ATTR(ATTR_SCREENWIPE), 10, -18, END, TIMER(18)
    };
    const short silence[] = { SOUND(sound, 0, ATTR_STOP), END, SOUND(sound, 1, ATTR_STOP), END };
    const short light[] = { GAME, ATTR(ATTR_SCREENWIPE), 10, 18, END, TIMER(18), GAME, ATTR(ATTR_SCREENWIPE), 11, 15, END };     /* one wipe at a time */
    const Edit edit[] =
    {
        { timer, COUNT(timer), camera, COUNT(camera), pull, COUNT(pull) },
        { solid, COUNT(solid), NULL, 0, NULL, 0 },
        { timer, COUNT(timer), NULL, 0, runs, COUNT(runs) },
        { move, COUNT(move), NULL, 0, KEEP },
        { timer, COUNT(timer), hide, COUNT(hide), rests, COUNT(rests) },
        { disable, COUNT(disable), NULL, 0, KEEP },
        { timer, COUNT(timer), restore, COUNT(restore), silence, COUNT(silence) },
        { bars, COUNT(bars), NULL, 0, light, COUNT(light) }
    };
    int n = 0, from, to, ok;
    short *w = only_action(d, ev, COUNT(runs) + COUNT(rests) + COUNT(silence) + COUNT(light), &n);

    n = (w != NULL) ? edit_words(w, n, edit, COUNT(edit)) : -1;
    ok = (n > 0);

    if (ok)
    {
        w[find_statement(w, n, 0, move, COUNT(move)) + 4] -= LIFT;      /* it ends where it did */
        set_script(d, ev, E_CONDITIONS, 0, pulled, COUNT(pulled));
        set_script(d, ev, E_ACTIONS, 0, w, n);
        from = find_statement(w, n, 0, hide, COUNT(hide));
        to = statement_end(w, n, find_statement(w, n, from, disable, COUNT(disable)));
        memcpy(w + to, pushed, sizeof(pushed));         /* in the place of the end */
        n = replace_words(w, to + COUNT(pushed), 2, from, w, 0);        /* after the DO */
        add_action(d, ev, raised, COUNT(raised), w, n, NULL);
    }

    free(w);

    return ok;
}

/* --- the water --- */

/* The Lost Levels' pictures of the fall (2) and of the water. The two places of
 * the copies are blank in the blocks of mrlock4, mrlock5 and mrlock10. */
static const MovingPicture moving[] =
{
    { 16, 0, 16, 255, 464, 126, 3, 3, 1 }, { 32, 0, 32, 255, 464, 189, 3, 3, 1 }, { 0, 0, 0, 255, 480, 141, 21, 1, 2 }
};

/* The faces of the terrain group turn clear, or get `light` if it is not 0.
 * Their count, or 0 for a group that is not as expected. */
static int change_group(Drm *d, int id, int light)
{
    long tree = find_tree(d, id), leaf = (tree != 0) ? ptr(d, tree + TREE_LEAVES) : 0, end = (tree != 0) ? ptr(d, tree + TREE_LEAVES_END) : 0;
    int faces = 0, i, k;

    for (; (leaf != 0) && (leaf < end) && !d->bad; leaf += LEAF_SIZE)
    {
        long face = ptr(d, leaf + LEAF_FACES);

        for (i = g16(d, leaf + LEAF_COUNT); (i > 0) && !d->bad; i--, face += FACE_SIZE, faces++)
        {
            long entry = g16(d, face + F_ENTRY) & 0xFFFF, page = ptr(d, T(d) + T_TEXSTART) + entry + TEX_PAGE;

            d->bad |= (entry == 0xFFFF);        /* a face with no picture */

            if (light == 0)
            {
                p16(d, page, g16(d, page) | PAGE_CLEAR);
            }

            for (k = 0; k < 3; k++)
            {
                long color = ptr(d, T(d) + T_VERTICES) + (g16(d, face + k * 2) & 0xFFFF) * VERTEX_SIZE + 8;
                long code = g32(d, color);

                if (!d->bad)
                {
                    p32(d, color, (light == 0) ? (long)((unsigned long)code | (CLEAR << 24)) : (long)(((unsigned long)code & 0xFF000000UL) | (light * 0x10101)));
                }
            }
        }
    }

    return d->bad ? 0 : faces;
}

/* The low water goes up to the walls. In the Lost Levels it ends up to 760 before them, in the corner beside
 * mrlock5. The rest of its edge moves by about 100. 1, or 0 */
static int widen_water(Drm *d)
{
    static const CornerMove edge[] =
    {
        { { -881, 22098, 2123 }, { 45, 11 } }, { { -626, 21336, 2123 }, { 59, 25 } }, { { -255, 20623, 2123 }, { 68, 42 } },
        { { 222, 19977, 2123 }, { 71, 61 } }, { { 795, 19414, 2123 }, { 68, 81 } }, { { 1449, 18947, 2123 }, { 60, 99 } },
        { { 2168, 18589, 2123 }, { 46, 114 } }, { { 2935, 18347, 2123 }, { 45, 57 } }, { { -2285, 26205, 2123 }, { -36, 105 } },
        { { -1678, 26409, 2123 }, { -35, 104 } }, { { -1072, 26612, 2123 }, { -35, 104 } }, { { -465, 26815, 2123 }, { -34, 104 } }
    };
    /* A new one gets the light of the one before it. So the first is a dark one, as all the others at a wall are.
     * The last four are the old edge, with white foam in three. */
    static const short corner[][3] =
    {
        { -4543, 23269, 2123 }, { -4861, 23926, 2118 }, { -5137, 24081, 2118 }, { -4789, 24790, 2118 }, { -4370, 25486, 2118 },
        { -4092, 25332, 2118 }, { -3520, 25899, 2123 }, { -3027, 26063, 2123 },
        { -4312, 24026, 2118 }, { -3964, 24734, 2118 }, { -3574, 25433, 2123 }, { -2913, 25982, 2123 }
    };
    static const short beside[3] = { -3684, 24249, 2123 };      /* inside the water: the light for the foam's corners */
#define WATER(a, b, c, e)       { { a, b, c, e }, 0, 0, 63 }, { { b, a, e, c }, 0, 0, 63 }      /* from above, and from below */
#define WATER_HALF(a, b, c)     { { a, b, c, c }, 0, 0, 63 }, { { b, a, c, c }, 0, 0, 63 }
    static const Quad quad[] =
    {
        WATER_HALF(0, 8, 1), WATER_HALF(8, 2, 1), WATER(8, 9, 3, 2), WATER(9, 5, 4, 3), WATER_HALF(9, 10, 5), WATER_HALF(10, 6, 5),
        WATER(10, 11, 7, 6)
    };
    const long group = (find_tree(d, OLD_WATER) - ptr(d, T(d) + T_TREES)) / TREE_SIZE, leaf = ptr(d, find_tree(d, OLD_WATER) + TREE_LEAVES);
    const int kind = g16(d, ptr(d, leaf + LEAF_FACES) + F_FLAGS);
    long face = g32(d, T(d) + T_NUMFACES), inside;
    int light[6], i;

    if (!move_corners(d, OLD_WATER, edge, COUNT(edge), 0) || !add_group_quads(d, group, corner, COUNT(corner), quad, COUNT(quad)) ||
        ((inside = find_corner(d, beside)) < 0))
    {
        return 0;
    }

    for (; face < g32(d, T(d) + T_NUMFACES); face++)
    {
        p16(d, ptr(d, T(d) + T_FACES) + face * FACE_SIZE + F_FLAGS, kind);
    }

    get_light(d, inside, light);

    for (i = 8; i < 11; i++)
    {
        put_light(d, find_corner(d, corner[i]), light);
    }

    return !d->bad;
}

#define ODD_FACES       4       /* of the raised water, in the Lost Levels */

/* The raised water has one picture, also on the faces that show another one. 1, or 0 */
static int one_picture(Drm *d)
{
    const long tree = find_tree(d, NEW_WATER), first = ptr(d, T(d) + T_TEXSTART), faces = ptr(d, T(d) + T_FACES);
    long leaf = (tree != 0) ? ptr(d, tree + TREE_LEAVES) : 0, odd[ODD_FACES], water = -1;
    int odds = 0, i, k;

    for (; (tree != 0) && (leaf < ptr(d, tree + TREE_LEAVES_END)) && !d->bad; leaf += LEAF_SIZE)
    {
        for (i = 0; (i < g16(d, leaf + LEAF_COUNT)) && !d->bad; i++)
        {
            const long face = ptr(d, leaf + LEAF_FACES) + i * FACE_SIZE, entry = g16(d, face + F_ENTRY) & 0xFFFF;

            water = (water < 0) ? entry : water;

            if ((g16(d, first + entry + TEX_PAGE) != g16(d, first + water + TEX_PAGE)) ||
                (g16(d, first + entry + TEX_CLUT) != g16(d, first + water + TEX_CLUT)))
            {
                if (odds == ODD_FACES)
                {
                    return 0;
                }

                odd[odds++] = (face - faces) / FACE_SIZE;
            }
        }
    }

    for (i = 0; (i < odds) && !d->bad; i++)
    {
        const long entry = own_entry(d, odd[i]);
        int whole[4], own[4];

        p16(d, entry + TEX_PAGE, g16(d, ptr(d, T(d) + T_TEXSTART) + water + TEX_PAGE));
        p16(d, entry + TEX_CLUT, g16(d, ptr(d, T(d) + T_TEXSTART) + water + TEX_CLUT));

        if (d->bad)
        {
            return 0;
        }

        picture_box(d->body + ptr(d, T(d) + T_TEXSTART) + water, whole);
        picture_box(d->body + entry, own);

        for (k = 0; k < 6; k++)     /* u and v of the three corners: each is at one end of the picture */
        {
            unsigned char *at = d->body + entry + k / 2 * 4 + k % 2;

            *at = (unsigned char)whole[(*at * 2 > own[k % 2] + own[2 + k % 2]) ? 2 + k % 2 : k % 2];
        }
    }

    return (odds == ODD_FACES) && !d->bad;
}

/* In the spectral realm the water does not carry him, and the ledge beside the pit is about 130 too high for his jump.
 * There its two front corners go down. With 260 each jump from near it gets him out, also at 30 FPS, and 40 more
 * make it sure. With 340 he slides off the slope. 1, or 0 */
static int lower_ledge(Drm *d)
{
    static const CornerMove edge[] = { { { -901, 24608, 3860 }, { 0, 0, -300 } }, { { -1020, 23813, 3860 }, { 0, 0, -300 } } };

    return move_corners(d, 0, edge, COUNT(edge), 1);
}

/* --- the room --- */

/* a still camera (two keys at one place) goes up or down to `z` */
static int move_camera(Drm *d, int num, int z)
{
    long it = find_intro(d, "campath", num), spline = (it != 0) ? ptr(d, ptr(d, it + I_PATH)) : 0;
    int i;

    if ((spline == 0) || (g16(d, spline + SPLINE_COUNT) != 2))
    {
        return 0;
    }

    p16(d, it + I_PLACE + 4, z);

    for (i = 0; i < 2; i++)
    {
        p16(d, ptr(d, spline) + i * KEY_SIZE + KEY_AT + 4, z);
    }

    return 1;
}

int morlock_water(Drm *d, unsigned char *const image[WATER_ROOMS], Bank *sounds, Drm *crank, const Bank *crankSounds)
{
    static const short place[3] = { 4587, 23429, 5780 };        /* February's crank */
    static const short comes_back[4] = { INI_COMES_BACK };      /* the command, and the end of the list */
    static const short middle[3] = { 1000, 22600, 4000 };       /* of the falling water: all the cameras hear it */
    long it = find_intro(d, "mmcrank", 1), morlock = find_intro(d, "morlock", 1), low = find_intro(d, "marker", 1), tree = find_tree(d, OLD_WATER);
    int i;

    if ((it == 0) || (g16(d, it + I_PLACE + 4) != LOST_CRANK_Z) || (low == 0) || (tree == 0) || (morlock == 0) || (ptr(d, morlock + I_DATA) != 0) ||
        (find_intro(d, "lngswch", 1) == 0) || (find_intro(d, "campath", 3) == 0) || (find_event(d, LOAD) == 0) || (find_event(d, LEVER_SCENE) == 0) ||
        (find_event(d, CRANK_SCENE) == 0) || (g32(crank, L_SOUNDS) != 1))
    {
        return 0;
    }

    for (i = 0; i < 3; i++)
    {
        p16(d, it + I_PLACE + i * 2, place[i]);
    }

    p16(d, low + I_PLACE + 4, g16(d, low + I_PLACE + 4) + LIFT);
    p16(d, tree + FIELD(BSPTree, globalOffset.z), g16(d, tree + FIELD(BSPTree, globalOffset.z)) + LIFT);
    put_data(d, morlock, comes_back, COUNT(comes_back));

    return widen_water(d) && one_picture(d) && lower_ledge(d) && move_camera(d, 1, 6319) && change_group(d, FALL, 0) && change_group(d, FOAM, FOAM_LIGHT) &&
        move_pictures(d, image, WATER_ROOMS, moving, COUNT(moving)) && bank_seed(sounds, crankSounds) &&
        add_sounds(d, SOUND_ID, middle, crank, g32(crank, ptr(crank, L_SOUND_LIST) + SFXMKR_ID), sounds, crankSounds) &&
        keep_lever(d, find_event(d, LOAD)) && push_lever(d, find_event(d, LEVER_SCENE)) && raise_water(d, find_event(d, CRANK_SCENE));
}
