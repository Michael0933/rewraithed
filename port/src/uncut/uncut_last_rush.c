/*
 * -uncut: the last sequence of the Cathedral. From the turn of the Pinnacle's valve until its
 * organ sounds, vampires of all clans hunt Raziel on his way through the rooms with webs.
 * Zephon must be dead.
 *
 *  - Each comes back 20 seconds after his death. This is the game's own return, but he waits
 *    until the camera does not see the place. After 15 seconds he takes the place of another
 *    vampire of the room. A body whose soul is not eaten stays, as everywhere.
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
 */
#include "common.h"
#include "Game/CAMERA.h"
#include "Game/GAMELOOP.h"
#include "Game/MATH3D.h"
#include "Game/PHYSICS.h"
#include "Game/SAVEINFO.h"
#include "Game/STREAM.h"
#include "event_variable.h"
#include "uncut_daylight.h"
#include "uncut_last_rush.h"
#include "port_options.h"

#include "../hasm/hasm_bsp.h"
#include "uncut_routes.h"
#include "uncut_script.h"

#include <string.h>

enum { CATHY38, CATHY40, CATHY19, CATHY67, CATHY68, CATHY69, CATHY8, RUSH_ROOMS };

static const char *const room_name[RUSH_ROOMS] = { "cathy38", "cathy40", "cathy19", "cathy67", "cathy68", "cathy69", "cathy8" };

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
    { CATHY8, TURELIM, { -6800, 9000, 14581 }, 1554 }
};

#define IS_OURS(id)     (((id) >= FIRST_ID) && ((id) < FIRST_ID + COUNT(vampire)))

/* cathy38's own two Zephonim. They can be dead for good, so four others take their places. */
static const short own_two[] = { 3236, 3240 };

static int is_own(const Intro *intro)
{
    return (intro->UniqueID == own_two[0]) || (intro->UniqueID == own_two[1]);
}

/* --- the rooms --- */

enum { WANDERS = 2, PURSUES = 11 };     /* MON_ChangeBehavior */

#define NAME_SIZE       16      /* Level.objectNameList: names, then 255 */
#define LIST_END        255

/* the vampires of the room `r`, behind the ends of its lists */
static void add_vampires(Drm *d, int r)
{
    const long own = g32(d, L_NUMINTROS), names = ptr(d, L_OBJECTS);
    long it, end = 0;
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

    it = grow_intros(d, count) + own * INTRO_SIZE;

    for (i = 0; (i < COUNT(vampire)) && !d->bad; i++)
    {
        /* the numbers are longs */
        static const short hunts[] =
        {
            INI_AGE, 1, 1, 0,                   /* an adult */
            INI_BEHAVIOUR, 1, WANDERS, 0, INI_WANDERS, 1, 6000, 0, INI_TRIGGERED, 1, PURSUES, 0,
            INI_COMES_BACK, 1, 20, 0, 0, 0
        };

        if (vampire[i].room == r)
        {
            put_intro(d, it, vampire[i].name, 100 + i, FIRST_ID + i, vampire[i].at);
            p16(d, it + I_TURN, vampire[i].turn);
            put_data(d, it, hunts, COUNT(hunts));
            it += INTRO_SIZE;
        }
    }

    if (!d->bad)
    {
        d->body[ptr(d, L_OBJECTS) + end] = LIST_END;
        p32(d, L_NUMINTROS, own);
        p32(d, T(d) + T_NUMINTROS, own);
    }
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

    for (i = 0; i < RUSH_ROOMS; i++)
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
        { "cathy8", NULL, NULL, NEW_LEVEL }
    },
    RUSH_ROOMS, change_rooms
};

/* --- the hunt --- */

/* stream unit IDs */
#define ZEPHONS_ROOM    (-4744) /* cathy55. Variable 4 of its event 4 is 2 when he is dead */
#define PINNACLE        (-4743) /* cathy56 */

#define VALVE_EVENT     4       /* of the Pinnacle. Variable 0 is 1 when the valve is turned, */
#define ORGAN_EVENT     3       /* and when the organ has sounded */

/* The valve alone is not enough: without the third Kain fight no door is before the bridge, and Zephon can be alive. */
static int hunt_is_on(void)
{
    return port_has_flag("-uncut") && uncut_way_made(WAY_LAST_RUSH) && port_event_variable(PINNACLE, VALVE_EVENT, 0) &&
        !port_event_variable(PINNACLE, ORGAN_EVENT, 0) && (port_event_variable(ZEPHONS_ROOM, 4, 4) >= 2);
}

#define FLAG_DANGER     8       /* Level.unitFlags (ProcessInteractiveMusic) */
#define FLAG_BATTLE     0x400   /* the same: Zephon's room. Kain's theme is that of his fight there */
#define INTRODUCED      8       /* Intro.flags */
#define STOPPED         0x400   /* the same: MONAPI_ProcessGenerator takes him off its list */

static void open_lists(Level *level)
{
    static const char *const clans[] = { ZEPHONIM, MELCHAHIM, DUMAHIM, RAHABIM, TURELIM };
    const long own = level->numIntros;
    char *name = (char *)level->objectNameList;
    int i;

    for (i = 0; i < COUNT(vampire); i++)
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

void port_last_rush_load(StreamUnit *unit)
{
    static const short zephon[] = { 1669, 1670, 1671, 1672, 1673 };     /* his body and his legs, in cathy55 */
    static Instance gone;
    Level *level = unit->level;
    int i;

    if (!hunt_is_on() || (_strnicmp(level->worldName, "cathy", 5) != 0))
    {
        return;
    }

    if ((level->dynamicMusicName != NULL) && !(level->unitFlags & (FLAG_FORGE | FLAG_GLYPH)))
    {
        memcpy(level->dynamicMusicName, "kn", 2);
        level->unitFlags = (level->unitFlags & ~FLAG_BATTLE) | FLAG_DANGER;
    }

    if (_stricmp(level->worldName, "cathy55") == 0)
    {
        for (i = 0; i < COUNT(zephon); i++)
        {
            /* the record of a body counts more than its dead bit, so both change. The function reads only the ID */
            gone.introUniqueID = zephon[i];
            SAVE_DoInstanceDeadDead(&gone);
        }
    }

    for (i = 0; i < level->numIntros; i++)
    {
        if (is_own(&level->introList[i]))
        {
            level->introList[i].flags |= INTRODUCED;        /* so the game does not make him */
        }
    }

    open_lists(level);
}

int port_last_rush_forgets(SavedIntroWithIntro *saved, Intro *intro, int *deleted)
{
    return hunt_is_on() && is_own(intro) && port_forget_living(saved, deleted);
}

/* --- the return --- */

#define STARES          15000   /* milliseconds until he takes another place */
#define NO_PICTURE      0xFFFF  /* TFace.textoff */
#define NOT_DRAWN       1       /* BSPTree.flags */
#define LEAST_FREE      5       /* places for objects. The Reaver, a soul and a shot need one each */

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
        SVECTOR eye = { camera->position.x, camera->position.y, camera->position.z };
        SVECTOR end = { place->x - dy * side / distance, place->y + dx * side / distance, place->z + height[i % COUNT(height)] };
        PCollideInfo hit;

        hit.oldPoint = &eye;
        hit.newPoint = &end;
        hit.collideType = 1;            /* the terrain, without the objects */
        PHYSICS_CheckLineInWorldMask(gameTrackerX.playerInstance, &hit);

        /* A wall that the game does not draw hides nobody. The box round the bell of cathy40 is one */
        if ((hit.type == 0) || ((unsigned short)((TFace *)hit.prim)->textoff == NO_PICTURE) ||
            (((Level *)hit.inst)->terrain->BSPTreeArray[hit.segment].flags & NOT_DRAWN))
        {
            return 1;
        }
    }

    return distance == 0;
}

int port_last_rush_returns(const MONAPI_Regenerator *regen, unsigned long time)
{
    Level *level;
    Intro *his = NULL, *hidden = NULL;
    int i;

    if (!port_has_flag("-uncut") || !IS_OURS(regen->introUniqueID))
    {
        return regen->regenTime < time;
    }

    level = STREAM_GetLevelWithID(regen->streamUnitID);

    if (level == NULL)
    {
        return 1;               /* the game takes him off its list */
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

    if (!hunt_is_on())
    {
        his->flags |= STOPPED;
        return 1;
    }

    /* Nobody comes to a spirit: `time` is another clock then, and the floors have other heights */
    if ((regen->regenTime >= time) || (gameTrackerX.gameData.asmData.MorphType != 0) || STREAM_IsMorphInProgress() ||
        (gameTrackerX.instancePool->numFreeInstances < LEAST_FREE))
    {
        return 0;
    }

    if (!is_seen(&his->position))
    {
        return 1;
    }

    for (i = 0; (i < level->numIntros) && (hidden == NULL) && (time - regen->regenTime > STARES); i++)
    {
        if (IS_OURS(level->introList[i].UniqueID) && !is_seen(&level->introList[i].position))
        {
            hidden = &level->introList[i];
        }
    }

    if (hidden != NULL)
    {
        const Position place = his->position;
        const Rotation turn = his->rotation;

        his->position = hidden->position;
        his->rotation = hidden->rotation;
        hidden->position = place;
        hidden->rotation = turn;
    }

    return hidden != NULL;
}
