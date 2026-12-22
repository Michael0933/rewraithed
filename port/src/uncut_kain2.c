/*
 * -uncut: the second Kain fight does not end the game. A soul comes from the
 * time portal, the Elder God gives Raziel Shift at Will, and the door opens.
 * The time portal lets nobody through after Kain.
 *
 * The game's script code runs each scene (EVENT.c). EVENT_DoInstanceAction
 * gives the ability (ATTR_ENABLEABILITY) and RAZIEL_OkToShift (RAZLIB.c)
 * reads it. This file writes scripts, intros with their paths, a sound
 * marker and two object names into copies of the disc's chrono1, chrono18
 * and under1. The reward scene is Dumah's (nighta4 event -1) with one soul,
 * the time portal and the door. The scene and its sounds come from nighta4 on
 * the player's disc. The citadel scene and the Elder God's come from under1.
 * The meeting with Kain starts at "Eternity is relentless".
 *
 * Called from add_uncut_kain2 (mod_files.c) at start-up.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Game/EXTRA.h"      /* ATTR_*, EVENT_ID_* */

#include "uncut_kain2.h"

#define FIGHT_UNIT      "chrono1"
#define DOOR_UNIT       "chrono18"
#define ELDER_UNIT      "under1"
#define ARIEL_UNIT      "pillars1"

/* Level and Event fields */
#define L_EVENTS        0xDC
#define L_SOUNDS        0xE8    /* the count of SFXMkr, then the list */
#define SFXMKR_SIZE     0x24
#define L_UNIT_ID       0xF8
#define E_OBJECTS       0x10
#define E_CONDITIONS    0x14
#define E_ACTIONS       0x18
#define EVENT_SIZE      0x1C
#define OBJECT_SIZE     0x14    /* EventInstanceObject, the largest */

/* lost_levels.c, NEW_UNIQUE_ID: 6450 to 6467 are taken (uncut_forges.c).
 * The six cameras of kain2_fight have the IDs from CAMERA_ID. */
enum
{
    SOUL_ID = 6468, FLASH_ID, STAND_ID, BLAST_ID, HOST_ID, CAMERA_ID, SOUND_ID = CAMERA_ID + 6,
    SPOT_ID, SPOT_CAMERA_ID
};

/* nighta4 has its flash prop 54 over Raziel's marker and the last key of its
 * souls 339 over it */
#define FLASH_HEIGHT    54
#define SOUL_HEIGHT     339

#define VOICE_SHIFT     430     /* ELDMSC01 */
#define VOICE_CITADEL   397     /* ELDMSC04 */

/* --- script words (EVENT_ParseOpcode) --- */

#define OBJ(o)          1, (o)
#define ATTR(a)         2, (a)
#define END             5
#define SET             3, END
#define AND             4, END
#define IF              6, END
#define ENDIF           7
#define DO              8, END
#define DONE            9
#define NUM(n)          12, (n)
#define PLUS            13
#define GAME            28
#define PLAYER          29
#define SUBLIST         30
#define ANY             -1      /* in a pattern: one word of any value */

#define TIMER(n)            GAME, ATTR(ATTR_TIMER), (n), END
#define CAMERA(a)           GAME, ATTR(ATTR_CAMERA), ATTR(a)
#define CAMERA_PATH(o)      CAMERA(ATTR_SMOOTH), NUM(0), SET, CAMERA(ATTR_SPLINE0), OBJ(o), SET
#define CAMERA_TARGET(o)    CAMERA(ATTR_SPLINE1), OBJ(o), SET
#define CAMERA_START        CAMERA(ATTR_MODE), NUM(5), SET
#define CAMERA_ON_RAZIEL(o) CAMERA_PATH(o), CAMERA(ATTR_SETFOCUS), PLAYER, SET, CAMERA_START
#define SOUND(o, n, a)      OBJ(o), ATTR(ATTR_SOUND), (n), ATTR(a)
#define VARIABLE(o, v)      OBJ(o), ATTR(ATTR_VARIABLE), (v)
#define VOICE(n)            GAME, ATTR(ATTR_VOICEPLAY), NUM(n), SET
#define CALL(o)             OBJ(o), ATTR(ATTR_CALL), END
#define COUNT(w)            ((int)(sizeof(w) / sizeof((w)[0])))

/* The data words after an attribute (EVENT.c, MoveCodeStreamExtra), for the
 * attributes of the scripts that this file reads and writes. */
static int attr_data(int attr)
{
    switch (attr)
    {
    case ATTR_VARIABLE:
    case ATTR_TIMER:
    case ATTR_SOUND:
        return 1;
    case ATTR_SCREENWIPE:
    case ATTR_SHAKE:
    case ATTR_SET_VOLUME:
    case ATTR_SET_PITCH:
        return 2;
    case ATTR_BOX:
        return 3;
    case ATTR_PAD_SHOCK:
        return 4;
    }

    return 0;
}

/* the word after the token at `i`: one word, with its operand and data */
static int token_end(const short *w, int n, int i)
{
    int op = w[i++];

    if ((op == 1) || (op == 12) || (op == SUBLIST))
    {
        i++;
    }
    else if ((op == 2) && (i < n))
    {
        i += 1 + attr_data(w[i]);
    }

    return (i < n) ? i : n;
}

/* the word after the statement at `i`, or -1 for no statement */
static int statement_end(const short *w, int n, int i)
{
    int last = 0;

    if (i < 0)
    {
        return -1;
    }

    while ((i < n) && !last)
    {
        last = (w[i] == END);
        i = token_end(w, n, i);
    }

    return i;
}

/* the first statement at or after `from` that starts with `pattern`, or -1 */
static int find_statement(const short *w, int n, int from, const short *pattern, int length)
{
    int i, k;

    for (i = from; (i >= 0) && (i < n); i = statement_end(w, n, i))
    {
        for (k = 0; (k < length) && (i + k < n) && ((pattern[k] == ANY) || (pattern[k] == w[i + k])); k++)
        {
        }

        if (k == length)
        {
            return i;
        }
    }

    return -1;
}

/* --- events of a level image --- */

/* the words of a ScriptPCode: malloc'd, or NULL */
static short *script_words(Drm *d, long code, int *n)
{
    long data = ptr(d, code + 4);
    short *w;
    int i;

    *n = g16(d, code) & 0xFFFF;
    w = (short *)malloc((size_t)(*n + 1) * sizeof(short));    /* one more: copy_scene writes after a pattern */

    if ((code == 0) || (data == 0) || (w == NULL))
    {
        free(w);
        return NULL;
    }

    for (i = 0; i < *n; i++)
    {
        w[i] = (short)g16(d, data + i * 2);
    }

    return w;
}

static long find_event(Drm *d, int number)
{
    long list = ptr(d, L_EVENTS), n = (list != 0) ? g32(d, list) : 0, i;

    for (i = 0; i < n; i++)
    {
        long ev = ptr(d, list + 4 + i * 4);

        if ((ev != 0) && (g16(d, ev) == number))
        {
            return ev;
        }
    }

    return 0;
}

/* a new event with no objects and no actions */
static long add_event(Drm *d, int number)
{
    long list = ptr(d, L_EVENTS), n = g32(d, list), ev = append(d, EVENT_SIZE), events = append(d, 4 + (n + 1) * 4), i;

    if (d->bad || (list == 0))
    {
        d->bad = 1;
        return 0;
    }

    p16(d, ev, number);
    p32(d, events, n + 1);

    for (i = 0; i <= n; i++)
    {
        p32(d, events + 4 + i * 4, (i < n) ? ptr(d, list + 4 + i * 4) : ev);
        add_reloc(d, events + 4 + i * 4);
    }

    p32(d, L_EVENTS, events);

    return ev;
}

/* The index of an object in the event's list. A missing object joins the
 * list. An instance is known by its UniqueID, the others by their number. */
static int event_object(Drm *d, long ev, int type, int number, long unit, long id)
{
    long list = ptr(d, ev + E_OBJECTS), ob, newList;
    int n = g16(d, ev + 2), i;

    for (i = 0; i < n; i++)
    {
        ob = ptr(d, list + i * 4);

        if ((g16(d, ob) == type) && (g32(d, ob + 4) == unit) &&
            ((type == EVENT_ID_INSTANCE) ? (g32(d, ob + 8) == id) : (g16(d, ob + 2) == number)))
        {
            return i;
        }
    }

    ob = append(d, OBJECT_SIZE);
    newList = append(d, (long)(n + 1) * 4);

    if (d->bad)
    {
        return 0;
    }

    p16(d, ob, type);
    p16(d, ob + 2, number);
    p32(d, ob + 4, unit);
    p32(d, ob + 8, id);

    /* EVENT_UpdatePuzzlePointers moves each pointer of each list one time,
     * so events share no list */
    for (i = 0; i <= n; i++)
    {
        p32(d, newList + i * 4, (i < n) ? ptr(d, list + i * 4) : ob);
        add_reloc(d, newList + i * 4);
    }

    p32(d, ev + E_OBJECTS, newList);
    add_reloc(d, ev + E_OBJECTS);
    p16(d, ev + 2, n + 1);

    return n;
}

/* `n` words of `w` to `out`, where object `k` becomes object `index[k]`
 * (NULL: each object keeps its number) */
static void copy_words(short *out, const short *w, int n, const int *index)
{
    int i, k, next;

    for (i = 0; i < n; i = next)
    {
        next = token_end(w, n, i);

        for (k = i; k < next; k++)
        {
            out[k] = ((index != NULL) && (w[i] == 1) && (k == i + 1)) ? (short)index[w[k]] : w[k];
        }
    }
}

/* a new ScriptPCode of `w`, with its objects as copy_words has them */
static long new_script(Drm *d, const short *w, int n, const int *index)
{
    long code = append(d, 8), data = append(d, (long)n * 2);
    short *bound = (short *)malloc((size_t)(n + 1) * sizeof(short));
    int i;

    if (d->bad || (bound == NULL))
    {
        free(bound);
        d->bad = 1;
        return 0;
    }

    p16(d, code, n);
    p32(d, code + 4, data);
    add_reloc(d, code + 4);
    copy_words(bound, w, n, index);

    for (i = 0; i < n; i++)
    {
        p16(d, data + i * 2, bound[i]);
    }

    free(bound);

    return code;
}

/* one more action for the event, with its condition (NULL for none) */
static void add_action(Drm *d, long ev, const short *condition, int conditionWords, const short *action,
                       int actionWords, const int *index)
{
    int n = d->body[ev + 4], i;
    long field;

    for (field = E_CONDITIONS; (field <= E_ACTIONS) && !d->bad; field += 4)
    {
        long list = ptr(d, ev + field), newList = append(d, (long)(n + 1) * 4), code = 0;

        if (field == E_ACTIONS)
        {
            code = new_script(d, action, actionWords, index);
        }
        else if (condition != NULL)
        {
            code = new_script(d, condition, conditionWords, index);
        }

        for (i = 0; (i <= n) && !d->bad; i++)
        {
            long entry = (i == n) ? code : (list != 0) ? ptr(d, list + i * 4) : 0;

            if (entry != 0)
            {
                p32(d, newList + i * 4, entry);
                add_reloc(d, newList + i * 4);
            }
        }

        p32(d, ev + field, newList);
        add_reloc(d, ev + field);
    }

    d->body[ev + 4] = (unsigned char)(n + 1);
}

/* the intro `name` with number `num`, or 0 */
static long find_intro(Drm *d, const char *name, int num)
{
    long t = g32(d, 0), intros = ptr(d, t + 0x0C), count = g32(d, t + 0x08), i;

    for (i = 0; (i < count) && (i < d->size / INTRO_SIZE); i++)
    {
        long it = intros + i * INTRO_SIZE;

        if ((it > 0) && (it <= d->size - INTRO_SIZE) && (strncmp((const char *)d->body + it, name, 16) == 0) && (g32(d, it + 0x10) == num))
        {
            return it;
        }
    }

    return 0;
}

/* --- scenes from the disc --- */

/* the intro with the UniqueID `id`, or 0 */
static long intro_of(Drm *d, long id)
{
    long t = g32(d, 0), intros = ptr(d, t + 0x0C), count = g32(d, t + 0x08), i;

    for (i = 0; (i < count) && !d->bad; i++)
    {
        if (g32(d, intros + i * INTRO_SIZE + 0x14) == id)
        {
            return intros + i * INTRO_SIZE;
        }
    }

    return 0;
}

/* the sound marker of nighta4's reward scene (event -1), the one of its
 * ".SOUND[3] .START": its UniqueID, or 0 */
static long reward_marker(Drm *dumah)
{
    static const short first[] = { 1, ANY, ATTR(ATTR_SOUND), 3, ATTR(ATTR_START) };
    long ev = find_event(dumah, -1), marker = 0;
    int n = 0, statement;
    short *w = (ev != 0) ? script_words(dumah, ptr(dumah, ptr(dumah, ev + E_ACTIONS)), &n) : NULL;

    if ((w != NULL) && ((statement = find_statement(w, n, 0, first, COUNT(first))) >= 0))
    {
        marker = g32(dumah, ptr(dumah, ptr(dumah, ev + E_OBJECTS) + w[statement + 1] * 4) + 8);
    }

    free(w);

    return marker;
}

#define NO_PART         0x7FFF  /* in a script: an object that has no part here */

/* an object of a disc room's event, and the object here that takes its part */
typedef struct
{
    int type;                   /* EVENT_ID_* */
    const char *name;           /* the intro of an instance. NULL: the sound marker (reward_marker) */
    short num, object;          /* `num`: of the intro, or of another type of object */
    long unit;                  /* 0: the disc room itself */
} Part;

#define MAX_OBJECTS     64

/* 1 if each object of the script is one of the first `count` */
static int objects_fit(const short *w, int n, int count)
{
    int i;

    for (i = 0; i < n; i = token_end(w, n, i))
    {
        if ((w[i] == 1) && (i + 1 < n) && ((w[i + 1] < 0) || (w[i + 1] >= count)))
        {
            return 0;
        }
    }

    return 1;
}

/* The words of a script of the disc room's event `number`: malloc'd, or NULL.
 * The script is in the list at `field` (E_CONDITIONS or E_ACTIONS). The disc's
 * object that `part[k]` names becomes object `index[part[k].object]`. */
static short *disc_words(Drm *disc, int number, long field, int action, const Part *part, int parts, const int *index, int *n)
{
    long ev = find_event(disc, number), objects = ptr(disc, ev + E_OBJECTS), unit = g32(disc, L_UNIT_ID), marker = reward_marker(disc);
    int count = (ev != 0) ? g16(disc, ev + 2) : 0, map[MAX_OBJECTS], i, k;
    short *w, *out;

    if ((ev == 0) || (count > MAX_OBJECTS) || (action >= disc->body[ev + 4]) ||
        ((w = script_words(disc, ptr(disc, ptr(disc, ev + field) + action * 4), n)) == NULL))
    {
        return NULL;
    }

    for (i = 0; i < count; i++)
    {
        long ob = ptr(disc, objects + i * 4), id = g32(disc, ob + 8), it = intro_of(disc, id);

        map[i] = NO_PART;

        for (k = 0; k < parts; k++)
        {
            if ((g16(disc, ob) == part[k].type) && (g32(disc, ob + 4) == ((part[k].unit != 0) ? part[k].unit : unit)) &&
                ((part[k].name != NULL) ? ((it != 0) && (it == find_intro(disc, part[k].name, part[k].num))) :
                    (part[k].type == EVENT_ID_INSTANCE) ? (id == marker) : (g16(disc, ob + 2) == part[k].num)))
            {
                map[i] = index[part[k].object];
            }
        }
    }

    out = objects_fit(w, *n, count) ? (short *)malloc((size_t)*n * sizeof(*out)) : NULL;

    if (out != NULL)
    {
        copy_words(out, w, *n, map);
    }

    free(w);

    return out;
}

/* the scene joins the event: 1, or 0 if it is not as expected */
static int add_scene(Drm *d, long ev, const short *condition, int conditionWords, const short *w, int n)
{
    int i, whole = (w != NULL) && (n > 0);

    for (i = 0; whole && (i < conditionWords + n); i++)
    {
        whole = (((i < n) ? w[i] : condition[i - n]) != NO_PART);
    }

    if (whole)
    {
        add_action(d, ev, condition, conditionWords, w, n, NULL);
    }

    return whole;
}

/* A piece of a scene: words of this port, then a block of the disc's
 * statements, `first` to `last` (statement 0 is the DO). Each of the two has
 * the attribute that is beside it. A `last` of 0 is no block. */
typedef struct
{
    const short *own;
    int count;
    short first, firstAttr, last, lastAttr;
} Piece;

#define OWN(w)          (w), COUNT(w)
#define NO_OWN          NULL, 0

/* the word of statement `k` of a script (0 is its DO), or -1 */
static int statement_at(const short *w, int n, int k)
{
    int i = 0;

    while ((k-- > 0) && (i >= 0) && (i < n))
    {
        i = statement_end(w, n, i);
    }

    return ((i >= 0) && (i < n)) ? i : -1;
}

/* 1 if the statement at `i` (-1 for none) has the attribute */
static int statement_has(const short *w, int n, int i, int attr)
{
    int end = statement_end(w, n, i);

    for (; (i >= 0) && (i < end); i = token_end(w, n, i))
    {
        if ((w[i] == 2) && (i + 1 < end) && (w[i + 1] == attr))
        {
            return 1;
        }
    }

    return 0;
}

/* One more action for the event, with no condition: the pieces in their
 * order. No statement is in two blocks. `w` has the disc's words with the objects here, and `index` is for
 * the port's words, as in copy_words. 1, or 0 for a scene of the disc that is
 * not as expected. */
static int add_pieces(Drm *d, long ev, const short *w, int n, const Piece *piece, int pieces, const int *index)
{
    int size = n, out = 0, i, ok;
    short *scene;

    for (i = 0; i < pieces; i++)
    {
        size += piece[i].count;
    }

    scene = (short *)malloc((size_t)size * sizeof(*scene));
    ok = (w != NULL) && (scene != NULL);

    for (i = 0; (i < pieces) && ok; i++)
    {
        copy_words(scene + out, piece[i].own, piece[i].count, index);
        out += piece[i].count;

        if (piece[i].last != 0)
        {
            int from = statement_at(w, n, piece[i].first), last = statement_at(w, n, piece[i].last);

            ok = statement_has(w, n, from, piece[i].firstAttr) && statement_has(w, n, last, piece[i].lastAttr);

            if (ok)
            {
                last = statement_end(w, n, last);
                memcpy(scene + out, w + from, (size_t)(last - from) * sizeof(*scene));
                out += last - from;
            }
        }
    }

    ok = ok && add_scene(d, ev, NULL, 0, scene, out);
    free(scene);

    return ok;
}

/* the UniqueID of the intro `name` with number `num`, or 0 */
static long intro_id(Drm *d, const char *name, int num)
{
    long it = find_intro(d, name, num);

    return (it != 0) ? g32(d, it + 0x14) : 0;
}

/* --- chrono1: the meeting, the reward scene --- */

/* The meeting starts at "Eternity is relentless" (voice 477), as in the
 * April prototype. The cut removes retail's four Retreat lines (voices 393
 * to 215) with their camera cuts and timers. Raziel's pose and Kain's look
 * stay, because the later shots need them. */
static int cut_meeting(Drm *d, long ev)
{
    static const short first[] = { GAME, ATTR(ATTR_VOICEPLAY), NUM(393) };
    static const short pose[] = { PLAYER, ATTR(ATTR_ANIMATE), ATTR(ATTR_HOSTINSTANCE) };
    static const short camera[] = { GAME, ATTR(ATTR_CAMERA) };
    static const short look[] = { 1, ANY, ATTR(ATTR_LOOKAT) };
    static const short last[] = { GAME, ATTR(ATTR_VOICEPLAY), NUM(215) };
    static const short wait[] = { GAME, ATTR(ATTR_WAITFORVOICEDONE) };
    long code = ptr(d, ptr(d, ev + E_ACTIONS)), data = ptr(d, code + 4);
    int n, a, b, c, e, f, g, i, out = 0;
    short *w = (ev != 0) ? script_words(d, code, &n) : NULL;

    if (w == NULL)
    {
        return 0;
    }

    a = find_statement(w, n, 0, first, COUNT(first));
    b = find_statement(w, n, a, pose, COUNT(pose));
    c = find_statement(w, n, b, camera, COUNT(camera));
    e = find_statement(w, n, c, look, COUNT(look));
    f = statement_end(w, n, e);
    g = find_statement(w, n, f, last, COUNT(last));
    g = statement_end(w, n, find_statement(w, n, g, wait, COUNT(wait)));

    for (i = 0; (g >= 0) && (i < n); i++)
    {
        if ((i < a) || ((i >= b) && (i < c)) || ((i >= e) && (i < f)) || (i >= g))
        {
            p16(d, data + out++ * 2, w[i]);
        }
    }

    free(w);

    if (g < 0)
    {
        return 0;
    }

    p16(d, code, out);

    return 1;
}

/* an event's CALL of event `from` becomes a CALL of event `to`: 1, or 0 */
static int retarget_call(Drm *d, long ev, int from, int to)
{
    long list = ptr(d, ev + E_OBJECTS);
    int n = (ev != 0) ? g16(d, ev + 2) : 0, i;

    for (i = 0; i < n; i++)
    {
        long ob = ptr(d, list + i * 4);

        if ((g16(d, ob) == EVENT_ID_EVENT) && (g16(d, ob + 2) == from))
        {
            p16(d, ob + 2, to);
            return 1;
        }
    }

    return 0;
}

/* a point of a path: the frames to the next point, and the place from the path's base */
typedef struct
{
    short frames;
    short at[3];
} PathKey;

#define STILL(x, y, z)  { { 1, { x, y, z } }, { 0, { x, y, z } } }

/* Places are from marker#101. Event -4 plays Raziel's run there, so he stops
 * in the time portal's alcove: STAND, where the scene puts him. */
#define STAND           546, -1380
#define ORBIT_END       204     /* the frame of the last circle key */
#define DASH_END        254

/* The shape of nighta4's walsoul#1 (15 keys, 250 frames): out of the portal,
 * two circles over the room's shaft, then 50 frames to Raziel. */
static const PathKey soul_path[] =
{
    { 25, { -664, -2380, 548 } }, { 25, { 1556, -1581, 800 } },
    { 14, { 2069, -890, 1400 } }, { 14, { 2365, 478, 1445 } }, { 14, { 3698, 906, 1490 } },
    { 14, { 4735, -34, 1535 } }, { 14, { 4440, -1402, 1580 } }, { 14, { 3107, -1831, 1625 } },
    { 14, { 2069, -890, 1670 } }, { 14, { 2365, 478, 1715 } }, { 14, { 3698, 906, 1760 } },
    { 14, { 4735, -34, 1805 } }, { 14, { 4440, -1402, 1850 } }, { 50, { 3107, -1831, 1895 } },
    { 0, { STAND, SOUL_HEIGHT } }
};

/* The cameras, made for this room in the proportions of nighta4's. The
 * first three look at the soul or at Raziel (SETFOCUS). The door pair is
 * from marker#1, inside the entrance. */
static const PathKey orbit_camera[] = STILL(5694, 905, 2500);                               /* campath#36 */
static const PathKey dash_camera[] = { { 150, { 4072, 68, 1300 } }, { 0, { 1738, -839, 600 } } };  /* campath#38 */
static const PathKey pan_camera[] =                                                         /* campath#40 */
{
    { 200, { 2403, 687, 700 } }, { 200, { 2831, -646, 700 } }, { 0, { 3259, -1979, 700 } }
};
static const PathKey front_camera[] = { { 120, { 1913, -731, 1000 } }, { 0, { 1784, -982, 900 } } };  /* campath#42 */
static const PathKey door_camera[] = STILL(-1015, -391, 551);
static const PathKey door_target[] = STILL(1854, 521, 751);

/* the objects of the reward scene */
enum
{
    PORTAL, PORTAL_CAMERA, PORTAL_TARGET, SOUL, STAND_MARKER, BLAST, HOST, SOUNDS, FLASH,
    ORBIT_CAMERA, DASH_CAMERA, PAN_CAMERA, FRONT_CAMERA, DOOR_CAMERA, DOOR_TARGET, DOOR_SOUND,
    DOOR_A, DOOR_B, DOOR_GROUP, BRIEFING, ARIEL, REWARD_OBJECTS
};

/* the objects of nighta4's scene. It has four souls, and the last one's part
 * is the soul here. */
static const Part dumah_parts[] =
{
    { EVENT_ID_INSTANCE, "walsoul", 4, SOUL, 0 }, { EVENT_ID_INSTANCE, "comblst", 1, BLAST, 0 },
    { EVENT_ID_INSTANCE, "comblst", 2, FLASH, 0 }, { EVENT_ID_INSTANCE, "boshost", 0, HOST, 0 },
    { EVENT_ID_INSTANCE, "campath", 36, ORBIT_CAMERA, 0 }, { EVENT_ID_INSTANCE, "campath", 38, DASH_CAMERA, 0 },
    { EVENT_ID_INSTANCE, NULL, 0, SOUNDS, 0 }
};

/* the time portal's terrain group is a wall that the level does not draw */
static const short reward_portal[] =
{
    DO,
    OBJ(PORTAL), ATTR(ATTR_NOCOLLIDE), NUM(0), SET,
    PLAYER, ATTR(ATTR_SETPOSITION), OBJ(STAND_MARKER), ATTR(ATTR_POSITION), SET,
    CAMERA_PATH(PORTAL_CAMERA), CAMERA_TARGET(PORTAL_TARGET), CAMERA_START
};

static const short reward_circles[] =
{
    OBJ(SOUL), ATTR(ATTR_SPLINE), ATTR(ATTR_FRAME), NUM(0), SET,
    OBJ(SOUL), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(ORBIT_END), SET
};

/* Raziel turns to the circles */
static const short reward_turn[] = { TIMER(40), PLAYER, ATTR(ATTR_SETROTATION), OBJ(STAND_MARKER), ATTR(ATTR_ROTATION), SET };
static const short reward_watch[] = { CAMERA(ATTR_SETFOCUS), OBJ(SOUL), SET };
static const short reward_wait[] = { TIMER(ORBIT_END - 80) };
static const short reward_dash[] = { OBJ(SOUL), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(DASH_END), SET };
static const short reward_raziel[] = { CAMERA(ATTR_SETFOCUS), PLAYER, SET };

/* the Elder God, and the last two shots of Raziel */
static const short reward_voice[] =
{
    VOICE(VOICE_SHIFT),
    TIMER(100),
    CAMERA_ON_RAZIEL(PAN_CAMERA),
    GAME, ATTR(ATTR_WAITFORVOICEDONE), END,
    CAMERA_ON_RAZIEL(FRONT_CAMERA)
};

/* the door opens. The Elder God's and Ariel's counters go up, as in the scene
 * of each boss. */
static const short reward_door[] =
{
    TIMER(84),
    CAMERA_PATH(DOOR_CAMERA), CAMERA_TARGET(DOOR_TARGET), CAMERA_START,
    TIMER(50),
    OBJ(DOOR_GROUP), ATTR(ATTR_NOCOLLIDE), NUM(1), SET,
    SOUND(DOOR_SOUND, 1, ATTR_START), END,
    SOUND(DOOR_SOUND, 0, ATTR_START), END,
    OBJ(DOOR_A), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(85), SET,
    OBJ(DOOR_B), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(85), SET,
    TIMER(100),
    PLAYER, ATTR(ATTR_ENABLEABILITY), NUM(6), SET,
    VARIABLE(BRIEFING, 1), NUM(1), SET,
    VARIABLE(BRIEFING, 0), VARIABLE(BRIEFING, 0), NUM(1), PLUS, SET,
    VARIABLE(ARIEL, 2), VARIABLE(ARIEL, 2), NUM(1), PLUS, SET,
    CAMERA(ATTR_SMOOTH), NUM(0), SET,
    CAMERA(ATTR_RESTOREMODE), END,
    TIMER(10),
    GAME, ATTR(ATTR_SCREENWIPE), 11, 15, END,
    PLAYER, ATTR(ATTR_STOPLOOKAT), END,
    PLAYER, ATTR(ATTR_STARTCONTROL), END,
    DONE
};

/* a new intro of `name` at `at` */
static void put_intro(Drm *d, long it, const char *name, int num, long id, const short at[3])
{
    int i;

    strncpy((char *)d->body + it, name, 15);
    p32(d, it + 0x10, num);
    p32(d, it + 0x14, id);

    for (i = 0; i < 3; i++)
    {
        p16(d, it + 0x20 + i * 2, at[i]);
    }
}

/* A new intro of `name` with a path of `count` keys from `base`: a
 * MultiSpline with a positional Spline of SplineKeys. A key's tangents are
 * those of a Catmull-Rom curve, each for one segment (_SplineS2Pos). */
static void put_path(Drm *d, long it, const char *name, int num, long id, const short base[3], const PathKey *key, int count)
{
    long multi = append(d, 0x50), spline = append(d, 8), keys = append(d, (long)count * 0x20);
    short at[3];
    int i, a;

    if (d->bad)
    {
        return;
    }

    for (a = 0; a < 3; a++)
    {
        at[a] = (short)(base[a] + key[0].at[a]);
    }

    put_intro(d, it, name, num, id, at);
    p32(d, it + 0x38, multi);
    add_reloc(d, it + 0x38);
    p32(d, multi, spline);
    add_reloc(d, multi);
    p32(d, spline, keys);
    add_reloc(d, spline);
    p16(d, spline + 4, count);
    d->body[spline + 7] = 1;        /* the flags of each spline on the disc */

    for (i = 0; i < count; i++)
    {
        const PathKey *before = &key[(i > 0) ? i - 1 : 0], *after = &key[(i < count - 1) ? i + 1 : i];
        long k = keys + i * 0x20, in = (i > 0) ? before->frames : 0, span = in + key[i].frames;

        p16(d, k, key[i].frames);

        for (a = 0; a < 3; a++)
        {
            long step = after->at[a] - before->at[a];

            p16(d, k + 2 + a * 2, base[a] + key[i].at[a]);
            p32(d, k + 0x08 + a * 4, step * key[i].frames / span);
            p32(d, k + 0x14 + a * 4, step * in / span);
        }
    }
}
/* the reward scene, with the blocks of nighta4's event -1 */
static const Piece reward[] =
{
    /* a soul leaves */
    { OWN(reward_portal), 145, ATTR_PAD_SHOCK, 149, ATTR_STARTEFFECT },
    { OWN(reward_circles), 151, ATTR_SOUND, 152, ATTR_SOUND },
    /* the wide shot of the circles */
    { OWN(reward_turn), 182, ATTR_SMOOTH, 183, ATTR_SPLINE0 },
    { OWN(reward_watch), 185, ATTR_MODE, 188, ATTR_SOUND },
    /* the dash, and Raziel opens his arms */
    { OWN(reward_wait), 190, ATTR_STARTEFFECT, 195, ATTR_STARTEFFECT },
    { OWN(reward_dash), 200, ATTR_HOSTINSTANCE, 206, ATTR_SPLINE0 },
    { OWN(reward_raziel), 208, ATTR_MODE, 214, ATTR_TIMER },
    /* the soul arrives, the flash, and Raziel takes the power */
    { NO_OWN, 218, ATTR_HIDE, 239, ATTR_TIMER },
    { OWN(reward_voice), 243, ATTR_ANIMATION, 252, ATTR_PLAYLOOP },
    { OWN(reward_door), 0, 0, 0, 0 }
};

/* the number of the event's terrain group of `unit`, or -1 */
static int event_group(Drm *d, long ev, long unit)
{
    long list = ptr(d, ev + E_OBJECTS);
    int n = (ev != 0) ? g16(d, ev + 2) : 0, i;

    for (i = 0; i < n; i++)
    {
        long ob = ptr(d, list + i * 4);

        if ((g16(d, ob) == EVENT_ID_TGROUP) && (g32(d, ob + 4) == unit))
        {
            return g16(d, ob + 2);
        }
    }

    return -1;
}

/* the event's sound marker of `unit` (an instance object with no intro), or 0 */
static long event_sound(Drm *d, long ev, long unit)
{
    long list = ptr(d, ev + E_OBJECTS);
    int n = (ev != 0) ? g16(d, ev + 2) : 0, i;

    for (i = 0; i < n; i++)
    {
        long ob = ptr(d, list + i * 4), id = g32(d, ob + 8);

        if ((g16(d, ob) == EVENT_ID_INSTANCE) && (g32(d, ob + 4) == unit) && (intro_of(d, id) == 0))
        {
            return id;
        }
    }

    return 0;
}

/* --- chrono1: the sounds of the reward scene --- */

/* a unit's sounds: the .snf (the sfx IDs) and the .smf (their waves) */
typedef struct
{
    unsigned char *snf, *smf;
    long snfSize, smfSize;
} Bank;

#define SNF_COUNT       0x0A    /* AadDynSfxSnfFileHdr.numSfxInFile */
#define SNF_IDS         0x14
#define SMF_COUNT       0x08
#define SMF_RECORDS     0x10
#define SMF_WAVE_SIZE   0x14    /* AadDynSfxAttr.waveSize */
#define SMF_RECORD      0x18    /* AadDynSfxAttr, then the wave */

static long word(const unsigned char *p)
{
    return p[0] | (p[1] << 8);
}

static int bank_has(const Bank *bank, int id)
{
    long n = (bank->snfSize >= SNF_IDS) ? word(bank->snf + SNF_COUNT) : 0, i;

    for (i = 0; (i < n) && (SNF_IDS + i * 2 + 2 <= bank->snfSize); i++)
    {
        if (word(bank->snf + SNF_IDS + i * 2) == id)
        {
            return 1;
        }
    }

    return 0;
}

/* sfx `id` of `from` joins `to`: 1, or 0 */
static int bank_add(Bank *to, const Bank *from, int id)
{
    long n = (from->smfSize >= SMF_RECORDS) ? word(from->smf + SMF_COUNT) : 0, at = SMF_RECORDS, size = 0, i;
    unsigned long wave;
    long ids = (to->snfSize >= SNF_IDS) ? word(to->snf + SNF_COUNT) : -1, snfSize = (SNF_IDS + (ids + 2) * 2 + 3) & ~3L;
    unsigned char *snf, *smf;

    for (i = 0; i < n; i++, at += size)
    {
        if (at + SMF_RECORD > from->smfSize)
        {
            return 0;
        }

        wave = (unsigned long)word(from->smf + at + SMF_WAVE_SIZE) | ((unsigned long)word(from->smf + at + SMF_WAVE_SIZE + 2) << 16);

        if (wave > (unsigned long)(from->smfSize - at - SMF_RECORD))
        {
            return 0;
        }

        size = SMF_RECORD + (long)wave;

        if (word(from->smf + at) == id)
        {
            break;
        }
    }

    if ((i == n) || (ids < 0) || (to->smfSize < SMF_RECORDS) ||
        (SNF_IDS + ids * 2 > to->snfSize))
    {
        return 0;
    }

    /* the file ends with one zero ID */
    if ((snf = (unsigned char *)realloc(to->snf, (size_t)snfSize)) == NULL)
    {
        return 0;
    }

    to->snf = snf;
    memset(snf + SNF_IDS + ids * 2, 0, (size_t)(snfSize - SNF_IDS - ids * 2));
    snf[SNF_IDS + ids * 2] = (unsigned char)id;
    snf[SNF_IDS + ids * 2 + 1] = (unsigned char)(id >> 8);
    snf[SNF_COUNT] = (unsigned char)(ids + 1);
    snf[SNF_COUNT + 1] = (unsigned char)((ids + 1) >> 8);
    to->snfSize = snfSize;

    if ((smf = (unsigned char *)realloc(to->smf, (size_t)(to->smfSize + size))) == NULL)
    {
        return 0;
    }

    to->smf = smf;
    memcpy(smf + to->smfSize, from->smf + at, (size_t)size);
    to->smfSize += size;
    n = word(smf + SMF_COUNT) + 1;
    smf[SMF_COUNT] = (unsigned char)n;
    smf[SMF_COUNT + 1] = (unsigned char)(n >> 8);

    return 1;
}

/* The sound marker of nighta4's reward scene joins `d` at `at`, and `bank`
 * gets its sfx that only nighta4's bank has: 1, or 0. A script waits for a
 * sound that is not loaded (EVENT.c, WaitingToLoadSFX). */
static int add_sounds(Drm *d, const short at[3], Drm *dumah, Bank *bank, const Bank *dumahBank)
{
    long marker = reward_marker(dumah), markers = ptr(dumah, L_SOUNDS + 4), from = 0, end, i, to, list;
    long count = g32(d, L_SOUNDS), old = ptr(d, L_SOUNDS + 4);
    int sounds;

    for (i = 0; (marker != 0) && (i < g32(dumah, L_SOUNDS)); i++)
    {
        if (g32(dumah, markers + i * SFXMKR_SIZE + 4) == marker)
        {
            from = ptr(dumah, markers + i * SFXMKR_SIZE);
            break;
        }
    }

    /* the marker's sound data (SOUND.c): 0xBE 0xEF, the count, then per
     * sound a header of 18 bytes (type 0) or 14, and its sfx IDs */
    if ((from <= 0) || (from + 4 > dumah->size) || (dumah->body[from] != 0xBE) || (dumah->body[from + 1] != 0xEF) ||
        (dumahBank->snfSize < SNF_IDS) || (count < 0) ||
        ((count > 0) && ((old <= 0) || (count > (d->size - old) / SFXMKR_SIZE))))
    {
        return 0;
    }

    sounds = dumah->body[from + 2];

    for (end = from + 4; sounds > 0; sounds--)
    {
        long ids;

        if (end + 2 > dumah->size)
        {
            return 0;
        }

        ids = end + ((dumah->body[end] == 0) ? 18 : 14);

        if ((end = ids + dumah->body[end + 1] * 2) > dumah->size)
        {
            return 0;
        }

        for (; ids < end; ids += 2)
        {
            int id = (int)word(dumah->body + ids);

            if (!bank_has(bank, id) && bank_has(dumahBank, id) && !bank_add(bank, dumahBank, id))
            {
                return 0;
            }
        }
    }

    to = append(d, end - from);
    list = append(d, (count + 1) * SFXMKR_SIZE);

    if (d->bad)
    {
        return 0;
    }

    memcpy(d->body + to, dumah->body + from, (size_t)(end - from));
    memcpy(d->body + list, d->body + old, (size_t)(count * SFXMKR_SIZE));

    for (i = 0; i < count; i++)
    {
        if (ptr(d, old + i * SFXMKR_SIZE) != 0)
        {
            add_reloc(d, list + i * SFXMKR_SIZE);
        }
    }

    i = list + count * SFXMKR_SIZE;
    p32(d, i, to);
    add_reloc(d, i);
    p32(d, i + 4, SOUND_ID);
    p16(d, i + 0x14, at[0]);
    p16(d, i + 0x16, at[1]);
    p16(d, i + 0x18, at[2]);
    p32(d, L_SOUNDS, count + 1);
    p32(d, L_SOUNDS + 4, list);
    add_reloc(d, L_SOUNDS + 4);

    return !d->bad;
}

/* --- chrono1: the reward scene's intros and its event --- */

static int kain2_fight(Drm *d, Drm *door, Drm *dumah, Bank *bank, const Bank *dumahBank)
{
    static const struct
    {
        int slot, num, base;        /* base 1: marker#1, inside the entrance */
        const PathKey *key;
        int count;
    } camera[] =
    {
        { ORBIT_CAMERA, 210, 0, orbit_camera, COUNT(orbit_camera) }, { DASH_CAMERA, 211, 0, dash_camera, COUNT(dash_camera) },
        { PAN_CAMERA, 212, 0, pan_camera, COUNT(pan_camera) }, { FRONT_CAMERA, 213, 0, front_camera, COUNT(front_camera) },
        { DOOR_CAMERA, 214, 1, door_camera, COUNT(door_camera) }, { DOOR_TARGET, 215, 1, door_target, COUNT(door_target) }
    };
    static const int prop[] = { SOUL, FLASH, STAND_MARKER, BLAST, HOST };  /* SOUL_ID to HOST_ID */
    static const short stand[3] = { STAND, 0 }, flash[3] = { STAND, FLASH_HEIGHT }, blast[3] = { 3402, -462, 1650 };
    long unit = hash_unit(FIGHT_UNIT), doorUnit = hash_unit(DOOR_UNIT), ev, intros, count, it, id;
    long portalCamera = intro_id(d, "campath", 17), portalTarget = intro_id(d, "campath", 35);
    long raziel = find_intro(d, "marker", 101), entrance = find_intro(d, "marker", 1), doorEvent = find_event(door, 1);
    long sound = event_sound(door, doorEvent, doorUnit), doorA = intro_id(door, "nodoora", 0), doorB = intro_id(door, "nodoorb", 0);
    /* event -4 (Kain's exit) opens the time portal, chrono18's event 1 the door */
    int portal = event_group(d, find_event(d, -4), unit), group = event_group(door, doorEvent, doorUnit);
    int index[REWARD_OBJECTS], i, k, n = 0, added;
    short base[2][3], at[3][3], *w;

    if ((g32(d, L_UNIT_ID) != unit) || (g32(door, L_UNIT_ID) != doorUnit) || (find_event(d, -7) != 0) ||
        (portalCamera == 0) || (portalTarget == 0) || (raziel == 0) || (entrance == 0) || (portal < 0) || (group < 0) ||
        (sound == 0) || (doorA == 0) || (doorB == 0))
    {
        return 0;
    }

    /* Event -5 is the retail ending. It stays in the file and nothing calls
     * it. Event -4 and the debug key of event 4 call the reward scene. */
    if (!retarget_call(d, find_event(d, -4), -5, -7) || !retarget_call(d, find_event(d, 4), -5, -7) ||
        !cut_meeting(d, find_event(d, -1)))
    {
        return 0;
    }

    for (i = 0; i < 3; i++)
    {
        base[0][i] = (short)g16(d, raziel + 0x20 + i * 2);
        base[1][i] = (short)g16(d, entrance + 0x20 + i * 2);
        at[0][i] = (short)(base[0][i] + stand[i]);
        at[1][i] = (short)(base[0][i] + flash[i]);
        at[2][i] = (short)(base[0][i] + blast[i]);
    }

    if (!add_sounds(d, at[0], dumah, bank, dumahBank))
    {
        return 0;
    }

    count = g32(d, g32(d, 0) + 0x08);
    intros = grow_intros(d, COUNT(prop) + COUNT(camera));
    add_object_name(d, "walsoul");
    add_object_name(d, "boshost");
    ev = add_event(d, -7);

    if (d->bad)
    {
        return 0;
    }

    /* The soul is hidden (0x80), as each walsoul of the disc. chrono1's
     * comblst is high over the room, so the scene has nighta4's two. */
    it = intros + count * INTRO_SIZE;
    put_path(d, it, "walsoul", 1, SOUL_ID, base[0], soul_path, COUNT(soul_path));
    p32(d, it + 0x2C, 0x80);
    put_intro(d, it += INTRO_SIZE, "comblst", 2, FLASH_ID, at[1]);
    put_intro(d, it += INTRO_SIZE, "marker", 102, STAND_ID, at[0]);
    p16(d, it + 0x1C, 1227);
    put_intro(d, it += INTRO_SIZE, "comblst", 3, BLAST_ID, at[2]);
    put_intro(d, it += INTRO_SIZE, "boshost", 0, HOST_ID, base[0]);

    for (k = 0; k < COUNT(camera); k++)
    {
        put_path(d, it += INTRO_SIZE, "campath", camera[k].num, CAMERA_ID + k, base[camera[k].base], camera[k].key, camera[k].count);
        p32(d, it + 0x2C, 0x10000);     /* as each campath of the disc */
        index[camera[k].slot] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, CAMERA_ID + k);
    }

    index[PORTAL_CAMERA] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, portalCamera);
    index[PORTAL_TARGET] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, portalTarget);
    index[PORTAL] = event_object(d, ev, EVENT_ID_TGROUP, portal, unit, 0);

    for (id = SOUL_ID; id <= HOST_ID; id++)
    {
        index[prop[id - SOUL_ID]] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, id);
    }

    index[SOUNDS] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, SOUND_ID);
    index[DOOR_SOUND] = event_object(d, ev, EVENT_ID_INSTANCE, 0, doorUnit, sound);
    index[DOOR_A] = event_object(d, ev, EVENT_ID_INSTANCE, 0, doorUnit, doorA);
    index[DOOR_B] = event_object(d, ev, EVENT_ID_INSTANCE, 0, doorUnit, doorB);
    index[DOOR_GROUP] = event_object(d, ev, EVENT_ID_TGROUP, group, doorUnit, 0);
    index[BRIEFING] = event_object(d, ev, EVENT_ID_EVENT, 2, hash_unit(ELDER_UNIT), 0);
    index[ARIEL] = event_object(d, ev, EVENT_ID_EVENT, 3, hash_unit(ARIEL_UNIT), 0);
    w = disc_words(dumah, -1, E_ACTIONS, 0, dumah_parts, COUNT(dumah_parts), index, &n);
    added = add_pieces(d, ev, w, n, reward, COUNT(reward), index);
    free(w);

    return added && !d->bad;
}

/* --- chrono18: the citadel line, as a scene in the corridor --- */

enum { DOOR_EVENT, FIGHT_EVENT, SPOT, CITADEL_SCENE };
enum { SCENE_SPOT, SCENE_CAMERA, SCENE_TARGET };

/* the camera and its target from raziel#0, where the corridor is highest */
static const PathKey citadel_camera[] = STILL(747, 1454, 908);
static const PathKey citadel_target[] = STILL(0, 0, 352);

/* Event 4's variable 3 of chrono1 is 2 after the fight (event -4). No script
 * of the disc uses variable 0 of chrono18's event 1. */
static const short citadel_if[] =
{
    IF, VARIABLE(FIGHT_EVENT, 3), NUM(2), AND, VARIABLE(DOOR_EVENT, 0), NUM(0), AND,
    OBJ(SPOT), ATTR(ATTR_POSITION), ATTR(ATTR_BOX), 900, 900, 600, PLAYER, ATTR(ATTR_POSITION), AND, ENDIF
};

static const short citadel_do[] = { DO, TIMER(1), CALL(CITADEL_SCENE), VARIABLE(DOOR_EVENT, 0), NUM(1), SET, DONE };

/* the hint of the Elder God in under1 (event -16) has the form of the scene */
static const Part hint_parts[] =
{
    { EVENT_ID_INSTANCE, "marker", 15, SCENE_SPOT, 0 }, { EVENT_ID_INSTANCE, "campath", 41, SCENE_CAMERA, 0 },
    { EVENT_ID_INSTANCE, "campath", 42, SCENE_TARGET, 0 }
};

static const short citadel_start[] = { DO }, citadel_end[] = { DONE };
static const short citadel_voice[] = { VOICE(VOICE_CITADEL), GAME, ATTR(ATTR_WAITFORVOICEDONE), END };

static const Piece citadel_scene[] =
{
    { OWN(citadel_start), 1, ATTR_STOPCONTROL, 10, ATTR_MODE },
    { OWN(citadel_voice), 22, ATTR_TIMER, 27, ATTR_STARTCONTROL },
    { OWN(citadel_end), 0, 0, 0, 0 }
};

static int kain2_door(Drm *d, Drm *elder)
{
    long unit = hash_unit(DOOR_UNIT), ev = find_event(d, 1), start = find_intro(d, "raziel", 0), count, it, scene;
    int index[4], i, n = 0, added;
    short base[3], *w;

    if ((ev == 0) || (start == 0) || (g32(d, L_UNIT_ID) != unit) || (find_event(d, -1) != 0))
    {
        return 0;
    }

    for (i = 0; i < 3; i++)
    {
        base[i] = (short)g16(d, start + 0x20 + i * 2);
    }

    count = g32(d, g32(d, 0) + 0x08);
    it = grow_intros(d, 3) + count * INTRO_SIZE;
    scene = add_event(d, -1);

    if (d->bad)
    {
        return 0;
    }

    /* Raziel looks along the corridor, to the camera */
    put_intro(d, it, "marker", 3, SPOT_ID, base);
    p16(d, it + 0x1C, 1739);
    put_path(d, it += INTRO_SIZE, "campath", 1, SPOT_CAMERA_ID, base, citadel_camera, COUNT(citadel_camera));
    p32(d, it + 0x2C, 0x10000);
    put_path(d, it += INTRO_SIZE, "campath", 2, SPOT_CAMERA_ID + 1, base, citadel_target, COUNT(citadel_target));
    p32(d, it + 0x2C, 0x10000);

    for (i = 0; i < 3; i++)
    {
        index[SCENE_SPOT + i] = event_object(d, scene, EVENT_ID_INSTANCE, 0, unit, SPOT_ID + i);
    }

    w = disc_words(elder, -16, E_ACTIONS, 0, hint_parts, COUNT(hint_parts), index, &n);
    added = add_pieces(d, scene, w, n, citadel_scene, COUNT(citadel_scene), index);
    free(w);

    index[DOOR_EVENT] = event_object(d, ev, EVENT_ID_EVENT, 1, unit, 0);
    index[FIGHT_EVENT] = event_object(d, ev, EVENT_ID_EVENT, 4, hash_unit(FIGHT_UNIT), 0);
    index[SPOT] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, SPOT_ID);
    index[CITADEL_SCENE] = event_object(d, ev, EVENT_ID_EVENT, -1, unit, 0);
    add_action(d, ev, citadel_if, COUNT(citadel_if), citadel_do, COUNT(citadel_do), index);

    return added && !d->bad;
}

/* --- under1: the Elder God's briefing and hint for count 6 --- */

/* a copy of the scene `from` as event `number`, with the citadel line as its
 * voice: 1, or 0 */
static int copy_scene(Drm *d, int from, int number)
{
    static const short voice[] = { GAME, ATTR(ATTR_VOICEPLAY), 12 };
    long source = find_event(d, from), list = ptr(d, source + E_OBJECTS), unit = g32(d, L_UNIT_ID), ev;
    int count = (source != 0) ? g16(d, source + 2) : 0, n = 0, at, i, ok = 0;
    int *index = (int *)malloc((size_t)(count + 1) * sizeof(int));
    short *w = NULL;

    if ((source != 0) && (index != NULL) && (d->body[source + 4] == 1) && (find_event(d, number) == 0) &&
        ((w = script_words(d, ptr(d, ptr(d, source + E_ACTIONS)), &n)) != NULL) &&
        objects_fit(w, n, count) && ((at = find_statement(w, n, 0, voice, COUNT(voice))) >= 0))
    {
        w[at + COUNT(voice)] = VOICE_CITADEL;
        ev = add_event(d, number);
        ok = 1;

        for (i = 0; (i < count) && !d->bad; i++)
        {
            long ob = ptr(d, list + i * 4);

            ok &= (g16(d, ob) == EVENT_ID_INSTANCE) && (g32(d, ob + 4) == unit);
            index[i] = event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, g32(d, ob + 8));
        }

        add_action(d, ev, NULL, 0, w, n, index);
    }

    free(index);
    free(w);

    return ok && !d->bad;
}

/* One more action for event 2 (`ev`), which has the counters: the one that
 * calls the scene `from` at count 5, for the scene `to` at count 6. 1, or 0. */
static int next_count(Drm *d, long ev, int from, int to)
{
    static const short count[] = { VARIABLE(ANY, 0), NUM(5) };
    long unit = g32(d, L_UNIT_ID);
    const short call[] = { CALL(event_object(d, ev, EVENT_ID_EVENT, from, unit, 0)) };
    int scene = event_object(d, ev, EVENT_ID_EVENT, to, unit, 0), actions = d->body[ev + 4], i, n = 0, m = 0, at, k, ok = 0;

    for (i = 0; (i < actions) && !ok; i++)
    {
        long condition = ptr(d, ptr(d, ev + E_CONDITIONS) + i * 4), action = ptr(d, ptr(d, ev + E_ACTIONS) + i * 4);
        short *w = (condition != 0) ? script_words(d, condition, &n) : NULL;
        short *body = ((w != NULL) && (action != 0)) ? script_words(d, action, &m) : NULL;

        if ((body != NULL) && ((at = find_statement(body, m, 0, call, COUNT(call))) >= 0) &&
            ((k = find_statement(w, n, 0, count, COUNT(count))) >= 0))
        {
            body[at + 1] = (short)scene;
            w[k + COUNT(count) - 1] = 6;
            add_action(d, ev, w, n, body, m, NULL);
            ok = 1;
        }

        free(body);
        free(w);
    }

    return ok && !d->bad;
}

static int kain2_elder(Drm *d)
{
    long ev = find_event(d, 2);

    /* events -7 and -16 are the briefing and the hint of count 5 */
    return (ev != 0) && (g32(d, L_UNIT_ID) == hash_unit(ELDER_UNIT)) && copy_scene(d, -7, -17) && copy_scene(d, -16, -18) &&
        next_count(d, ev, -7, -17) && next_count(d, ev, -16, -18);
}

/* --- all of it --- */

int uncut_kain2(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize)
{
    enum { FIGHT, DOOR, ELDER, DUMAH, LEVELS, SNF = LEVELS, SMF, DUMAH_SNF, DUMAH_SMF, FILES };
    static const char *const path[FILES] =
    {
        UNCUT_KAIN2_CHRONO1, UNCUT_KAIN2_CHRONO18, UNCUT_KAIN2_UNDER1, UNCUT_KAIN2_NIGHTA4,
        UNCUT_KAIN2_CHRONO1_SNF, UNCUT_KAIN2_CHRONO1_SMF, UNCUT_KAIN2_NIGHTA4_SNF, UNCUT_KAIN2_NIGHTA4_SMF
    };
    unsigned char *in[FILES], *out[DUMAH] = { NULL, NULL, NULL };
    long size[FILES], outSize[DUMAH];
    Drm d[LEVELS];
    Bank bank, dumah;
    int ok = 0, i;

    memset(d, 0, sizeof(d));
    memset(in, 0, sizeof(in));

    for (i = 0; i < FILES; i++)
    {
        size[i] = 0;
        in[i] = read(ctx, path[i], &size[i]);

        if ((in[i] == NULL) || ((i < LEVELS) && !drm_load(&d[i], in[i], size[i])))
        {
            snprintf(report, reportSize, "%s isn't on the disc as expected", path[i]);
            goto done;
        }
    }

    bank.snf = in[SNF];
    bank.snfSize = size[SNF];
    bank.smf = in[SMF];
    bank.smfSize = size[SMF];
    dumah.snf = in[DUMAH_SNF];
    dumah.snfSize = size[DUMAH_SNF];
    dumah.smf = in[DUMAH_SMF];
    dumah.smfSize = size[DUMAH_SMF];

    /* the first two read chrono18 and under1 as the disc has them */
    ok = kain2_fight(&d[FIGHT], &d[DOOR], &d[DUMAH], &bank, &dumah) && kain2_door(&d[DOOR], &d[ELDER]) && kain2_elder(&d[ELDER]);
    in[SNF] = bank.snf;
    in[SMF] = bank.smf;

    if (!ok)
    {
        snprintf(report, reportSize, "the scripts or sounds of chrono1, chrono18, under1 or nighta4 aren't as expected");
        goto done;
    }

    for (i = 0; i < DUMAH; i++)
    {
        if ((out[i] = drm_save(&d[i], &outSize[i])) == NULL)
        {
            snprintf(report, reportSize, "no memory");
            ok = 0;
            goto done;
        }
    }

    for (i = 0; i < DUMAH; i++)
    {
        add(ctx, path[i], out[i], outSize[i]);
    }

    add(ctx, path[SNF], bank.snf, bank.snfSize);
    add(ctx, path[SMF], bank.smf, bank.smfSize);
    snprintf(report, reportSize, "the Shift at Will scene as chrono1's event -7 with its sounds, the citadel scene in chrono18, the line in under1");

done:
    for (i = 0; i < FILES; i++)
    {
        if (i < LEVELS)
        {
            drm_free(&d[i]);
        }

        free(in[i]);

        if (i < DUMAH)
        {
            free(out[i]);
        }
    }

    return ok;
}
