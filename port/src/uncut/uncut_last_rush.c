/*
 * -uncut: the last sequence of the Cathedral. From the turn of the Pinnacle's valve until its
 * organ sounds, vampires of all clans hunt Raziel on his way through the rooms with webs.
 * Zephon must be dead.
 *
 *  - Each comes back 5 seconds after his body is gone. This is the game's own return, but he waits
 *    until the camera does not see the place. After 5 seconds more he takes the place of another
 *    vampire of the room. When a pipe's blast starts, all who wait in its room are there at once.
 *  - They always know where Raziel is while he is in their room. After a doorway they follow him until they forget him.
 *  - The pipes lead Raziel to the webs (uncut_pipe_sound.c). The blast of a pipe that gets free kills all in its room
 *    (uncut_pipe_blast.c). When the webs of a room are gone, nobody hunts him there any more.
 *  - The lit blade takes the souls of the dead by itself. Without it, and after a blast, they rise. Raziel gets no
 *    health from them. Without this, each death leaves one more soul, until the game has no place for a new object.
 *  - In the Pinnacle (cathy56) four at one time hunt him: at first those of the valve's scene, who die for good.
 *    Zephonim take two of their places. The other two are for a guest clan. When both guests are dead, the next clan
 *    comes. The room does not name the guests' objects: the game loads a clan when its turn comes, and the one before leaves.
 *  - When the organ sounds, all of them burn.
 *  - Kain's theme plays in all of the Cathedral, and does not calm down.
 *  - Zephon's body and his legs are gone, as in April.
 *  - The scene of cathy38's three hatches ends, also when the vampires that it kills are not there.
 *
 * No build of the game has this hunt. It is this port's own, after Raziel's line at the Pinnacle
 * on those who swarmed after him.
 *
 * The rooms have the vampires behind the ends of their two lists, where the game does not look.
 * port_last_rush_load opens the lists while the hunt is on. A list must be in its room's file,
 * because the game finds the room of an intro by its address (STREAM_WhichUnitPointerIsIn).
 *
 * Called from uncut_routes.c at start-up, and from STREAM_FinishLoad in STREAM.c,
 * INSTANCE_IntroduceSavedInstanceWithIntro in INSTANCE.c and MONAPI_ProcessGenerator in MONAPI.c (fixups).
 * The Pinnacle's scene is in uncut_pinnacle_scene.c, and its organ in uncut_pinnacle_pipes.c and uncut_cathedral_pipes.c.
 */
#include "common.h"
#include "Game/CAMERA.h"
#include "Game/GAMELOOP.h"
#include "Game/MATH3D.h"
#include "Game/INSTANCE.h"
#include "Game/MONSTER/MONAPI.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/MONSTER/MONSENSE.h"
#include "Game/OBTABLE.h"
#include "Game/PHYSICS.h"
#include "Game/SAVEINFO.h"
#include "Game/STREAM.h"
#include "event_variable.h"
#include "uncut_daylight.h"
#include "uncut_last_rush.h"
#include "uncut_reaver.h"
#include "uncut_spirit.h"
#include "port_options.h"

#include "../hasm/hasm_bsp.h"
#include "uncut_cathedral.h"
#include "uncut_pipes.h"
#include "uncut_routes.h"
#include "uncut_script.h"

#include <string.h>

int FindObjectName(char *name);                 /* STREAM.c */
void STREAM_RemoveAllObjectsNotInUse();

enum { CATHY38, CATHY40, CATHY19, CATHY67, CATHY68, CATHY69, CATHY8, CATHY56, RUSH_ROOMS };

static const char *const room_name[RUSH_ROOMS] = { "cathy38", "cathy40", "cathy19", "cathy67", "cathy68", "cathy69", "cathy8", "cathy56" };

#define ZEPHONIM        "wallcr"
#define MELCHAHIM       "skinner"
#define DUMAHIM         "ronin"
#define RAHABIM         "aluka"
#define TURELIM         "morlock"

#define FIRST_ID        7730    /* UniqueIDs, in the order of the list. A save keeps the dead up to 6655 only, so no death is for good */

/* Each looks to the middle of the way through his room */
static const struct
{
    short room;
    const char *name;
    short at[3];
    short turn;                 /* of 4096 */
} vampire[] =
{
    { CATHY38, ZEPHONIM, { -2694, 17869, 5291 }, 2679 },
    { CATHY38, ZEPHONIM, { -3484, 17245, 5291 }, 2483 },
    { CATHY38, MELCHAHIM, { -7000, 18300, 5291 }, 1536 },
    { CATHY38, MELCHAHIM, { -4600, 21500, 5291 }, 3779 },
    { CATHY40, ZEPHONIM, { -6200, -8700, -1916 }, 859 },
    { CATHY40, ZEPHONIM, { -3000, -8700, -1916 }, 4015 },
    { CATHY40, RAHABIM, { -4900, -7300, -1916 }, 447 },
    { CATHY40, RAHABIM, { -3600, -10100, -1916 }, 1595 },
    { CATHY19, TURELIM, { 3500, 14600, 5504 }, 3738 },
    { CATHY19, TURELIM, { 3500, 11000, 5503 }, 2406 },
    { CATHY67, ZEPHONIM, { -3000, 5900, -1776 }, 722 },
    { CATHY67, ZEPHONIM, { 2400, 4600, -1777 }, 3031 },
    { CATHY67, RAHABIM, { -1300, 6600, -1775 }, 177 },
    { CATHY67, RAHABIM, { 3000, 6500, -1777 }, 3346 },
    { CATHY68, ZEPHONIM, { 5300, -1900, -239 }, 2183 },
    { CATHY68, ZEPHONIM, { 5400, 1900, -749 }, 3928 },
    { CATHY68, DUMAHIM, { 4100, -3600, 391 }, 1905 },
    { CATHY68, DUMAHIM, { 4100, 3500, -1361 }, 146 },
    { CATHY69, ZEPHONIM, { -1700, -5000, 782 }, 978 },
    { CATHY69, ZEPHONIM, { 2300, -4500, 782 }, 3220 },
    { CATHY69, RAHABIM, { 2000, -6500, 781 }, 2716 },
    { CATHY69, RAHABIM, { 3300, -6500, 781 }, 2830 },
    { CATHY8, ZEPHONIM, { -500, 15000, 14352 }, 3554 },
    { CATHY8, TURELIM, { -6600, 13200, 14581 }, 396 },
    { CATHY8, TURELIM, { -6800, 9000, 14581 }, 1554 },
    /* PEAK_ID: two for the Zephonim's places, then two of each guest clan, in the order in which they come */
    { CATHY56, ZEPHONIM, { 100, -4300, -2868 }, 1571 },
    { CATHY56, ZEPHONIM, { 2880, -4300, -2868 }, 2525 },
    { CATHY56, MELCHAHIM, { -4054, -2018, -2868 }, 938 },
    { CATHY56, MELCHAHIM, { 7034, -2018, -2868 }, 3158 },
    { CATHY56, DUMAHIM, { -4054, 2018, -2868 }, 561 },
    { CATHY56, DUMAHIM, { 7034, 2018, -2868 }, 3535 },
    { CATHY56, RAHABIM, { 465, 5810, -2868 }, 78 },
    { CATHY56, RAHABIM, { 2515, -5810, -2868 }, 2259 },
    { CATHY56, TURELIM, { -528, -5544, -2868 }, 1640 },
    { CATHY56, TURELIM, { 3508, 5544, -2868 }, 3940 }
};

#define PEAK_ROWS       10
#define PEAK_ID         (FIRST_ID + COUNT(vampire) - PEAK_ROWS)
#define IS_SCENES(id)   (((id) >= VAMPIRE_ID) && ((id) < VAMPIRE_ID + VAMPIRES))
#define IS_HUNTER(id)   (((id) >= FIRST_ID) && ((id) < FIRST_ID + COUNT(vampire)))
#define IS_OURS(id)     (IS_HUNTER(id) || IS_SCENES(id))

/* cathy38's own two Zephonim. They can be dead for good, so four others take their places. */
static const short own_two[] = { 3236, 3240 };

static int is_own(const Intro *intro)
{
    return (intro->UniqueID == own_two[0]) || (intro->UniqueID == own_two[1]);
}

/* --- the rooms --- */

enum { WANDERS = 2, PURSUES = 11 };     /* MON_ChangeBehavior */

#define INTRODUCED      8       /* Intro.flags: he is there already, so the game does not make him */
#define NAME_SIZE       16      /* Level.objectNameList: names, then 255 */
#define LIST_END        255

#define RETURNS_AFTER   5       /* seconds */

/* the numbers are longs */
static const short hunts[] =
{
    INI_AGE, 1, 1, 0,                   /* an adult */
    INI_BEHAVIOUR, 1, WANDERS, 0, INI_WANDERS, 1, 6000, 0, INI_TRIGGERED, 1, PURSUES, 0,
    INI_COMES_BACK, 1, RETURNS_AFTER, 0, 0, 0
};

/* the vampires of the room `r` get the intros from `it` on */
static void put_vampires(Drm *d, long it, int r)
{
    int i;

    for (i = 0; (i < COUNT(vampire)) && !d->bad; i++)
    {
        if (vampire[i].room == r)
        {
            put_intro(d, it, vampire[i].name, 100 + i, FIRST_ID + i, vampire[i].at);
            p16(d, it + I_TURN, vampire[i].turn);
            put_data(d, it, hunts, COUNT(hunts));
            it += INTRO_SIZE;
        }
    }
}

/* the vampires of the room `r`, behind the ends of its lists */
static void add_vampires(Drm *d, int r)
{
    const long own = g32(d, L_NUMINTROS), names = ptr(d, L_OBJECTS);
    long end = 0;
    int i, count = 0;

    if ((names == 0) || (g32(d, T(d) + T_NUMINTROS) != own))
    {
        d->bad = 1;
        return;
    }

    while ((names + end < d->size) && (d->body[names + end] != LIST_END))
    {
        end += NAME_SIZE;
    }

    for (i = 0; i < COUNT(vampire); i++)
    {
        if (vampire[i].room == r)
        {
            add_object_name(d, vampire[i].name);
            count++;
        }
    }

    put_vampires(d, grow_intros(d, count) + own * INTRO_SIZE, r);

    if (!d->bad)
    {
        d->body[ptr(d, L_OBJECTS) + end] = LIST_END;
        p32(d, L_NUMINTROS, own);
        p32(d, T(d) + T_NUMINTROS, own);
    }
}

/* Places for the ways of the monsters (PLAN.c), between the pit of the Pinnacle and its pipes. Without them nobody finds a way
 * round the pit or a pipe. */
#define WAY_POINTS      8
#define FIRST_POINT     40      /* their numbers. The room has 1 to 4 */
static const short way_point[WAY_POINTS][3] =
{
    { 5190, 0, -2872 }, { 4106, 2616, -2872 }, { 1490, 3700, -2872 }, { -1126, 2616, -2872 },
    { -2210, 0, -2872 }, { -1126, -2616, -2872 }, { 1490, -3700, -2872 }, { 4106, -2616, -2872 }
};

/* The last command in the list of vampire `id` (INICommand) gets a time, so the game writes him down when he dies. 1, or 0
 * for another list. */
static int comes_back(Drm *d, long id)
{
    static const short command[] = { INI_COMES_BACK, 1, RETURNS_AFTER, 0, 0, 0 };
    const long it = intro_of(d, id), list = (it != 0) ? ptr(d, it + I_DATA) : 0;
    long end = list, data;
    int i;

    if (list == 0)
    {
        return 0;
    }

    while (!d->bad && (g16(d, end) != 0) && (g16(d, end) != INI_COMES_BACK))
    {
        end += SIZE(INICommand) + (g16(d, end + FIELD(INICommand, numParameters)) & 0xFFFF) * 4;
    }

    data = append(d, end - list + COUNT(command) * 2);

    if (d->bad || (g16(d, end) != INI_COMES_BACK))
    {
        return 0;
    }

    memcpy(d->body + data, d->body + list, (size_t)(end - list));

    for (i = 0; i < COUNT(command); i++)
    {
        p16(d, data + end - list + i * 2, command[i]);
    }

    p32(d, it + I_DATA, data);

    return 1;
}

/* The hunters of the Pinnacle are in its list, and only port_last_rush_returns brings one. Those of the scene come back too, so
 * that the game says who died: then a hunter takes the place. 1, or 0. */
static int add_hunters(Drm *d)
{
    const long own = g32(d, L_NUMINTROS);
    long it;
    int i;

    for (i = 0; i < VAMPIRES; i++)
    {
        if (!comes_back(d, VAMPIRE_ID + i))
        {
            return 0;
        }
    }

    it = grow_intros(d, PEAK_ROWS) + own * INTRO_SIZE;
    put_vampires(d, it, CATHY56);

    for (i = 0; (i < PEAK_ROWS) && !d->bad; i++, it += INTRO_SIZE)
    {
        p32(d, it + I_FLAGS, INTRODUCED);
    }

    for (i = 0; i < WAY_POINTS; i++)
    {
        add_plan_marker(d, way_point[i], FIRST_POINT + i);
    }

    return !d->bad;
}

/* A script tries a sound of an object that is not there again and again, and does not go on (EVENT_TransformIntroAttribute).
 * The scenes of cathy38's open hatches do so for its own two, who can be dead for good or hidden, and Raziel stood still
 * for ever. So each cry gets an event of its own, which the scene does not wait for. 1, or 0. */
static int free_scenes(Drm *d)
{
    enum { SCENE_BOTH = -2, SCENE_FIRST = -3, SCENE_SECOND = -4, CRY_FIRST = -5, CRY_SECOND = -6, CRY_LOWER = -7 };
    static const struct { short scene, id, attribute, cry; } sound[] =
    {
        { SCENE_BOTH, 3240, ATTR_START, CRY_FIRST }, { SCENE_BOTH, 3236, ATTR_START, CRY_SECOND }, { SCENE_BOTH, 3236, ATTR_SET_PITCH, CRY_LOWER },
        { SCENE_FIRST, 3240, ATTR_START, CRY_FIRST }, { SCENE_SECOND, 3236, ATTR_START, CRY_SECOND }
    };
    int i;

    for (i = 0; i < COUNT(sound); i++)
    {
        const long scene = find_event(d, sound[i].scene);
        const short cries[] = { SOUND(object_by_id(d, scene, sound[i].id), 0, sound[i].attribute) };
        const short calls[] = { CALL(event_object(d, scene, EVENT_ID_EVENT, sound[i].cry, g32(d, L_UNIT_ID), 0)) };
        const Edit edit = SWAP(cries, calls);

        if ((scene == 0) || !edit_script(d, scene, E_ACTIONS, 0, &edit, 1))
        {
            return 0;
        }

        if (find_event(d, sound[i].cry) == 0)
        {
            const long cry = add_event(d, sound[i].cry);
            const short own = (short)object_by_id(d, cry, sound[i].id);
            const short starts[] = { DO, SOUND(own, 0, ATTR_START), END, DONE }, lower[] = { DO, SOUND(own, 0, ATTR_SET_PITCH), -100, 1, END, DONE };
            const int low = (sound[i].attribute == ATTR_SET_PITCH);

            add_action(d, cry, NULL, 0, low ? lower : starts, low ? COUNT(lower) : COUNT(starts), NULL);
        }
    }

    return !d->bad;
}

static const char *change_rooms(Drm *level, LinkRoom *room, Bank *sounds)
{
    int i;

    (void)room;
    (void)sounds;

    for (i = 0; i < COUNT(own_two); i++)
    {
        if (intro_of(&level[CATHY38], own_two[i]) == 0)
        {
            return "cathy38's vampires are not as expected";
        }
    }

    if (!free_scenes(&level[CATHY38]))
    {
        return "cathy38's scene of the hatches is not as expected";
    }

    if (!add_hunters(&level[CATHY56]))
    {
        return "cathy56's vampires are not as expected";
    }

    for (i = 0; i < CATHY56; i++)
    {
        add_vampires(&level[i], i);
    }

    return NULL;                /* uncut_way refuses a room that is not as expected */
}

const Route last_rush_route =
{
    {
        { "cathy38", NULL, NULL, NEW_LEVEL }, { "cathy40", NULL, NULL, NEW_LEVEL }, { "cathy19", NULL, NULL, NEW_LEVEL },
        { "cathy67", NULL, NULL, NEW_LEVEL }, { "cathy68", NULL, NULL, NEW_LEVEL }, { "cathy69", NULL, NULL, NEW_LEVEL },
        { "cathy8", NULL, NULL, NEW_LEVEL }, { "cathy56", NULL, NULL, NEW_LEVEL }
    },
    RUSH_ROOMS, change_rooms
};

/* --- the hunt --- */

/* stream unit IDs */
#define ZEPHONS_ROOM    (-4744) /* cathy55. Variable 4 of its event 4 is 2 when he is dead */
#define PINNACLE        (-4743) /* cathy56 */
#define TUNNEL          (-4736) /* cathy63 */

static int is_made(void)
{
    return port_has_flag("-uncut") && uncut_way_made(WAY_LAST_RUSH);
}

static int organ_sounded(void)
{
    return port_event_variable(PINNACLE, PINNACLE_END, 0);
}

/* The valve alone is not enough: without the third Kain fight no door is before the bridge, and Zephon can be alive. */
int port_last_rush_is_on(void)
{
    return is_made() && port_event_variable(PINNACLE, PINNACLE_EVENT, 0) && !organ_sounded() && (port_event_variable(ZEPHONS_ROOM, 4, 4) >= 2);
}

#define FLAG_DANGER     8       /* Level.unitFlags (ProcessInteractiveMusic) */
#define FLAG_BATTLE     0x400   /* the same: Zephon's room. Kain's theme is that of his fight there */
#define STOPPED         0x400   /* Intro.flags: MONAPI_ProcessGenerator takes him off its list */

static void open_lists(Level *level)
{
    static const char *const clans[] = { ZEPHONIM, MELCHAHIM, DUMAHIM, RAHABIM, TURELIM };
    const long own = level->numIntros;
    char *name = (char *)level->objectNameList;
    int i;

    if (port_pipes_clear(level->streamUnitID))
    {
        return;
    }

    for (i = 0; i < COUNT(vampire) - PEAK_ROWS; i++)        /* the Pinnacle has its hunters in its list */
    {
        if ((_stricmp(level->worldName, room_name[vampire[i].room]) == 0) && (level->introList[level->numIntros].UniqueID == FIRST_ID + i))
        {
            level->numIntros++;
            level->terrain->numIntros++;
        }
    }

    if (level->numIntros == own)
    {
        return;
    }

    while ((unsigned char)*name != LIST_END)
    {
        name += NAME_SIZE;
    }

    /* The end of the list is on the first letter of the name after it */
    for (i = 0; i < COUNT(clans); i++)
    {
        if (strcmp(name + 1, clans[i] + 1) == 0)
        {
            *name = clans[i][0];
        }
    }
}

static void plays_theme(Level *level)
{
    if ((level->dynamicMusicName != NULL) && !(level->unitFlags & (FLAG_FORGE | FLAG_GLYPH)))
    {
        memcpy(level->dynamicMusicName, "kn", 2);
        level->unitFlags = (level->unitFlags & ~FLAG_BATTLE) | FLAG_DANGER;
    }
}

/* --- the four places of the Pinnacle --- */

#define GUEST_PLACE     2       /* the first of the two */
#define GUEST_CLANS     ((PEAK_ROWS - GUEST_PLACE) / 2)

static int guests;              /* the clan that hunts, or comes next */
static int guest_came;          /* 1: one of that clan was there */

/* the UniqueID of the hunter for a place of the four */
static int hunter_of(int place, int clan)
{
    return PEAK_ID + place + ((place >= GUEST_PLACE) ? 2 * clan : 0);
}

static int is_guest(int id)
{
    return id >= PEAK_ID + GUEST_PLACE;
}

/* The one who waits for his return */
static MONAPI_Regenerator *waits_for(int id)
{
    int i;

    for (i = 0; i < GlobalSave->numRegens; i++)
    {
        if (GlobalSave->regenEntries[i].introUniqueID == id)
        {
            return &GlobalSave->regenEntries[i];
        }
    }

    return NULL;
}

static int is_there(int id)
{
    return (waits_for(id) != NULL) || (INSTANCE_Find(id) != NULL);
}

/* The save does not keep a hunter who lives, and the game drops one who waits when his room goes away. So
 * this fills the places of the scene's dead again. */
static void fill_places(void)
{
    enum { MOST_DEAD = 9 };     /* MONAPI_AddToGenerator */
    int i;

    guests = 0;
    guest_came = 0;

    if (!port_last_rush_is_on())
    {
        return;
    }

    for (i = 0; i < 2 * GUEST_CLANS; i++)
    {
        if (is_there(PEAK_ID + GUEST_PLACE + i))
        {
            guests = i / 2;
        }
    }

    for (i = 0; i < VAMPIRES; i++)
    {
        const int id = hunter_of(i, guests);

        if (SAVE_IsUniqueIDDeadDead(VAMPIRE_ID + i) && !is_there(id) && (GlobalSave->numRegens < MOST_DEAD))
        {
            GlobalSave->regenEntries[(int)GlobalSave->numRegens++] = (MONAPI_Regenerator){ gameTrackerX.currentMaterialTime, (short)id, PINNACLE };
        }
    }
}

/* A hunter has the place of a dead one of the scene. The next clan has those of two dead guests. */
static void next_hunter(MONAPI_Regenerator *regen)
{
    int id = regen->introUniqueID;

    if (IS_SCENES(id))
    {
        SAVE_SetDeadDeadBit(id, 1);
        regen->introUniqueID = (short)hunter_of(id - VAMPIRE_ID, guests);
    }
    else if (is_guest(id) && guest_came)
    {
        MONAPI_Regenerator *first = waits_for(hunter_of(GUEST_PLACE, guests)), *second = waits_for(hunter_of(GUEST_PLACE + 1, guests));

        if ((first != NULL) && (second != NULL))
        {
            guests = (guests + 1) % GUEST_CLANS;
            guest_came = 0;
            first->introUniqueID = (short)hunter_of(GUEST_PLACE, guests);
            second->introUniqueID = (short)hunter_of(GUEST_PLACE + 1, guests);
        }
    }
}

/* The game asks for the file of an object that is not in memory, and it is there some frames later. */
static int is_loaded(char *name)
{
    ObjectTracker *tracker;

    if (FindObjectName(name) == -1)
    {
        STREAM_RemoveAllObjectsNotInUse();      /* the clan before */
    }

    tracker = STREAM_GetObjectTracker(name);

    return (tracker != NULL) && (tracker->objectStatus == OBJECTTRACKER_USED);
}

/* His body and his legs are gone. Their pictures have a quarter of the picture memory, and beside the Pinnacle's hunters the room's
 * other objects had no place for theirs. So the room does not load them: it names its first object in their place. */
static void remove_zephon(Level *level)
{
    enum { FIRST_PART = 1669, LAST_PART = 1673 };
    static Instance gone;
    char *first = (char *)level->objectNameList, *name;
    int i;

    for (i = 0; i < level->numIntros; i++)
    {
        Intro *part = &level->introList[i];

        if ((part->UniqueID < FIRST_PART) || (part->UniqueID > LAST_PART))
        {
            continue;
        }

        /* the record of a body counts more than its dead bit, so both change. The function reads only the ID */
        gone.introUniqueID = part->UniqueID;
        SAVE_DoInstanceDeadDead(&gone);

        for (name = first; (unsigned char)*name != LIST_END; name += NAME_SIZE)
        {
            if (_stricmp(name, part->name) == 0)
            {
                strcpy(name, first);
            }
        }

        strcpy(part->name, first);
    }
}

void port_last_rush_load(StreamUnit *unit)
{
    Level *level = unit->level;
    int i;

    if (!is_made())
    {
        return;
    }

    if (level->streamUnitID == PINNACLE)
    {
        fill_places();
    }

    /* the tunnel under the Pinnacle is in memory before the valve turns */
    if ((level->streamUnitID == TUNNEL) && !organ_sounded())
    {
        plays_theme(level);
    }

    if (!port_last_rush_is_on() || (_strnicmp(level->worldName, "cathy", 5) != 0))
    {
        return;
    }

    plays_theme(level);

    if (level->streamUnitID == ZEPHONS_ROOM)
    {
        remove_zephon(level);
    }

    for (i = 0; i < level->numIntros; i++)
    {
        if (is_own(&level->introList[i]))
        {
            level->introList[i].flags |= INTRODUCED;
        }
    }

    open_lists(level);
}

int port_last_rush_forgets(SavedIntroWithIntro *saved, Intro *intro, int *deleted)
{
    return port_last_rush_is_on() && is_own(intro) && port_forget_living(saved, deleted);
}

/* --- the return --- */

#define STARES          5000    /* milliseconds until he takes another place */
#define LEAST_FREE      5       /* places for objects. The Reaver, a soul and a shot need one each */
#define NO_PICTURE      0xFFFF  /* TFace.textoff */
#define NOT_DRAWN       1       /* BSPTree.flags */

static int is_wall_between(const Position *from, const Position *to, PCollideInfo *hit)
{
    SVECTOR start = { from->x, from->y, from->z }, end = { to->x, to->y, to->z };

    hit->oldPoint = &start;
    hit->newPoint = &end;
    hit->collideType = 1;           /* the terrain, without the objects */
    PHYSICS_CheckLineInWorldMask(gameTrackerX.playerInstance, hit);

    return hit->type != 0;
}

int port_last_rush_stops(const Position *from, const Position *to)
{
    PCollideInfo hit;

    return is_wall_between(from, to, &hit);
}

int port_last_rush_hides(const Position *from, const Position *to)
{
    PCollideInfo hit;

    /* The box round the bell of cathy40 is a wall that the game does not draw */
    return is_wall_between(from, to, &hit) && ((unsigned short)((TFace *)hit.prim)->textoff != NO_PICTURE) &&
        !(((Level *)hit.inst)->terrain->BSPTreeArray[hit.segment].flags & NOT_DRAWN);
}

/* The camera sees a part of a vampire who stands at `place`. The pictures at 4:3 and at 16:9 show the same. */
static int is_seen(const Position *place)
{
    static const short height[] = { 30, 375, 720 };
    const CameraCore *camera = &theCamera.core;
    const Position middle = { place->x, place->y, place->z + 350 };
    const int dx = place->x - camera->position.x, dy = place->y - camera->position.y, distance = MATH3D_LengthXY(dx, dy);
    int i;

    if (!hasm_sphere_in_view(&middle, 500, camera))
    {
        return 0;
    }

    for (i = 0; (i < 3 * COUNT(height)) && (distance != 0); i++)
    {
        const int side = ((i / COUNT(height)) - 1) * 300;       /* square to the line of sight */
        const Position part =
        {
            (short)(place->x - dy * side / distance), (short)(place->y + dx * side / distance),
            (short)(place->z + height[i % COUNT(height)])
        };

        if (!port_last_rush_hides(&camera->position, &part))
        {
            return 1;
        }
    }

    return distance == 0;
}

/* Another one is there, who came in this frame or has not gone away yet */
static int is_taken(const Position *place)
{
    enum { WIDTH = 400 };
    const Instance *him;

    for (him = gameTrackerX.instanceList->first; him != NULL; him = him->next)
    {
        if (IS_OURS(him->introUniqueID) &&
            (MATH3D_LengthXYZ(him->position.x - place->x, him->position.y - place->y, him->position.z - place->z) < WIDTH))
        {
            return 1;
        }
    }

    return 0;
}

static int is_free(const Position *place)
{
    return !is_seen(place) && !is_taken(place);
}

int port_last_rush_returns(MONAPI_Regenerator *regen, unsigned long time)
{
    Level *level;
    Intro *his = NULL, *hidden = NULL;
    int i, blast;

    if (!port_has_flag("-uncut") || !IS_OURS(regen->introUniqueID))
    {
        return regen->regenTime < time;
    }

    level = STREAM_GetLevelWithID(regen->streamUnitID);

    if (level == NULL)
    {
        return 1;               /* the game takes him off its list */
    }

    if (regen->streamUnitID == PINNACLE)
    {
        next_hunter(regen);
    }

    for (i = 0; i < level->numIntros; i++)
    {
        if (level->introList[i].UniqueID == regen->introUniqueID)
        {
            his = &level->introList[i];
        }
    }

    if (his == NULL)
    {
        return 0;               /* a save can have him when this room does not. The game's loop would not end */
    }

    blast = port_pipe_blast_state(regen->streamUnitID);

    if ((blast == NO_BLAST) && (!port_last_rush_is_on() || port_pipes_clear(regen->streamUnitID)))
    {
        his->flags |= STOPPED;
        return 1;
    }

    /* A blast kills those who wait too. So they come back in the one frame of BLAST_GOES, and in no other state of a blast.
     * Nobody comes to a spirit: `time` is another clock then, and the floors have other heights */
    if (((blast == NO_BLAST) ? (regen->regenTime >= time) : (blast != BLAST_GOES)) || !port_uncut_in_material() ||
        (gameTrackerX.instancePool->numFreeInstances < LEAST_FREE) || !is_loaded(his->name))
    {
        return 0;
    }

    if ((blast == NO_BLAST) && !is_free(&his->position))
    {
        const Position place = his->position;
        const Rotation turn = his->rotation;

        for (i = 0; (i < level->numIntros) && (hidden == NULL) && (time - regen->regenTime > STARES); i++)
        {
            if (IS_HUNTER(level->introList[i].UniqueID) && is_free(&level->introList[i].position))
            {
                hidden = &level->introList[i];
            }
        }

        if (hidden == NULL)
        {
            return 0;
        }

        his->position = hidden->position;
        his->rotation = hidden->rotation;
        hidden->position = place;
        hidden->rotation = turn;
    }

    guest_came |= is_guest(his->UniqueID);

    return 1;
}

/* --- each frame --- */

/* the soul of a vampire of the hunt */
static int is_our_soul(const Instance *instance)
{
    const MonsterVars *mv = (const MonsterVars *)instance->extraData;

    return (instance->object == objectAccess[SOUL_OBJECT].object) && (mv != NULL) && IS_OURS(mv->soulID);
}

int port_last_rush_is_hunter(long id)
{
    return IS_OURS(id);
}

int port_last_rush_lives(const Instance *him)
{
    enum { DEAD_OR_DYING = 0x44000000 };        /* queryHitState */

    return !(INSTANCE_Query((Instance *)him, queryHitState) & DEAD_OR_DYING);
}

void port_last_rush_kill(Instance *him)
{
    enum { BURN = 0x40017, BY_SOUND = 3 };      /* ATTR_DESTROY 259 */

    INSTANCE_Post(him, BURN, BY_SOUND);
}

/* The rooms are wider than a vampire sees or hears. So he learns where Raziel is, as from the game's alarm message (MONMSG.c).
 * His memory starts again, as when he sees Raziel (MONSENSE_SetupMIR). One who stands still does not read the message itself. */
static void hunts_raziel(Instance *him)
{
    enum { HELD = 0x4 };        /* MonsterVars.mvFlags: Raziel possesses him, or a scene holds him */
    enum { NEW = 0x100 };       /* MonsterIR.mirFlags (MONSENSE_FirstSense) */
    enum { AWAKE = 0x80 };      /* Instance.flags2: the game does not stop him when he is far away (INSTANCE_DeactivateFarInstances) */
    MonsterVars *mv = (MonsterVars *)him->extraData;
    MonsterIR *memory;

    if (mv->mvFlags & HELD)
    {
        return;
    }

    him->flags2 |= AWAKE;
    memory = MONSENSE_SetEnemy(him, gameTrackerX.playerInstance);
    memory->forgetTimer = MON_GetTime(him) + mv->subAttr->forgetTime * 1000;

    /* The game measures the way only up to 12,000 (INSTANCE_SetStatsData). Without it he fights where he stands */
    if (memory->mirFlags & NEW)
    {
        memory->distance = MATH3D_DistanceBetweenPositions(&him->position, &gameTrackerX.playerInstance->position);
    }
}

/* The organ kills those who are in memory, as the pipes of cathy38 kill the disc's vampires. */
void port_last_rush_frame(void)
{
    static int sounded;
    const Instance *raziel = gameTrackerX.playerInstance;
    const int before = sounded;
    int hunt;
    Instance *him;

    if (!port_has_flag("-uncut"))
    {
        return;
    }

    port_pipe_blast_frame();

    if (!is_made())
    {
        return;
    }

    sounded = organ_sounded();
    hunt = port_last_rush_is_on() && port_uncut_in_material();

    for (him = gameTrackerX.instanceList->first; him != NULL; him = him->next)
    {
        const int id = him->introUniqueID;

        if (sounded && !before && IS_OURS(id) && port_last_rush_lives(him))
        {
            port_last_rush_kill(him);
        }

        if (is_our_soul(him))
        {
            if ((port_uncut_lit_blade() != NULL) && !port_pipe_blast_rises())
            {
                port_uncut_spirit_draw(him);
            }
            else
            {
                port_uncut_spirit_rise(him);
            }
        }

        if (hunt && IS_HUNTER(id) && (him->currentStreamUnitID == raziel->currentStreamUnitID) && port_last_rush_lives(him))
        {
            hunts_raziel(him);
        }
    }
}
