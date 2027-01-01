/*
 * -uncut: the Undercity in the Human Citadel again. The retail disc has a
 * later city9, whose trench leads to other rooms. This file puts the April
 * prototype's city9 in its place. It writes into copies of the rooms:
 *
 *  - Its cellar (city10) and cistern (city11) are on the disc, but no room
 *    leads there. The cellar's doorways are not in their places. They go back
 *    to where the two rooms beside it have them.
 *  - Its arch without a signal gets one. The Undercity's last room (undrct25)
 *    leads there. That room and the one before it (undrct24) give the camera
 *    back at the doorways where nothing else does.
 *  - Its two scenes have the numbers that the disc gives their voices and
 *    animations. They play at night only.
 *  - It also has the disc's enemies, villagers, soul and flags.
 *  - The rooms next to it get its textures, and it gets theirs (uncut_textures.c).
 *  - The February prototype's pipe (city12 and city16) leads from the cistern
 *    to the Undercity's first room (undrct1). The later builds walled up its
 *    mouth there. This file opens that wall. The pipe has undrct1's stones, and
 *    its light goes from the cistern's to undrct1's. February's was dark iron.
 *    Its doorways set the camera as those of retail's flooded pipe (tower4) do.
 *  - The game draws only the rooms next to Raziel's, and a room only inside its
 *    doorway. So the pipe's two ends are also in the rooms that show them. The
 *    elbow is in the cistern, and the stretch behind the mouth in undrct1. The
 *    doorway between the pipe and undrct1 is behind that mouth.
 *  - Raziel can leave undrct15 for undrct1, high over the water. That is the way
 *    down to undrct12 and its lever.
 *  - Two doorways lead from undrct1 to undrct4. The upper one goes to the hole in the
 *    wall, so both put that room at the same place.
 *  - The hatch in undrct12's floor leads to undrct11. The arch beside it gets a doorway too.
 *  - undrct8, undrct10 and undrct21 have shorter fog. It hides the far doorway, behind which nothing shows.
 *  - The last two rooms, undrct24 and undrct25, have no light of their own. It goes
 *    from undrct17's to that of city9: this port's choice, as in the pipe.
 *  - The towers of undrct1 and the walls of undrct10 and undrct11 bend in the
 *    spectral realm, as in February. The floors stay, because February's trap Raziel.
 *  - The walkways of undrct1 and undrct22 have February's railing.
 *  - The Undercity's own rooms get their repairs in uncut_undercity_rooms.c, and their
 *    water in uncut_undercity_water.c.
 *  - undrct17 has the Priestess' fight (uncut_priestess_scene.c), and city9 the scene after it (uncut_story_lines.c).
 *    The way behind the hall has its looks and its last door (uncut_under_priestess.c).
 *
 * Called from uncut_routes.c.
 */
#include <stdlib.h>
#include <string.h>

#include "uncut_routes.h"
#include "uncut_script.h"

#define FIRST_ID        6540    /* UniqueIDs (lost_levels.c, NEW_UNIQUE_ID): 6540 to 6588 */
#define ARCH            23      /* undrct25's doorway 22 leads to it */
#define PIPE_DOORWAY    90      /* undrct1's, in the pipe. city16's doorway 2 leads to it */
#define ARCH_DOORWAY    3       /* undrct12's and undrct11's, in the arch beside the hatch */
#define PIPE_EVENT      90      /* no room has an event with this number */

/* --- the scenes --- */

/* April's numbers and the disc's */
typedef struct
{
    short april, disc;
} Number;

static const Number voices[] = { { 299, 381 }, { 321, 417 } };

/* The worshippers' (wrshp). April's 3 is a faster form of the disc's 17, in
 * which they stand. The scene's 4 and 7 are jumps in April's own list too. For
 * these they stand, or speak with the gesture that goes with 11. */
static const Number poses[] = { { 3, 17 }, { 4, 17 }, { 7, 13 }, { 11, 11 } };

static int renumber(short *w, const Number *number, int numbers)
{
    int i;

    for (i = 0; i < numbers; i++)
    {
        if (*w == number[i].april)
        {
            *w = number[i].disc;
            return 1;
        }
    }

    return 0;
}

/* A script with the disc's numbers: the voices that it plays, or -1. Raziel's
 * own animations go. Their host is not in April's room, and the game waits
 * for it forever (EVENT_DoAnimateAction). */
static int fit_script(Drm *d, long code)
{
    static const short voice[] = { GAME, ATTR(ATTR_VOICEPLAY), NUM(ANY) };
    static const short pose[] = { 1, ANY, ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(ANY) };
    static const short raziel[] = { PLAYER, ATTR(ATTR_ANIMATE) };
    int n = 0, to = 0, played = 0, i, end, known = 1;
    short *w = script_words(d, code, &n);

    for (i = 0; known && (w != NULL) && (i < n); i = end)
    {
        end = statement_end(w, n, i);

        if (find_statement(w, end, i, raziel, COUNT(raziel)) == i)
        {
            continue;
        }

        if (find_statement(w, end, i, voice, COUNT(voice)) == i)
        {
            known = renumber(&w[i + COUNT(voice) - 1], voices, COUNT(voices));
            played++;
        }
        else if (find_statement(w, end, i, pose, COUNT(pose)) == i)
        {
            known = renumber(&w[i + COUNT(pose) - 1], poses, COUNT(poses));
        }

        for (; i < end; i++)
        {
            p16(d, ptr(d, code + CODE_WORDS) + 2 * to++, w[i]);
        }
    }

    if (w != NULL)
    {
        p16(d, code, to);
    }

    free(w);

    return known ? played : -1;
}

static int fit_scenes(Drm *d)
{
    static const int scenes[] = { -1, -2 };     /* the view of the city, and the worshippers */
    int i, k;

    for (i = 0; i < COUNT(scenes); i++)
    {
        long ev = find_event(d, scenes[i]);
        int played = 0;

        for (k = 0; (ev != 0) && (played >= 0) && (k < d->body[ev + E_NUMACTIONS]); k++)
        {
            int more = fit_script(d, ptr(d, ptr(d, ev + E_ACTIONS) + k * 4));

            played = (more < 0) ? -1 : played + more;
        }

        if (played != 1)
        {
            return 0;
        }
    }

    return 1;
}

/* The scenes speak of the night, but no build tests the hour. So the events 1 and 2, which start
 * the scenes -1 and -2, wait until it is 19:00 to 06:00.
 * April's street has no enemies in the scenes. Here a worshipper would strike Raziel, who cannot
 * move, so all monsters stop as in most scenes of the disc. */
static int night_scenes(Drm *d)
{
    static const short end[] = { ENDIF }, night[] = { GAME, ATTR(ATTR_TIMEOFDAY), NUM(4), AND, ENDIF };
    static const short start[] = { DO }, stops[] = { DO, GAME, ATTR(ATTR_STOPALLMONSTERCONTROL), END };
    static const short control[] = { PLAYER, ATTR(ATTR_STARTCONTROL), END };
    static const short goes_on[] = { GAME, ATTR(ATTR_STARTALLMONSTERCONTROL), END, PLAYER, ATTR(ATTR_STARTCONTROL), END };
    static const Edit waits = SWAP(end, night), first = SWAP(start, stops), last = SWAP(control, goes_on);
    int n;

    for (n = 1; n <= 2; n++)
    {
        long scene = find_event(d, -n);

        if (!edit_script(d, find_event(d, n), E_CONDITIONS, 0, &waits, 1) || !edit_script(d, scene, E_ACTIONS, 0, &first, 1) ||
            !edit_script(d, scene, E_ACTIONS, d->body[scene + E_NUMACTIONS] - 1, &last, 1))
        {
            return 0;
        }
    }

    return 1;
}

/* --- the disc's objects --- */

/* The objects of the disc's city9 that April's lacks. They keep their UniqueIDs, so
 * nothing is there twice for a save. The two rooms are one building, so most of
 * them keep their places. The disc's EAGGOT and EAGGOTS stay out: they are not
 * in its object list, so the game never loads them. */
static const ObjectCopy citizens[] =
{
    { "sluagh", 1 }, { "sluagh", 2 }, { "sluagh", 3 }, { "sluagh", 4 }, { "vlgrc", 1 },
    { "vlgra", 2, 3 },                                                      /* April's room has a vlgra 2 */
    { "soul", 0, 0, 0, { -3339, -7910, -187 } },                            /* it was in the trench */
    { "flagcty", 1 }, { "flagcty", 2 }, { "flagcty", 3 }, { "flagcty", 4 }, { "flagcty", 5 },
    { "banrcty", 1 }, { "banrcty", 2 }
};

#define FLAGS           3       /* the event that moves the flags, which is the disc's 2 */

static int add_citizens(Drm *d, Drm *disc)
{
    static const char *const names[] = { "banrcty", "flagcty", "sluagh", "vlgrc" };     /* the others are always loaded, or April's too */
    static const Part part[] =
    {
        { EVENT_ID_SIGNAL, NULL, -4, 0 }, { EVENT_ID_INSTANCE, "banrcty", 1, 1 }, { EVENT_ID_INSTANCE, "banrcty", 2, 2 },
        { EVENT_ID_INSTANCE, "flagcty", 1, 3 }, { EVENT_ID_INSTANCE, "flagcty", 2, 4 }, { EVENT_ID_INSTANCE, "flagcty", 3, 5 },
        { EVENT_ID_INSTANCE, "flagcty", 4, 6 }, { EVENT_ID_INSTANCE, "flagcty", 5, 7 }
    };
    int index[COUNT(part)], i;
    long ev;

    if (!copy_objects(d, disc, citizens, COUNT(citizens), NULL))
    {
        return 0;
    }

    for (i = 0; i < COUNT(names); i++)
    {
        add_object_name(d, names[i]);
    }

    ev = add_part_event(d, FLAGS, part, COUNT(part), index);

    return (ev != 0) && add_disc_scene(d, ev, disc, 2, 0, part, COUNT(part), index, NULL, 0) && !d->bad;
}

/* --- the camera --- */

/* undrct24 and undrct25 put the camera on a path of their own (event 1). The
 * Lost Levels take it off at the doorways of undrct15 and undrct16. The rooms
 * beside these two do not. The game crashes with a camera on the path of a room
 * that is gone. So the camera leaves it when Raziel leaves them. */
static const short release[] = { DO, CAMERA(ATTR_MODE), NUM(13), SET, DONE };

/* The pipe has the camera of retail's flooded pipe, with the values of tower2
 * and tower4 at its doorways. */
static const struct
{
    int room, doorway;          /* he leaves the room there */
    short smooth, mode;
} pipe_cameras[] =
{
    { CITY11, 2, 40, 12 }, { UNDRCT1, PIPE_DOORWAY, 40, 12 }, { CITY12, 1, 60, 13 }, { CITY16, 2, 60, 13 }
};

/* The event `ev` sets the camera when Raziel leaves the room by `doorway`: 1, or 0. */
static int set_camera(Drm *d, long ev, int doorway, const short *camera, int words)
{
    static const short left[] = { IF, OBJ(0), ATTR(ATTR_CROSSED), END, ENDIF };
    int signal;

    if ((ev == 0) || (signal_face(d, doorway) == 0))
    {
        return 0;
    }

    signal = event_object(d, ev, EVENT_ID_SIGNAL, doorway, g32(d, L_UNIT_ID), 0);
    add_action(d, ev, left, COUNT(left), camera, words, &signal);

    return !d->bad;
}

/* --- the wall in undrct1 --- */

#define WALL_X          10240
#define CORNERS         8       /* the triangles that close the arch's corners */

/* The later builds closed the pipe's mouth. The wall's faces have all their
 * corners in this box, from the lowest to the highest. */
static const short wall[2][3] = { { WALL_X - 40, 5740, -12447 }, { WALL_X, 8310, -11160 } };

/* y and z on the wall's plane: the edge of the wall over the mouth, then the
 * mouth's arch */
static const short arch[][2] =
{
    { 5747, -11168 }, { 6384, -11168 }, { 7024, -11178 }, { 7664, -11168 }, { 8304, -11168 },
    { 5750, -11807 }, { 5870, -11327 }, { 6402, -11291 }, { 7657, -11291 }, { 8189, -11327 }, { 8309, -11807 }
};

static const unsigned char corners[CORNERS][3] =
{
    { 5, 6, 0 }, { 6, 7, 0 }, { 7, 1, 0 }, { 7, 2, 1 }, { 8, 3, 2 }, { 8, 4, 3 }, { 8, 9, 4 }, { 9, 10, 4 }
};

static int in_box(Drm *d, long v, const short low[3], const short high[3])
{
    int k, in = 1;

    for (k = 0; k < 3; k++)
    {
        in = in && (g16(d, v + k * 2) >= low[k]) && (g16(d, v + k * 2) <= high[k]);
    }

    return in;
}

static long vertex_at(Drm *d, long v)
{
    return ptr(d, T(d) + T_VERTICES) + v * VERTEX_SIZE;
}

/* the arch's vertices, each with the light of the wall's nearest one: the number of the first */
static long add_arch(Drm *d)
{
    long old = g32(d, T(d) + T_NUMVERTICES), first = old, morph, v;
    int i;

    grow_terrain(d, COUNT(arch), 0, 0);
    morph = ptr(d, T(d) + T_MORPHCOLOR);

    for (i = 0; i < COUNT(arch); i++)
    {
        long to = vertex_at(d, first + i), least = 0x7FFFFFFF;

        for (v = 0; (v < old) && !d->bad; v++)
        {
            long from = vertex_at(d, v), y = g16(d, from + 2) - arch[i][0], z = g16(d, from + 4) - arch[i][1];

            if (in_box(d, from, wall[0], wall[1]) && (y * y + z * z < least))
            {
                least = y * y + z * z;
                memcpy(d->body + to, d->body + from, VERTEX_SIZE);

                if (morph != 0)
                {
                    p16(d, morph + (first + i) * 2, g16(d, morph + v * 2));
                }
            }
        }

        p16(d, to + 2, arch[i][0]);
        p16(d, to + 4, arch[i][1]);
    }

    /* the wall bulges back from its edges, which would leave gaps beside the pipe */
    for (v = 0; (v < first + COUNT(arch)) && !d->bad; v++)
    {
        if (in_box(d, vertex_at(d, v), wall[0], wall[1]))
        {
            p16(d, vertex_at(d, v), WALL_X);
        }
    }

    return first;
}

/* The mouth is open again. A face of the wall becomes a triangle at the arch
 * that is in its leaf, or it leaves the leaf. Returns 1, or 0 for another wall. */
static int open_wall(Drm *d)
{
    long first = add_arch(d), trees = ptr(d, T(d) + T_TREES), leaf = ptr(d, trees + TREE_LEAVES), end = ptr(d, trees + TREE_LEAVES_END);
    int placed[CORNERS] = { 0 }, made = 0, i, c, k;

    for (; (leaf < end) && !d->bad; leaf += LEAF_SIZE)
    {
        long list = ptr(d, leaf + LEAF_FACES);
        short low[3], high[3];

        for (k = 0; k < 3; k++)
        {
            low[k] = (short)g16(d, leaf + LEAF_BOX + k * 2);
            high[k] = (short)g16(d, leaf + LEAF_BOX + 6 + k * 2);
        }

        for (i = 0; (i < g16(d, leaf + LEAF_COUNT)) && !d->bad; i++)
        {
            long face = list + i * FACE_SIZE;

            if (!face_in_box(d, face, wall[0], wall[1]))
            {
                continue;
            }

            for (c = 0; c < CORNERS; c++)
            {
                for (k = 0; !placed[c] && (k < 3) && in_box(d, vertex_at(d, first + corners[c][k]), low, high); k++)
                {
                }

                if (!placed[c] && (k == 3))
                {
                    break;
                }
            }

            if (c < CORNERS)
            {
                for (k = 0; k < 3; k++)
                {
                    p16(d, face + k * 2, (int)first + corners[c][k]);
                }

                placed[c] = 1;
                made++;
            }
            else
            {
                drop_face(d, leaf, i--);
            }
        }
    }

    return (made == CORNERS) && !d->bad;
}

/* --- the pipe's roof --- */

/* The pipe has a face for each of its two sides. This triangle of city16 has
 * only the outer one, which leaves a gap in the roof. It turns, with its
 * normals and its texture entry, which no other face has. 1, or 0 for another
 * roof. */
static int turn_roof(Drm *d)
{
    static const short corner[3][3] = { { 7943, 374, -12979 }, { 7895, -75, -12792 }, { 8432, -116, -12792 } };
    long i;
    int k, corners;

    for (i = 0; (i < g32(d, T(d) + T_NUMFACES)) && !d->bad; i++)
    {
        long face = ptr(d, T(d) + T_FACES) + i * FACE_SIZE, entry;

        for (k = 0; (k < 3) && in_box(d, vertex_at(d, g16(d, face + k * 2) & 0xFFFF), corner[k], corner[k]); k++)
        {
        }

        if (k == 3)
        {
            entry = ptr(d, T(d) + T_TEXSTART) + (g16(d, face + F_ENTRY) & 0xFFFF);
            turn_face(d, face);
            corners = g16(d, entry + TEX_CORNER2);
            p16(d, entry + TEX_CORNER2, g16(d, entry + TEX_CORNER3));
            p16(d, entry + TEX_CORNER3, corners);

            return !d->bad;
        }
    }

    return 0;
}

/* --- the pipe's light --- */

#define PIPE_LOW        (-660)      /* the x of its two ends */
#define PIPE_HIGH       10880
#define SPOT_LOW        7000        /* February's roof has a bright spot between them */
#define SPOT_HIGH       8700

/* The mean light of the pipe, and that of the cistern and of undrct1 where they
 * meet it. The material realm comes first, then the spectral one. */
static const struct
{
    int pipe, cistern[3], undrct1[3];
} lights[2] =
{
    { 36, { 145, 158, 163 }, { 88, 88, 87 } },
    { 16, { 0, 163, 178 }, { 1, 91, 97 } }
};

static int limit(int value, int low, int high)
{
    return (value < low) ? low : (value > high) ? high : value;
}

/* a colour (0: red) at `x`, which keeps its difference from the pipe's mean. The
 * bright spot goes. */
static int lift(int realm, int colour, int x, int light)
{
    int along = limit(x, PIPE_LOW, PIPE_HIGH) - PIPE_LOW, from = lights[realm].cistern[colour];

    if ((x > SPOT_LOW) && (x < SPOT_HIGH))
    {
        light = limit(light, 0, lights[realm].pipe);
    }

    light += from + (lights[realm].undrct1[colour] - from) * along / (PIPE_HIGH - PIPE_LOW) - lights[realm].pipe;

    return limit(light, 0, 255);
}

/* February's pipe is far darker than the later rooms at its ends. Its light
 * goes from the cistern's to undrct1's: this port's choice. */
static void light_pipe(Drm *d)
{
    long morph = ptr(d, T(d) + T_MORPHCOLOR), v;
    int k;

    for (v = 0; (v < g32(d, T(d) + T_NUMVERTICES)) && !d->bad; v++)
    {
        long vertex = vertex_at(d, v);
        int x = g16(d, vertex), old = (morph != 0) ? g16(d, morph + v * 2) : 0, spectral = 0;

        d->bad |= (vertex + VERTEX_SIZE > d->size);

        for (k = 0; (k < 3) && !d->bad; k++)
        {
            d->body[vertex + 8 + k] = (unsigned char)lift(0, k, x, d->body[vertex + 8 + k]);
            spectral |= (lift(1, k, x, ((old >> (k * 5)) & 31) * 8) >> 3) << (k * 5);
        }

        if (morph != 0)
        {
            p16(d, morph + v * 2, spectral);
        }
    }
}

/* --- the light of the last two rooms --- */

/* undrct25 has no list of spectral colours, and none of corners that move */
static void add_spectral_lists(Drm *d)
{
    long colours = append(d, g32(d, T(d) + T_NUMVERTICES) * 2), moves = append(d, MORPH_SIZE);

    p32(d, T(d) + T_MORPHCOLOR, colours);
    add_reloc(d, T(d) + T_MORPHCOLOR);
    p32(d, T(d) + T_MORPHDIFF, moves);
    add_reloc(d, T(d) + T_MORPHDIFF);
    p16(d, moves + MORPH_CORNER, -1);
}

/* The two rooms are one way, and their places are in the same coordinates. */
static int light_last_rooms(Drm *level)
{
    WayEnd end[2];

    add_spectral_lists(&level[UNDRCT25]);

    return way_end(&level[UNDRCT24], 10, &level[UNDRCT17], 11, &end[0]) && way_end(&level[UNDRCT25], 22, &level[CITY9], ARCH, &end[1]) &&
        light_way(&level[UNDRCT24], end) && light_way(&level[UNDRCT25], end);
}

/* --- the arch in undrct12 --- */

/* The only doorway from undrct12 to undrct11 lies flat in the hatch in the floor. The tunnel's roof is one
 * tile higher than the hatch, behind an arch at its side with the lowest x. Raziel can jump through that arch
 * over the hatch. Without a doorway in it, he is still in undrct12 for the game, and it draws no floor and no water. */
static int add_hatch_arch(Drm *over, Drm *under)
{
    long hatch = signal_face(over, 1);
    int at[3], low[2] = { 0x7FFF, 0x7FFF }, high = -0x8000, i;
    short corner[4][3];

    for (i = 0; (i < 6) && (hatch != 0); i++)
    {
        face_corner(over, hatch + (i / 3) * FACE_SIZE, i % 3, at);
        low[0] = (at[0] < low[0]) ? at[0] : low[0];
        low[1] = (at[1] < low[1]) ? at[1] : low[1];
        high = (at[1] > high) ? at[1] : high;
    }

    for (i = 0; (i < 4) && (hatch != 0); i++)
    {
        corner[i][0] = (short)low[0];
        corner[i][1] = (short)(((i == 1) || (i == 2)) ? high : low[1]);
        corner[i][2] = (short)(at[2] + ((i > 1) ? TILE : 0));
    }

    return (hatch != 0) && add_trigger(over, corner, ARCH_DOORWAY) && add_trigger(under, corner, ARCH_DOORWAY) &&
           link_doorway(over, ARCH_DOORWAY, "undrct11", ARCH_DOORWAY) && link_doorway(under, ARCH_DOORWAY, "undrct12", ARCH_DOORWAY) &&
           turn_doorway(under, ARCH_DOORWAY);
}

/* --- February's bends and railing --- */

static const int earlier[3] = { 0, -10, -6 }, same[3] = { 0, 0, 0 };       /* from February's undrct1 to this one */

static int add_railing(Drm *level)
{
    static const short low1[3] = { 4479, -1291, -6049 }, high1[3] = { 16646, 10871, -5726 };
    static const short low22[3] = { 4479, 10879, -6042 }, high22[3] = { 12161, 17280, -5720 };

    return add_rail(&level[UNDRCT1], &level[FEB_UNDRCT1], low1, high1, earlier) &&
        add_rail(&level[UNDRCT22], &level[FEB_UNDRCT22], low22, high22, same);
}

/* A corner of the railing that is on a wall bends with it. The others stay upright on the
 * walkways, which do not bend. */
static int bend_rooms(Drm *level)
{
    const long walls = g32(&level[UNDRCT1], T(&level[UNDRCT1]) + T_NUMVERTICES);        /* without the railing's corners */
    const Held chamber[] =
    {
        { 1, &level[UNDRCT2], 1 }, { 2, &level[UNDRCT4], 2 }, { 3, &level[UNDRCT4], 1 }, { 8, &level[UNDRCT15], 3 },
        { 9, &level[UNDRCT15], 4 }, { 99, &level[UNDRCT22], 98 }, { PIPE_DOORWAY, &level[CITY16], 2 }
    };
    const Held window[] = { { 1, &level[UNDRCT22], 4 }, { 3, &level[UNDRCT22], 3 }, { 2, &level[UNDRCT11], 1 } };
    const Held tunnel[] = { { 1, &level[UNDRCT10], 2 }, { 2, &level[UNDRCT12], 1 } };

    return add_railing(level) && take_bends(&level[UNDRCT1], &level[FEB_UNDRCT1], earlier, walls, 0, chamber, COUNT(chamber)) &&
        take_bends(&level[UNDRCT10], &level[FEB_UNDRCT10], same, 0, 0, window, COUNT(window)) &&
        take_bends(&level[UNDRCT11], &level[FEB_UNDRCT11], same, 0, 0, tunnel, COUNT(tunnel));
}

/* --- the fog --- */

/* The game does not draw a room two doorways away. In these rooms a doorway to one room shows a doorway to
 * another one, with only the background's colour behind it. The fog ends before the nearest such pair.
 * undrct12 has no fog in the Lost Levels, and gets that of undrct11. */
static void hide_far_doorways(Drm *level)
{
    static const struct { int room, end; } fog[] = { { UNDRCT8, 7000 }, { UNDRCT10, 5700 }, { UNDRCT12, 7000 }, { UNDRCT21, 7000 } };
    int i;

    for (i = 0; i < COUNT(fog); i++)
    {
        set_fog(&level[fog[i].room], fog[i].end - 2000, fog[i].end);
    }
}

/* NULL, or what is not as expected */
static const char *change_rooms(Drm *level, LinkRoom *room, Bank *sounds)
{
    static const short arch_corner[3] = { 7694, -2561, 629 }, pipe_corner[3] = { -660, 2342, -5786 }, here[3] = { 0, 0, 0 };
    /* The doorway between the pipe and undrct1, in undrct1. It is a ring of the pipe
     * behind the mouth. At the mouth, the game would still count Raziel in the pipe
     * when he sees undrct2, and not draw that room. This is the last ring that is
     * wholly under undrct1's low water. */
    static const short ring[4][3] = { { 7190, 6434, -11167 }, { 7190, 6434, -12447 }, { 7320, 7708, -12447 }, { 7320, 7708, -11167 } };
    static const short to_pipe[3] = { 640, -7146, -1625 };
    static const short to_undrct4[3] = { 0, -10, -646 };        /* by the lower doorway between the two rooms */
    /* The pipe's elbow stands in the cistern, in front of city12's doorway. The
     * stretch is as much of the pipe as undrct2 sees through undrct1. */
    static const short to_cistern[3] = { -1, 0, 0 };
    static const short stretch[3] = { 5485, 1284, -12407 }, to_undercity[3] = { 850, -526, 0 };
    long names;
    int i;

    if (!undercity_textures(level, room))
    {
        return "the textures are not as expected";
    }

    if (!undercity_scripts(level) || !undercity_water(level))
    {
        return "the switches or the water are not as expected";
    }

    if (!priestess_fight(level, sounds))
    {
        return "the Priestess' room is not as expected";
    }

    if (!fit_doorway(&level[CITY10], 1, 1, &level[CITY9], 2, here) || !fit_doorway(&level[CITY10], 2, 2, &level[CITY9], 3, here) ||
        !fit_doorway(&level[CITY10], 3, 3, &level[CITY11], 1, here))
    {
        return "the cellar's doorways are not as expected";
    }

    if ((signal_face(&level[UNDRCT25], 22) == 0) || !number_trigger(&level[CITY9], arch_corner, ARCH) ||
        !link_doorway(&level[CITY9], ARCH, "undrct25", 22))
    {
        return "the doorways are not as expected";
    }

    if (!open_wall(&level[UNDRCT1]) || !add_trigger(&level[UNDRCT1], ring, PIPE_DOORWAY) || !number_trigger(&level[CITY11], pipe_corner, 2) ||
        !fit_doorway(&level[CITY16], 2, 2, &level[UNDRCT1], PIPE_DOORWAY, to_pipe))
    {
        return "the pipe's mouths are not as expected";
    }

    if (!turn_roof(&level[CITY16]))
    {
        return "the pipe's roof is not as expected";
    }

    /* February's triggers with two sides have portals that face away */
    if (!turn_portal(&level[CITY12], 1) || !turn_portal(&level[CITY12], 98) || !turn_portal(&level[CITY16], 97))
    {
        return "the pipe's portals are not as expected";
    }

    /* The two halves of this doorway let him pass only into undrct15. Out of it, the
     * game had him still there: it did not load the rooms below, or draw him. */
    if (!turn_doorway(&level[UNDRCT15], 3) || !turn_doorway(&level[UNDRCT15], 4))
    {
        return "undrct15's doorway to undrct1 is not as expected";
    }

    /* The Lost Levels have it 320 lower than the hole in the wall. There it puts undrct4 too low, and
     * Raziel can swim over its trigger into a void. */
    if (!fit_doorway(&level[UNDRCT1], 2, 2, &level[UNDRCT4], 2, to_undrct4))
    {
        return "undrct1's upper doorway to undrct4 is not as expected";
    }

    if (!add_hatch_arch(&level[UNDRCT12], &level[UNDRCT11]))
    {
        return "undrct12's hatch to undrct11 is not as expected";
    }

    /* February's rooms have other unit IDs */
    if (!link_doorway(&level[CITY11], 2, "city12", 1) || !link_doorway(&level[CITY12], 1, "city11", 2) ||
        !link_doorway(&level[CITY12], 98, "city16", 97) || !link_doorway(&level[CITY16], 97, "city12", 98) ||
        !link_doorway(&level[CITY16], 2, "undrct1", PIPE_DOORWAY) || !link_doorway(&level[UNDRCT1], PIPE_DOORWAY, "city16", 2))
    {
        return "the pipe's doorways are not as expected";
    }

    for (i = CITY12; i <= CITY16; i++)
    {
        p32(&level[i], L_UNIT_ID, hash_unit(undercity_route.file[i].name));
        names = ptr(&level[i], L_OBJECTS);

        if ((names <= 0) || (names >= level[i].size))
        {
            return "a room of the pipe has no list of objects";
        }

        level[i].body[names] = 255;     /* the list names objects that the disc lacks, and no intro needs one */
        light_pipe(&level[i]);
    }

    /* The stretch behind the mouth is in undrct1. With another fog in city16, a
     * line shows where the stretch ends. city12 has the cistern's fog already. */
    take_fog(&level[CITY16], &level[UNDRCT1]);
    hide_far_doorways(level);

    /* after the pipe's light, which the copies take over */
    if (!copy_part(&level[CITY11], 2, &level[CITY12], 1, pipe_corner, to_cistern) ||
        !copy_part(&level[UNDRCT1], PIPE_DOORWAY, &level[CITY16], 2, stretch, to_undercity))
    {
        return "the pipe's ends are not as expected";
    }

    if (!light_last_rooms(level))
    {
        return "the light of undrct24 or undrct25 is not as expected";
    }

    if (!bend_rooms(level))
    {
        return "February's undrct1, undrct10, undrct11 or undrct22 is not as expected";
    }

    if (!undercity_walls(level))
    {
        return "the walls of the main chamber or the alcove, the lamp, the levers' steps, undrct12's bars or the stairs are not as expected";
    }

    if (!set_camera(&level[UNDRCT24], find_event(&level[UNDRCT24], 1), 10, release, COUNT(release)) ||
        !set_camera(&level[UNDRCT25], find_event(&level[UNDRCT25], 1), 22, release, COUNT(release)))
    {
        return "the camera's rooms are not as expected";
    }

    for (i = 0; i < COUNT(pipe_cameras); i++)
    {
        const short camera[] =
        {
            DO, CAMERA(ATTR_SMOOTH), NUM(pipe_cameras[i].smooth), SET, CAMERA(ATTR_MODE), NUM(pipe_cameras[i].mode), SET, DONE
        };
        Drm *d = &level[pipe_cameras[i].room];

        if (!set_camera(d, add_event(d, PIPE_EVENT), pipe_cameras[i].doorway, camera, COUNT(camera)))
        {
            return "the camera's rooms are not as expected";
        }
    }

    if (!fit_scenes(&level[CITY9]) || !night_scenes(&level[CITY9]))
    {
        return "the scenes of April's city9 are not as expected";
    }

    /* other rooms on the disc have April's UniqueIDs */
    if (!renumber_intros(&level[CITY9], FIRST_ID) || !renumber_intros(&level[CITY12], FIRST_ID + 47) ||
        !renumber_intros(&level[CITY16], FIRST_ID + 48))
    {
        return "a prototype's room has no objects";
    }

    if (!add_citizens(&level[CITY9], &level[DISC_CITY9]))
    {
        return "the disc's city9 is not as expected";
    }

    citadel_objects(&level[CITY9]);

    /* A save has the groups of terrain by their places in the list
     * (SAVE_UpdateLevelWithSave). The disc's city9 has two between April's first
     * one and its last. */
    add_empty_groups(&level[CITY9], 0, 2);

    if (!story_line(&level[CITY9], AFTER_PRIESTESS))
    {
        return "city9 has no place for the scene after the Priestess";
    }

    return under_priestess(level, room, sounds, &level[FEB_UNDRCT22]);
}

const Route undercity_route =
{
    {
        { "city8", NULL, NULL, READ_LEVEL | NEW_BLOCK },
        { "city9", NULL, APRIL, NEW_LEVEL | NEW_BLOCK, "ct" },      /* the music of the disc's */
        { "city10", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "city11", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "city12", NULL, FEBRUARY, NEW_LEVEL | NEW_BLOCK, "ct" },
        { "city16", NULL, FEBRUARY, NEW_LEVEL | NEW_BLOCK, "ct" },
        { "undrct1", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "undrct2", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "undrct3", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "undrct4", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "undrct5", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "undrct8", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "undrct9", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "undrct10", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "undrct11", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "undrct12", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "undrct15", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "undrct16", NULL, NULL, NEW_BLOCK },
        { "undrct17", NULL, NULL, NEW_LEVEL | NEW_BLOCK | NEW_SOUNDS },
        { "undrct20", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "undrct21", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "undrct22", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "undrct23", NULL, NULL, READ_LEVEL | READ_BLOCK },
        { "undrct24", NULL, NULL, NEW_LEVEL | NEW_BLOCK },
        { "undrct25", NULL, NULL, NEW_LEVEL | NEW_BLOCK | NEW_SOUNDS },
        { "undrct26", NULL, NULL, NEW_BLOCK },
        { "city9", NULL, NULL, READ_LEVEL },
        { "undrct1", NULL, FEBRUARY_16, READ_LEVEL | READ_BLOCK | MOVE_PICTURES },
        { "undrct10", NULL, FEBRUARY_16, READ_LEVEL },
        { "undrct11", NULL, FEBRUARY_16, READ_LEVEL },
        { "undrct22", NULL, FEBRUARY_16, READ_LEVEL | READ_BLOCK | MOVE_PICTURES },
        { "huba4", NULL, NULL, READ_LEVEL | READ_SOUNDS },
        { "nighta4", NULL, NULL, READ_LEVEL | READ_SOUNDS },
        { "undrct3", NULL, FEBRUARY_16, READ_LEVEL }
    },
    UNDERCITY_FILES, change_rooms
};
