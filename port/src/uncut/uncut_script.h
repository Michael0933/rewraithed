/*
 * -uncut: the script, intro, path and sound helpers of the level builders
 * that run at start-up (uncut_script.c).
 */
#ifndef REWRAITHED_UNCUT_SCRIPT_H
#define REWRAITHED_UNCUT_SCRIPT_H

#include "Game/EXTRA.h"      /* ATTR_*, EVENT_ID_* */

#include "uncut_image.h"    /* Drm */

/* --- script words (EVENT_ParseOpcode) --- */

#define OBJ(o)          1, (o)
#define ATTR(a)         2, (a)
#define END             5
#define SET             3, END
#define AND             4, END
#define NOT_EQUAL       23, END
#define IF              6, END
#define ENDIF           7
#define DO              8, END
#define DONE            9
#define NUM(n)          12, (n)
#define EQUALS          4       /* in the middle of a statement: 1 or 0 */
#define PLUS            13
#define TIMES           15
#define AT_LEAST        20      /* the same */
#define LESS            21, END
#define REMAINDER       24
#define GAME            28
#define PLAYER          29
#define ANY             -1      /* in a pattern: one word of any value */

#define TIMER(n)            GAME, ATTR(ATTR_TIMER), (n), END
#define CAMERA(a)           GAME, ATTR(ATTR_CAMERA), ATTR(a)
#define CAMERA_PATH(o)      CAMERA(ATTR_SMOOTH), NUM(0), SET, CAMERA(ATTR_SPLINE0), OBJ(o), SET
#define CAMERA_TARGET(o)    CAMERA(ATTR_SPLINE1), OBJ(o), SET
#define CAMERA_START        CAMERA(ATTR_MODE), NUM(5), SET
#define CAMERA_ON_RAZIEL(o) CAMERA_PATH(o), CAMERA(ATTR_SETFOCUS), PLAYER, SET, CAMERA_START
#define SOUND(o, n, a)      OBJ(o), ATTR(ATTR_SOUND), (n), ATTR(a)
/* a row of its animation table, once (ATTR_PLAY) or in a loop (ATTR_PLAYLOOP) */
#define ANIMATION(o, row, a) \
    OBJ(o), ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(row), SET, OBJ(o), ATTR(ATTR_ANIMATE), ATTR(a), END
#define VARIABLE(o, v)      OBJ(o), ATTR(ATTR_VARIABLE), (v)
#define ON_PATH(o, a, n)    OBJ(o), ATTR(ATTR_SPLINE), ATTR(a), NUM(n), SET
/* 1: it goes. 0: it can come again. The sacrifice has numbers of its own (uncut_spirit.h) */
#define DESTROYS(o, n)      OBJ(o), ATTR(ATTR_DESTROY), NUM(n), SET
#define VOICE(n)            GAME, ATTR(ATTR_VOICEPLAY), NUM(n), SET
#define CALL(o)             OBJ(o), ATTR(ATTR_CALL), END
#define MUSIC_SOLVED        GAME, ATTR(ATTR_SETMUSICMODIFIER), NUM(13), SET      /* the music's flag of a solved puzzle */
/* the frame of an object's clip 0. `how` is ATTR_START for a clip that goes on from there, or ATTR_SET */
#define POSE(o, frame, how) \
    OBJ(o), ATTR(ATTR_ANIMATE), ATTR(ATTR_ANIMATION), NUM(0), SET, OBJ(o), ATTR(ATTR_ANIMATE), ATTR(ATTR_FRAME), NUM(frame), SET, \
    OBJ(o), ATTR(ATTR_ANIMATE), ATTR(how), END
/* a condition: the room is loaded, and variable 0 of the event `ev` is `value`
 * (`compare` is AND) or less (LESS) */
#define LOADED_WITH(signal, ev, value, compare) \
    IF, OBJ(signal), ATTR(ATTR_CROSSED), END, VARIABLE(ev, 0), NUM(value), compare, ENDIF

#define IN_MATERIAL         GAME, ATTR(ATTR_MATERIAL), END         /* a condition */
/* The game holds Raziel, and the picture gets bars */
#define HOLDS_RAZIEL \
    PLAYER, ATTR(ATTR_STOPCONTROL), END, PLAYER, ATTR(ATTR_SETACTION), NUM(3), SET, GAME, ATTR(ATTR_SCREENWIPE), 11, -15, END

/* a point of a path: the frames to the next point, and the place from the path's base */
typedef struct
{
    short frames;
    short at[3];
} PathKey;

#define STILL(x, y, z)  { { 1, { x, y, z } }, { 0, { x, y, z } } }

/* a unit's sounds: the .snf (the sfx IDs) and the .smf (their waves) */
typedef struct
{
    unsigned char *snf, *smf;
    long snfSize, smfSize;
} Bank;

/* the word after the token at `i`, which is one word with its operand and data */
int token_end(const short *w, int n, int i);

/* the word after the statement at `i`, or -1 for no statement */
int statement_end(const short *w, int n, int i);

/* the first statement at or after `from` that starts with `pattern`, or -1 */
int find_statement(const short *w, int n, int from, const short *pattern, int length);

/* the words of a ScriptPCode: malloc'd, or NULL */
short *script_words(Drm *d, long code, int *n);

/* the event `number`, or 0 */
long find_event(Drm *d, int number);

/* Fields of an event's objects. The number is that of an event, a group or a signal, at the same place in each. The ID is an instance's. */
#define O_NUMBER        FIELD(EventEventObject, eventNumber) /* a short */
#define O_UNIT          FIELD(EventInstanceObject, unitID)
#define O_ID            FIELD(EventInstanceObject, introUniqueID)

/* the first object of the event with that type and with `value` at `field`
 * (O_*), or 0. An `ev` of 0 has no objects. */
long find_object(Drm *d, long ev, int type, int field, long value);

/* a new event with no objects and no actions */
long add_event(Drm *d, int number);

/* The index of an object in the event's list. A missing object joins the
 * list. An instance is known by its UniqueID, the others by their number. An `ev` of 0
 * stays as it is. */
int event_object(Drm *d, long ev, int type, int number, long unit, long id);

/* the same for the event `number` of the room `unit` */
short unit_event(Drm *d, long ev, const char *unit, int number);

/* The same for the room's own object `name`, `num`. A room without it is not as expected (`bad`). */
short room_object(Drm *d, long ev, const char *name, int num);

/* the same for the room's own object with the UniqueID `id`, which can come later */
int object_by_id(Drm *d, long ev, long id);

/* The unit's events have objects of the kind `type`, or of any kind for ANY, in the unit `from`.
 * They are in the unit `to` now. Returns how many, and `others` gets the number of the rest. */
int move_event_objects(Drm *d, int type, long from, long to, int *others);

/* One more action for the event, with its condition (NULL for none).
 * `index` is as in copy_words. */
void add_action(Drm *d, long ev, const short *condition, int conditionWords, const short *action,
                int actionWords, const int *index);

/* other words for an action of the event, or for its condition: the list at
 * `field` (E_CONDITIONS or E_ACTIONS) has one now */
void set_script(Drm *d, long ev, long field, int action, const short *w, int words);

/* `n` words of `w` to `out`, where object `k` becomes object `index[k]`
 * (NULL: each object keeps its number) */
void copy_words(short *out, const short *w, int n, const int *index);

/* 1 if each object of the script is one of the first `count` */
int objects_fit(const short *w, int n, int count);

#define NO_PART         0x7FFF  /* in a script: an object that has no part here */

/* an object of a disc room's event, and the object here that takes its part */
typedef struct
{
    int type;                   /* EVENT_ID_* */
    const char *name;           /* the intro of an instance. NULL: a sound marker */
    short num, object;          /* `num`: of the intro, or of another type of object. A sound marker's UniqueID, or 0: reward_marker */
    long unit;                  /* 0: the disc room itself */
} Part;

/* A new event with the objects of `part`, which this room has too: `index` gets
 * their numbers. 0 if the event is there already. */
long add_part_event(Drm *d, int number, const Part *part, int parts, int *index);

/* The words of a script of the disc room's event `number`: malloc'd, or NULL.
 * The script is in the list at `field` (E_CONDITIONS or E_ACTIONS). The disc's
 * object that `part[k]` names becomes object `index[part[k].object]`.
 * There is room for some statements more. */
short *disc_words(Drm *disc, int number, long field, int action, const Part *part, int parts, const int *index, int *n);

/* `count` words in place of those from `from` to `to`: the new length, or -1
 * if one of the two was not found */
int replace_words(short *w, int n, int from, int to, const short *with, int count);

/* the scene joins the event, with its condition (NULL for none): 1, or 0 if
 * it is not as expected */
int add_scene(Drm *d, long ev, const short *condition, int conditionWords, const short *w, int n);

/* One change of a scene. The next statement that starts with `from` becomes
 * `with`. If there is a `to`, so do those after it, up to the next one that
 * starts with `to`. KEEP leaves them. The next change looks after them. */
typedef struct
{
    const short *from;
    int fromWords;
    const short *to;
    int toWords;
    const short *with;
    int withWords;
} Edit;

#define KEEP            NULL, -1
/* a statement becomes `with`. SWAP_TO: also those after it, up to `to` */
#define SWAP(from, with)            { from, COUNT(from), NULL, 0, with, COUNT(with) }
#define SWAP_TO(from, to, with)     { from, COUNT(from), to, COUNT(to), with, COUNT(with) }
#define CUT_TO(from, to)            { from, COUNT(from), to, COUNT(to), NULL, 0 }

/* Makes the changes in their order. Returns the new length, or -1 for a
 * statement that is not there. `w` has room for all of the new words. */
int edit_words(short *w, int n, const Edit *edit, int edits);

/* The same for a script of the event, in the list at `field` (E_CONDITIONS or
 * E_ACTIONS): 1, or 0. */
int edit_script(Drm *d, long ev, long field, int action, const Edit *edit, int edits);

/* A copy of the room's scene `from`, an event with one action, as event `number`. It
 * says the line `voice`. 1, or 0. */
int copy_scene(Drm *d, int from, int number, int voice);

/* the scene `number` says the line `with` in the place of `voice`: 1, or 0 */
int change_line(Drm *d, int number, int voice, int with);

/* the action of the event that calls the scene `scene`, or -1 */
int find_call(Drm *d, long ev, int scene);

/* One more action for the event: the one that calls the scene `from`, but it calls
 * the scene `to`. `edit` has the changes of its condition. 1, or 0. */
int copy_call(Drm *d, long ev, int from, int to, const Edit *edit, int edits);

/* An action of the disc room's event `number` joins the event with its
 * condition. The objects are as in disc_words, and `edit` has the changes of the
 * action. 1, or 0 */
int add_disc_scene(Drm *d, long ev, Drm *disc, int number, int action, const Part *part, int parts, const int *index,
                   const Edit *edit, int edits);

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

/* The block of the piece in the disc's words: how many words, from the word `from` on. -1 for a
 * scene that is not as expected. */
int piece_block(const short *w, int n, const Piece *piece, int *from);

/* One more action for the event, with no condition: the pieces in their
 * order. No statement is in two blocks. `w` has the disc's words with the objects here, and `index` is for
 * the port's words, as in copy_words. 1, or 0 for a scene of the disc that is
 * not as expected. */
int add_pieces(Drm *d, long ev, const short *w, int n, const Piece *piece, int pieces, const int *index);

/* the intro with the UniqueID `id`, or 0 */
long intro_of(Drm *d, long id);

/* The intro with the UniqueID `from` has `to` now, also in the unit's scripts and
 * its terrain groups. 1, or 0 for a unit without it. */
int renumber_intro(Drm *d, long from, long to);

/* The same for all intros of the unit, from `first` on. No intro has one of the new
 * IDs before. 1, or 0 for a unit with no intros, or with one that has no ID. */
int renumber_intros(Drm *d, long first);

/* the intro `name` with number `num`, or 0 */
long find_intro(Drm *d, const char *name, int num);

/* its UniqueID. A room without it is not as expected (`bad`). */
long object_id(Drm *d, const char *name, int num);

/* the place of the intro `it` */
void intro_place(Drm *d, long it, short at[3]);

/* a new intro of `name` at `at` */
void put_intro(Drm *d, long it, const char *name, int num, long id, const short at[3]);

/* the intro `name` with number `num` goes to `at`: 1, or 0 for no such intro */
int put_object(Drm *d, const char *name, int num, const short at[3]);

/* The commands in the data of a monster's intro (MON_ProcessIntro). A command has two words, itself and
 * the count of its parameters, which are longs. A 0 ends the list. */
enum { INI_BEHAVIOUR = 1, INI_TRIGGERED = 2, INI_WANDERS = 4, INI_AGE = 6, INI_HEALTH = 8, INI_COMES_BACK = 9, INI_WALKS = 10, INI_VALID_UNITS = 14 };

/* the object gets these words as its data */
void put_data(Drm *d, long it, const short *w, int words);

/* An object leaves the room. A marker, which nothing shows, has its place in the list. The
 * game finds a saved object by its UniqueID, so the marker has one of its own (`id`). 1,
 * or 0 for no such object. */
int hide_object(Drm *d, const char *name, int num, long id);

/* A new intro of `name` with a path of `count` keys from `base`: a
 * MultiSpline with a positional Spline of SplineKeys. A key's tangents are
 * those of a Catmull-Rom curve, each for one segment (_SplineS2Pos). */
void put_path(Drm *d, long it, const char *name, int num, long id, const short base[3], const PathKey *key, int count);

/* the same for a path of a camera or its target, with the flag of each campath of the disc */
void put_camera(Drm *d, long it, int num, long id, const short base[3], const PathKey *key, int count);

/* SplineKey fields: the frames to the next key, the place, and the way out and in for a segment */
#define KEY_SIZE        SIZE(SplineKey)
#define KEY_AT          FIELD(SplineKey, point)
#define KEY_OUT         FIELD(SplineKey, dd)
#define KEY_IN          FIELD(SplineKey, ds)

/* the path of the intro `name` with number `num` (a Spline), or 0 */
long intro_path(Drm *d, const char *name, int num);

/* All places of that path go by `by`: 1, or 0 for no such path */
int move_path(Drm *d, const char *name, int num, const short by[3]);

/* a place of another room, here: turned around `from`, which is at `to` */
typedef struct
{
    int from[3], to[3];
    int angle;                  /* of 4096 */
} Turn;

/* A copy at `it` of an intro of another room, with its data and its path. 1, or
 * 0 for one with a signal or another kind of path. A path that turns the
 * object needs an angle of 0. The copy keeps its UniqueID. */
int copy_intro(Drm *d, long it, Drm *s, long intro, const Turn *turn);

/* A copy at `it` of the object `name`, `num` of the room `s`, as copy_intro has it.
 * `at` is its new place. It starts with 0 for the old one. */
int copy_object(Drm *d, long it, Drm *s, const char *name, int num, const short at[3]);

/* The object `name`, `num` is now as in another build of the room, `s`: its place, its data and
 * its path. It keeps its UniqueID, by which the scripts know it. 1, or 0 if one of the two
 * rooms lacks it, or for one that copy_intro refuses. */
int take_object(Drm *d, Drm *s, const char *name, int num);

/* an object of another room that joins this one */
typedef struct
{
    const char *name;
    short num;
    short newNum;               /* 0: as before */
    long id;                    /* its new UniqueID. 0: as before */
    short at[3];                /* its place. It starts with 0 for the old one */
} ObjectCopy;

/* The objects join the room, in this order: 1, or 0 for one that copy_intro refuses.
 * `shift` is from an old place to the one here. NULL: the places are the same. */
int copy_objects(Drm *d, Drm *from, const ObjectCopy *object, int objects, const int shift[3]);

/* a place that monsters go to: they know it by `id`, in their intros' data */
void add_plan_marker(Drm *d, const short at[3], int id);

/* 1 if the bank has sfx `id` */
int bank_has(const Bank *bank, int id);

/* sfx `id` of `from` joins `to`: 1, or 0 */
int bank_add(Bank *to, const Bank *from, int id);

/* The same, and it has the number `newId` there, also its wave. For a prototype's sfx that has another number on the disc */
int bank_add_as(Bank *to, const Bank *from, int id, int newId);

/* An empty bank for add_sounds: the two headers of `from`, with no sfx. The game takes a
 * .smf only with the ID of its .snf (AADLIB.c). 1, or 0. */
int bank_seed(Bank *to, const Bank *from);

/* The UniqueID of the sound marker of nighta4's reward scene (event -1), or 0. It is the one
 * of the scene's ".SOUND[3] .START". */
long reward_marker(Drm *dumah);

/* The scene of a health upgrade, as the disc's rooms have it (event 1): `index` has the numbers of
 * its objects here. The Elder God explains the first upgrade that Raziel finds. Each of the
 * scenes has the same variable of under2 for that. */
enum
{
    UPGRADE, UPGRADE_STAND, UPGRADE_LEFT, UPGRADE_RIGHT, UPGRADE_CAMERA, UPGRADE_TARGET, UPGRADE_FAR_CAMERA,
    UPGRADE_INTROS, UPGRADE_SEEN = UPGRADE_INTROS, UPGRADE_PARTS
};
extern const Part upgrade_part[UPGRADE_PARTS];

/* The sound marker `marker` of the unit `donor` joins `d` at `at` with the UniqueID `id`.
 * `bank` gets the marker's sfx that only the donor's bank has. A script waits for a sound that
 * is not loaded (WaitingToLoadSFX in EVENT.c). 1, or 0. */
int add_sounds(Drm *d, long id, const short at[3], Drm *donor, long marker, Bank *bank, const Bank *donorBank);

/* a new sound marker at `at` with the sounds at `data` in the body: 0xBE 0xEF, their count, 0, then a record for each (SOUND.c) */
void add_sound_marker(Drm *d, long id, const short at[3], long data);

/* the first record (ObjectEventSound, and an sfx ID after it) of the sound marker that came last */
long last_sounds(Drm *d);

/* add_sounds with the sounds that the object `object` has. Each place of a room can have them. */
int add_object_sounds(Drm *d, long id, const short at[3], Drm *object, Bank *bank, const Bank *objectBank);

/* The object `d` gets the two sounds of the object `object`, which a script starts. Each has one sfx ID. The
 * room's bank must have each one that a script starts. 1, or 0 for an object with other sounds. */
int take_sounds(Drm *d, Drm *object);

#define OBJECT_SOUNDS   FIELD(Object, soundData)
#define EVENT_SOUND_SIZE        (SIZE(ObjectEventSound) + 2)        /* with one sfx ID, which is after it */

#endif
