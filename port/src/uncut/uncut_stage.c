/*
 * -uncut: helpers for a builder that writes a long scene. A list of keys becomes the paths of a camera, and a Stage
 * collects the words of each step until the scene is complete. The game's script code runs it (EVENT.c), and SPLINE.c
 * reads the paths.
 *
 * Called from the builders of these scenes:
 *
 *  - The third Kain fight (uncut_kain3_*.c), and the Reaver's door (uncut_reaver_door.c, uncut_retreat_seal.c).
 *  - The Pinnacle (uncut_pinnacle_pipes.c, uncut_pinnacle_scene.c, uncut_pipe_views.c) and its bridge
 *    (uncut_pinnacle_view.c).
 *  - The sounding pipes (uncut_cathedral_pipes.c), and the reed (uncut_cathedral_reed.c).
 *  - The Spirit Glyph's altar (uncut_spirit_altar.c).
 *  - The Elder God's lines after the last bosses (uncut_story_lines.c).
 *  - The door of undrct25 (uncut_under_priestess.c).
 *  - The Priestess' fight and its scenes (uncut_priestess_scene.c, uncut_priestess_story.c).
 *  - The original ending (uncut_ending_*.c).
 */
#define _USE_MATH_DEFINES       /* M_PI, with Visual Studio */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "uncut_stage.h"

void stage_open(Stage *s, Drm *d, int objects, int id, int num)
{
    s->d = d;
    s->there = 0;
    s->ev = 0;
    s->left = objects;
    s->id = id;
    s->num = num;
    s->soft = 0;
    s->n = 0;
    grow_intros(d, objects);
}

int stage_close(Stage *s)
{
    return (s->left == 0) && !s->d->bad;
}

/* --- objects --- */

/* the next free place in the list of objects, which moves when the room grows before it */
static long next_object(Stage *s)
{
    Drm *d = s->d;

    if (s->left == 0)
    {
        d->bad = 1;
        return 0;
    }

    return ptr(d, T(d) + T_INTROS) + (g32(d, T(d) + T_NUMINTROS) - s->left--) * INTRO_SIZE;
}

long stage_put(Stage *s, int id, const char *name, int num, const short at[3], int turn)
{
    long it = next_object(s);

    put_intro(s->d, it, name, num, id, at);
    p16(s->d, it + I_TURN, turn);

    return it;
}

long stage_take(Stage *s, Drm *from, const char *name, int num, int id, int newNum, const short at[3], int turn)
{
    long it = next_object(s);

    if (!copy_object(s->d, it, from, name, num, at))
    {
        s->d->bad = 1;
    }

    p32(s->d, it + I_NUMBER, newNum);
    p32(s->d, it + I_ID, id);
    p16(s->d, it + I_TURN, turn);

    return it;
}

int stage_round(double v)
{
    return (int)floor(v + 0.5);
}

int stage_turn(const short at[3], const short to[3])
{
    return stage_round(atan2(to[0] - at[0], at[1] - to[1]) * 2048 / M_PI) & 4095;
}

void stage_markers(Stage *s, int num, const StageMarker *marker, int markers)
{
    int i;

    for (i = 0; i < markers; i++)
    {
        stage_put(s, marker[i].id, "marker", num + i, marker[i].at, stage_turn(marker[i].at, marker[i].to));
    }
}

void stage_sounds(Drm *d, long id, const short at[3], const StageSound *sound, int sounds)
{
    enum { HEADER = 4, FOR_SCRIPTS = 1 };
    const long data = append(d, HEADER + sounds * EVENT_SOUND_SIZE);
    int i;

    p32(d, data, 0xEFBE | (sounds << 16));

    for (i = 0; (i < sounds) && !d->bad; i++)
    {
        const long record = data + HEADER + i * EVENT_SOUND_SIZE;

        d->body[record + FIELD(ObjectEventSound, type)] = FOR_SCRIPTS;
        d->body[record + FIELD(ObjectEventSound, numSfxIDs)] = 1;
        d->body[record + FIELD(ObjectEventSound, maxVolume)] = (unsigned char)sound[i].volume;      /* a range of 0 is everywhere */
        p16(d, record + FIELD(ObjectEventSound, pitch), sound[i].pitch);
        p16(d, record + SIZE(ObjectEventSound), sound[i].sfx);
    }

    add_sound_marker(d, id, at, data);
}

static const short room_origin[3];

/* the last key has 0 frames */
static int count_keys(const PathKey *key)
{
    int keys = 1;

    while (key[keys - 1].frames != 0)
    {
        keys++;
    }

    return keys;
}

void stage_way(Stage *s, int id, const char *name, int num, const PathKey *key, long flags)
{
    long it = next_object(s);

    put_path(s->d, it, name, num, id, room_origin, key, count_keys(key));
    p32(s->d, it + I_FLAGS, flags);
}

int stage_path(Stage *s, const PathKey *key)
{
    long it = next_object(s), keys;
    int a;

    put_camera(s->d, it, s->num++, s->id, room_origin, key, count_keys(key));
    keys = ptr(s->d, ptr(s->d, ptr(s->d, it + I_PATH)));

    for (a = 0; s->soft && (a < 3); a++)
    {
        p32(s->d, keys + KEY_OUT + a * 4, 0);
        p32(s->d, keys + (count_keys(key) - 1) * KEY_SIZE + KEY_IN + a * 4, 0);
    }

    return s->id++;
}

int stage_keys(Drm *from, int num, const Turn *turn, PathKey key[PATH_KEYS])
{
    long spline = intro_path(from, "campath", num), keys = ptr(from, spline);
    double c = cos(turn->angle * M_PI / 2048), s = sin(turn->angle * M_PI / 2048);
    int count = (spline != 0) ? g16(from, spline + SPLINE_COUNT) : 0, i;

    if ((count < 2) || (count > PATH_KEYS))
    {
        return 0;
    }

    for (i = 0; i < count; i++)
    {
        long at = keys + i * KEY_SIZE + KEY_AT;
        int x = g16(from, at) - turn->from[0], y = g16(from, at + 2) - turn->from[1];

        key[i].frames = (short)((i < count - 1) ? g16(from, at - KEY_AT) : 0);

        if ((i < count - 1) && (key[i].frames <= 0))
        {
            return 0;
        }

        key[i].at[0] = (short)(turn->to[0] + stage_round(x * c - y * s));
        key[i].at[1] = (short)(turn->to[1] + stage_round(x * s + y * c));
        key[i].at[2] = (short)(turn->to[2] + g16(from, at + 4) - turn->from[2]);
    }

    return !from->bad;
}

Setup stage_setup(Stage *s, const PathKey *eye, const PathKey *target)
{
    Setup made;

    made.eye = stage_path(s, eye);
    made.target = stage_path(s, target);

    return made;
}

Setup stage_setup_of(Stage *s, Drm *from, int eye, int target, const Turn *turn)
{
    PathKey key[2][PATH_KEYS];

    if (!stage_keys(from, eye, turn, key[0]) || !stage_keys(from, target, turn, key[1]))
    {
        s->d->bad = 1;
        return (Setup){ 0 };
    }

    return stage_setup(s, key[0], key[1]);
}

/* --- a scene --- */

void stage_event(Stage *s, int number)
{
    long ev = find_event(s->d, number);

    s->ev = (ev != 0) ? ev : add_event(s->d, number);
    s->n = 0;
}

/* the number of an object in the event's own list */
static int stage_object(Stage *s, int object)
{
    static const int type[] = { EVENT_ID_EVENT, EVENT_ID_TGROUP, EVENT_ID_SIGNAL, EVENT_ID_EVENT, EVENT_ID_AREA, EVENT_ID_AREA };
    int kind = (object + 1000) / 2000 - 5;

    if (object >= OBJECT_THERE(0))
    {
        return event_object(s->d, s->ev, EVENT_ID_INSTANCE, 0, s->there, object - OBJECT_THERE(0));
    }

    if (kind < 0)
    {
        return object_by_id(s->d, s->ev, object);
    }

    return event_object(s->d, s->ev, type[kind], object - 10000 - kind * 2000, ((kind == 3) || (kind == 5)) ? s->there : g32(s->d, L_UNIT_ID), 0);
}

/* the words with the event's own numbers of the objects */
static void bind(Stage *s, short *out, const short *w, int n)
{
    int i;

    if (n <= 0)
    {
        return;         /* `w` can be NULL */
    }

    memmove(out, w, (size_t)n * sizeof(*out));

    for (i = 0; i < n; i = token_end(out, n, i))
    {
        if ((out[i] == 1) && (i + 1 < n))
        {
            out[i + 1] = (short)stage_object(s, out[i + 1]);
        }
    }
}

void stage_words(Stage *s, const short *w, int n)
{
    if (s->n + n > STAGE_WORDS)
    {
        s->d->bad = 1;
        return;
    }

    bind(s, s->w + s->n, w, n);
    s->n += n;
}

/* the words of the port, then a block of the disc's words `w` */
static void add_piece(Stage *s, const short *w, int n, const Piece *piece)
{
    int from, count = piece_block(w, n, piece, &from), i;

    stage_words(s, piece->own, piece->count);

    for (i = 0; (i < count) && (w[from + i] != NO_PART); i++)
    {
    }

    if ((count < 0) || (i < count) || (s->n + count > STAGE_WORDS))
    {
        s->d->bad = 1;
        return;
    }

    memcpy(s->w + s->n, w + from, (size_t)count * sizeof(*w));
    s->n += count;
}

#define MOST_PARTS      8

void stage_pieces(Stage *s, Drm *disc, int number, int action, const Part *part, int parts, const Piece *piece, int pieces)
{
    Part own[MOST_PARTS];
    int index[MOST_PARTS], n = 0, i;
    short *w;

    if (parts > MOST_PARTS)
    {
        s->d->bad = 1;
        return;
    }

    for (i = 0; i < parts; i++)
    {
        own[i] = part[i];
        own[i].object = (short)i;
        index[i] = stage_object(s, part[i].object);
    }

    w = disc_words(disc, number, E_ACTIONS, action, own, parts, index, &n);

    for (i = 0; i < pieces; i++)
    {
        add_piece(s, w, n, &piece[i]);
    }

    free(w);
}

#define MOST_IF         256     /* words of a condition */

void stage_done(Stage *s, const short *condition, int words)
{
    short bound[MOST_IF], scene[STAGE_WORDS + 3] = { DO };

    if (words > MOST_IF)
    {
        s->d->bad = 1;
        return;
    }

    bind(s, bound, condition, words);
    memcpy(scene + 2, s->w, (size_t)s->n * sizeof(*scene));
    scene[2 + s->n] = DONE;
    add_action(s->d, s->ev, (condition != NULL) ? bound : NULL, words, scene, s->n + 3, NULL);
    s->n = 0;
}

void stage_when(Stage *s, int action, const short *condition, int words)
{
    short bound[MOST_IF];

    if (words > MOST_IF)
    {
        s->d->bad = 1;
        return;
    }

    bind(s, bound, condition, words);
    set_script(s->d, s->ev, E_CONDITIONS, action, bound, words);
}

void stage_cut(Stage *s, Setup c)
{
    WORDS(s, CAMERA_PATH(c.eye), CAMERA_TARGET(c.target), CAMERA_START);
}

void stage_shot(Stage *s, const PathKey *eye, const PathKey *target)
{
    stage_cut(s, stage_setup(s, eye, target));
}

/* the words of an actor: PLAYER is one word, and an object is two */
static int actor(short w[2], int who)
{
    w[0] = (who == STAGE_RAZIEL) ? PLAYER : 1;
    w[1] = (short)who;

    return (who == STAGE_RAZIEL) ? 1 : 2;
}

/* one statement of an actor */
static void does(Stage *s, int who, const short *w, int n)
{
    short name[2];

    stage_words(s, name, actor(name, who));
    stage_words(s, w, n);
}

#define DOES(s, who, ...) \
    do \
    { \
        const short w_[] = { __VA_ARGS__ }; \
        does(s, who, w_, COUNT(w_)); \
    } while (0)

void stage_until(Stage *s, int *now, int at)
{
    if (at > *now)
    {
        WAIT(s, at - *now);
        *now = at;
    }
}

void stage_keep_sounding(Stage *s, int *now, int to, const StageStart *start, int starts)
{
    enum { AGAIN = 10 };
    int t, i;

    for (t = *now; t < to; t++)
    {
        for (i = 0; i < starts; i++)
        {
            if ((t >= start[i].from) && ((t - start[i].from) % AGAIN == 0))
            {
                stage_until(s, now, t);
                WORDS(s, SOUND(start[i].marker, start[i].sound, ATTR_START), END);
            }
        }
    }

    stage_until(s, now, to);
}

void stage_fog(Stage *s, int near_z, int far_z)
{
    WORDS(s, OBJ(THIS_ROOM), ATTR(ATTR_FOGNEAR), NUM(near_z), SET, OBJ(THIS_ROOM), ATTR(ATTR_FOGFAR), NUM(far_z), SET);
}

void stage_fog_back(Stage *s)
{
    stage_fog(s, g16(s->d, FIELD(Level, holdFogNear)), g16(s->d, FIELD(Level, holdFogFar)));
}

void stage_follow(Stage *s, int eye, int who)
{
    short name[2];

    WORDS(s, CAMERA_PATH(eye), CAMERA(ATTR_SETFOCUS));
    stage_words(s, name, actor(name, who));
    WORDS(s, SET, CAMERA_START);
}

void stage_clip(Stage *s, int who, int host, int clip, int blend, int how)
{
    if (host != 0)
    {
        DOES(s, who, ATTR(ATTR_ANIMATE), ATTR(ATTR_HOSTINSTANCE), OBJ(host), SET);
    }

    DOES(s, who, ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(clip), SET);
    DOES(s, who, ATTR(ATTR_ANIMATE), ATTR(ATTR_INTERPFRAMES), NUM(blend), SET);
    DOES(s, who, ATTR(ATTR_ANIMATE), ATTR(ATTR_FRAME), NUM(0), SET);
    DOES(s, who, ATTR(ATTR_ANIMATE), ATTR(how), END);
}

void stage_stand(Stage *s, int who, int marker)
{
    DOES(s, who, ATTR(ATTR_SETPOSITION), OBJ(marker), ATTR(ATTR_POSITION), SET);
    DOES(s, who, ATTR(ATTR_SETROTATION), OBJ(marker), ATTR(ATTR_ROTATION), SET);
}
