/* uncut_priestess_scene.c: the script of the Priestess' fight in undrct17. The room is a
 * small one of the test's own, with the objects and the statements that the builder looks
 * for. huba4 is one too, and it gives the doors' sounds. The built room goes through the game's
 * loader, and its scripts run in EVENT.c. She is a stub that writes down her
 * orders and gives the answers that the test wants (game/priestess.c has her). The three
 * scenes are stubs too (priestess_story.c). */
#include "uncut_priestess.h"
#include "uncut_routes.h"
#include "../../common/check.h"
#include "../common/small_room.h"
#include "Game/CAMERA.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/LOAD3D.h"
#include "Game/SCRIPT.h"
#include "Game/STATE.h"

GameTracker gameTrackerX;
Camera theCamera;
extern STracker StreamTracker;
void EVENT_Init(void);
void EVENT_DoProcess(void);
void EVENT_ProcessEvents(EventPointers *eventPointers, Level *level);
void EVENT_AddStreamToInstanceList(StreamUnit *stream);

enum { HER_ID = 300, GATE_ID = 310, MARKER_ID = 320, PATH_ID = 330, GATE_GROUP = 9, GATE_SHUT = 50, CELLS_SHOWN = 6, WAVE_COUNT = 3, FOES = 11, DOOR_SOUND = PRIESTESS_GUARD + 1, MOVES_SFX = 701, STOPS_SFX, VILLAGER_TURN = -1500, RONIN_TURN = 1500 };

static const SmallObject object[] =
{
    { "raziel", 0, 301, { 0, 0, 0 }, 0 }, { "priests", 1, HER_ID, { -4000, 0, 3000 }, 0 }, { "marker", 1, MARKER_ID, { 500, 100, 0 }, 0 },
    { "campath", 1, PATH_ID, { 0, 0, 0 }, 1 }, { "campath", 2, PATH_ID + 1, { 0, 0, 0 }, 1 },
    { "hunter", 1, 302, { 600, 7300, 5 }, 0 }, { "vlgra", 1, 303, { 3300, 600, 6 }, 0 }, { "ronin", 1, 304, { -2300, 700, 7 }, 0 },
    { "spldum", 10, GATE_ID, { 0, 0, 0 }, 1 }, { "spldum", 1, 311, { 0, 0, 0 }, 1 }, { "spldum", 2, 312, { 0, 0, 0 }, 1 }, { "spldum", 3, 313, { 0, 0, 0 }, 1 },
    { "spldum", 4, 314, { 0, 0, 0 }, 1 }, { "spldum", 5, 315, { 0, 0, 0 }, 1 }, { "spldum", 6, 316, { 0, 0, 0 }, 1 }, { "spldum", 8, 317, { 0, 0, 0 }, 1 }, { "spldum", 9, 318, { 0, 0, 0 }, 1 }
};

enum { DOORS_AT = 8 };                  /* the first spldum of `object` */

/* the room's own scripts */
enum { S_EVENT, S_SIGNAL, S_GROUP, S_GATE, S_MARKER, S_HER };
#define MARK        VARIABLE(S_EVENT, 0), NUM(1), SET
static const short comes_in[] = { IF, VARIABLE(S_EVENT, 0), NUM(0), AND, OBJ(S_SIGNAL), ATTR(ATTR_CROSSED), END, ENDIF };
static const short shuts[] = { DO, MARK, TIMER(6), OBJ(S_GROUP), ATTR(ATTR_UNHIDE), END, OBJ(S_GATE), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(GATE_SHUT), SET, PLAYER, ATTR(ATTR_STOPLOOKAT), END, TIMER(70), MARK, DONE };
static const short loads[] = { IF, OBJ(S_SIGNAL), ATTR(ATTR_CROSSED), END, ENDIF };
static const short opens[] = { DO, OBJ(S_GROUP), ATTR(ATTR_HIDE), END, DONE };
static const short in_middle[] =
{
    IF, VARIABLE(S_EVENT, 0), NUM(0), AND, PLAYER, ATTR(ATTR_POSITION), OBJ(S_MARKER), ATTR(ATTR_POSITION), ATTR(ATTR_BOX), 640, 640, 640, AND, ENDIF
};
static const short entrance[] =
{
    DO, PLAYER, ATTR(ATTR_STOPCONTROL), END, MARK, TIMER(30), TIMER(120), TIMER(1), CAMERA(ATTR_RESTOREMODE), END, GAME, ATTR(ATTR_SCREENWIPE), 7, 9, END,
    PLAYER, ATTR(ATTR_STARTCONTROL), END, DONE
};
enum { GATE_TICKS = 70, ENTRANCE = GATE_TICKS + 30 + 200 };
/* an upper door: the switch of the disc's room is a variable here, and it stays pulled */
enum { NORTH_DOOR = CELLS_SHOWN + 1, SOUTH_DOOR, ALL_DOORS };      /* after the gate and the cells, in `frame` */
#define PULLED_AT(gate)     { IF, VARIABLE(S_EVENT, 1), NUM(1), AND, VARIABLE(S_GROUP, 0), NUM(gate), AND, ENDIF }
#define OPENS_TO(gate)      { DO, OBJ(S_SIGNAL), ATTR(ATTR_SPLINE), ATTR(ATTR_PLAYTO), NUM(60), SET, VARIABLE(S_GROUP, 0), NUM(gate), SET, DONE }
static const short pulls6[] = PULLED_AT(1), pulls7[] = PULLED_AT(2), upper6[] = OPENS_TO(2), upper7[] = OPENS_TO(3);

static Drm rooms[UNDERCITY_FILES];
static Bank banks[UNDERCITY_FILES];
#define room    rooms[UNDRCT17]

/* huba4: its event -1 starts the sound of a door that moves, and the bank has the two sounds of it */
static void make_donor(int scene)
{
    static const short door[] = { DO, SOUND(0, 3, ATTR_START), END, DONE };
    static const unsigned char sound[] = { 0xBE, 0xEF, 1, 0, 1, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, MOVES_SFX & 255, MOVES_SFX >> 8, STOPS_SFX & 255, STOPS_SFX >> 8 };
    static const SmallRoom plan = { "huba4", 0, NULL, 0, object, 1, 0, 0 };
    Drm *d = &rooms[HUBA4];
    long data, list, ev;
    int i;

    drm_free(d);
    free(banks[HUBA4].snf);
    free(banks[HUBA4].smf);
    small_room(d, &plan);
    data = append(d, sizeof(sound));
    memcpy(d->body + data, sound, sizeof(sound));
    list = append(d, SFXMKR_SIZE);
    point_at(d, list, data);
    p32(d, list + 4, 77);
    p32(d, L_SOUNDS, 1);
    point_at(d, L_SOUNDS + 4, list);
    ev = add_event(d, scene);
    CHECK(event_object(d, ev, EVENT_ID_INSTANCE, 0, hash_unit("huba4"), 77) == 0);
    add_action(d, ev, NULL, 0, door, COUNT(door), NULL);

    banks[HUBA4] = (Bank){ calloc(1, 0x14 + 3 * 2 + 2), calloc(1, 0x10 + 2 * (0x18 + 4)), 0x14 + 3 * 2 + 2, 0x10 + 2 * (0x18 + 4) };
    banks[HUBA4].snf[0x0A] = banks[HUBA4].smf[0x08] = 2;

    for (i = 0; i < 2; i++)
    {
        const int id = (i == 0) ? MOVES_SFX : STOPS_SFX;
        unsigned char *record = banks[HUBA4].smf + 0x10 + i * (0x18 + 4);

        banks[HUBA4].snf[0x14 + i * 2] = record[0] = (unsigned char)id;
        banks[HUBA4].snf[0x15 + i * 2] = record[1] = (unsigned char)(id >> 8);
        record[0x14] = 4;
    }
}

static int called_story;

/* the talk and the two ends: each tells that it was called, and what the real one leaves behind */
int priestess_story(Drm *d, Drm *dumah, Bank *bank, const Bank *dumahBank)
{
    static const struct { int event, step, gate; } scene[] = { { PRIESTESS_TALK_EVENT, PRIESTESS_CALLED, 0 }, { PRIESTESS_SOUTH_EVENT, PRIESTESS_DEFEATED, 1 }, { PRIESTESS_NORTH_EVENT, PRIESTESS_DEFEATED, 1 } };
    long unit = g32(d, L_UNIT_ID);
    int i;

    CHECK((d == &room) && (dumah == &rooms[NIGHTA4]) && (bank == &banks[UNDRCT17]) && (dumahBank == &banks[NIGHTA4]));
    CHECK(bank_has(bank, MOVES_SFX) && bank_has(bank, STOPS_SFX));
    called_story++;

    /* the cameras of the fight and their targets */
    grow_intros(d, 2 * PRIESTESS_SHOTS);

    for (i = 0; i < 2 * PRIESTESS_SHOTS; i++)
    {
        static const PathKey still[] = STILL(0, 0, 0);
        static const short zero[3] = { 0, 0, 0 };

        put_path(d, find_intro(d, "", 0), "campath", 100 + i, PRIESTESS_CAMERAS + i, zero, still, COUNT(still));
    }

    for (i = 0; i < COUNT(scene); i++)
    {
        /* she signals in the talk, which does not give Raziel back */
        const short ends[] = { DO, OBJ(3), ATTR(ATTR_SETPIECE), NUM((i == 0) ? PRIESTESS_SIGNAL : 0), SET, TIMER(40), VARIABLE(0, 1), NUM(1), SET, VARIABLE(1, 0), NUM(scene[i].step), SET, VARIABLE(2, 0), NUM(scene[i].gate), SET, DONE };
        long ev = add_event(d, scene[i].event);

        event_object(d, ev, EVENT_ID_EVENT, scene[i].event, unit, 0);
        event_object(d, ev, EVENT_ID_EVENT, PRIESTESS_FIGHT_EVENT, unit, 0);
        event_object(d, ev, EVENT_ID_EVENT, 1, unit, 0);
        event_object(d, ev, EVENT_ID_INSTANCE, 0, unit, PRIESTESS_ID);
        add_action(d, ev, NULL, 0, ends, COUNT(ends), NULL);
    }

    return 1;
}

/* Event `without` has no action, and the object `gone` has another name. */
static void make_room(int without, const char *gone)
{
    static const SmallRoom plan = { "undrct17", 0, NULL, 0, object, COUNT(object), GATE_GROUP, 0 };
    static const char *const names[] = { "fthrow", "human", "hunter", "priests", "ronin", "vlgra" };
    static const struct { int number, signal; const short *condition; int conditionWords; const short *action; int actionWords; } script[] =
    {
        { 3, -5, in_middle, COUNT(in_middle), entrance, COUNT(entrance) }, { 2, -4, loads, COUNT(loads), opens, COUNT(opens) },
        { 1, -5, comes_in, COUNT(comes_in), shuts, COUNT(shuts) }, { 6, 0, pulls6, COUNT(pulls6), upper6, COUNT(upper6) }, { 7, 0, pulls7, COUNT(pulls7), upper7, COUNT(upper7) }
    };
    long unit = hash_unit("undrct17"), it;
    int i;

    drm_free(&room);
    free(banks[UNDRCT17].snf);
    free(banks[UNDRCT17].smf);
    banks[UNDRCT17] = (Bank){ NULL, NULL, 0, 0 };
    make_donor(-1);
    small_room(&room, &plan);
    /* they look at the middle */
    p16(&room, find_intro(&room, "vlgra", 1) + 0x1C, VILLAGER_TURN);
    p16(&room, find_intro(&room, "ronin", 1) + 0x1C, RONIN_TURN);

    for (i = 0; i < COUNT(names); i++)
    {
        if ((gone == NULL) || (strcmp(gone, names[i]) != 0))
        {
            add_object_name(&room, names[i]);
        }
    }

    for (i = 0; i < COUNT(object); i++)
    {
        it = find_intro(&room, object[i].name, object[i].num);

        if ((gone != NULL) && (strncmp(gone, object[i].name, strlen(object[i].name)) == 0) && (atoi(gone + strlen(object[i].name)) == object[i].num))
        {
            set_name16(&room, it, "other");
        }
    }

    for (i = 0; i < COUNT(script); i++)
    {
        static const short nothing[] = { DO, TIMER(1), DONE };
        const int spoiled = script[i].number == without;
        long ev = add_event(&room, script[i].number);

        CHECK(event_object(&room, ev, EVENT_ID_EVENT, script[i].number, unit, 0) == S_EVENT);

        if (script[i].number >= 6)
        {
            CHECK(event_object(&room, ev, EVENT_ID_INSTANCE, 0, unit, (script[i].number == 6) ? 318 : 317) == S_SIGNAL);
            CHECK(event_object(&room, ev, EVENT_ID_EVENT, 1, unit, 0) == S_GROUP);
        }
        else
        {
            CHECK(event_object(&room, ev, EVENT_ID_SIGNAL, script[i].signal, unit, 0) == S_SIGNAL);
            CHECK(event_object(&room, ev, EVENT_ID_TGROUP, GATE_GROUP, unit, 0) == S_GROUP);
            CHECK(event_object(&room, ev, EVENT_ID_INSTANCE, 0, unit, GATE_ID) == S_GATE);
            CHECK(event_object(&room, ev, EVENT_ID_INSTANCE, 0, unit, MARKER_ID) == S_MARKER);
        }

        add_action(&room, ev, script[i].condition, script[i].conditionWords, spoiled ? nothing : script[i].action, spoiled ? COUNT(nothing) : script[i].actionWords, NULL);
    }
}

/* --- the game --- */

static Level *level;
static MultiSignal loaded, crossed;
static Instance raziel, her, doors[ALL_DOORS];
static InstanceList list;
static Object nothing;
static int answers, spectral, abilities, frame[ALL_DOORS], herLife, moves, stops;
static int held, foesHeld, herTime, shot[8], shotCount;        /* a scene has Raziel, or his enemies, and the cameras that it showed */
static int orders[32], orderCount, orderTime[32], ticks, called[32], calledCount, calledTime[32], stopTime;

uintptr_t INSTANCE_Query(Instance *instance, int query)
{
    if (query == queryPlane)
    {
        return spectral ? 2 : 1;
    }

    return ((instance == &her) && (query == querySpecialInfo)) ? answers : 0;
}

/* the sacrifice's numbers: no scene here has them */
int port_uncut_spirit_script(Instance *instance, long number)
{
    CHECK((instance != NULL) && ((number < 265) || (number > 267)));

    return 0;
}

void INSTANCE_Post(Instance *instance, int message, intptr_t data)
{
    if (instance != &her)
    {
        CHECK(instance == &raziel);
        abilities |= (message == 0x40015) ? data : 0;
        held = (message == 0x4000E) ? data : held;
        return;
    }

    if ((message == 0x1000017) && (data != 0))
    {
        answers &= PRIESTESS_SOUTH | PRIESTESS_NORTH;       /* each order clears the others */
        orderTime[orderCount] = ticks;
        orders[orderCount++] = data;
    }
    else if (message == 0x4000E)
    {
        CHECK(data == 0);
        herTime = ticks;        /* a scene gives her back */
    }
    else if (message != 0x1000017)
    {
        CHECK((message == 0x40017) && (data == 6) && (herLife == 1));       /* a death with nothing broken, frozen or burnt */
        herLife = 0;
    }
}

void INSTANCE_Broadcast(Instance *sender, long whatAmIMask, int message, intptr_t data)
{
    CHECK((sender == NULL) && (whatAmIMask & 0xA) && (message == 0x4000E) && (data != foesHeld));
    foesHeld = spectral ? foesHeld : data;      /* they hear nothing in the other realm (INSTANCE_InPlane) */
}

/* the UniqueID of the path's intro */
static int path_id(MultiSpline *path)
{
    int i;

    for (i = 0; (i < level->numIntros) && (level->introList[i].multiSpline != path); i++)
    {
    }

    CHECK((path != NULL) && (i < level->numIntros));
    return level->introList[i].UniqueID;
}

void CAMERA_SetSmoothValue(Camera *camera, long smooth) { CHECK((camera == &theCamera) && (smooth == 0)); }

void CAMERA_SetMode(Camera *camera, long mode)
{
    const int id = path_id(camera->Spline00);

    CHECK((mode == 5) && held && (shotCount < COUNT(shot)));
    CHECK(path_id(camera->Spline01) == id + ((id == PATH_ID) ? 1 : PRIESTESS_SHOTS));
    shot[shotCount++] = id;
}

void ScriptKillInstance(Instance *instance, int effect)
{
    CHECK((instance == &her) && (effect == 1));
    herLife = -1;
}

Instance *INSTANCE_IntroduceInstance(Intro *intro, short streamUnitID)
{
    static Instance made;

    CHECK((streamUnitID == level->streamUnitID) && (intro->flags & 0x8));
    calledTime[calledCount] = ticks;
    called[calledCount++] = intro->UniqueID;

    return &made;
}

MultiSpline *SCRIPT_GetMultiSpline(Instance *instance, unsigned long *isParent, unsigned long *isClass)
{
    *isParent = *isClass = 0;
    return instance->intro->multiSpline;
}

short SCRIPTCountFramesInSpline(Instance *instance)
{
    (void)instance;
    return 60;
}

void SCRIPT_InstanceSplineSet(Instance *instance, short frameNum, SplineDef *splineDef, SplineDef *rsplineDef, SplineDef *ssplineDef) { frame[instance - doors] = frameNum; }
SplineDef *SCRIPT_GetPosSplineDef(Instance *instance, MultiSpline *multi, unsigned long isParent, unsigned long isClass) { return &multi->curPositional; }
int SCRIPT_GetSplineFrameNumber(Instance *instance, SplineDef *splineDef) { return frame[instance - doors]; }
int STREAM_IsMorphInProgress(void) { return 0; }
StreamUnit *STREAM_GetStreamUnitWithID(long id) { return &StreamTracker.StreamList[0]; }
Level *STREAM_GetLevelWithID(long id) { return level; }
StreamUnit *STREAM_WhichUnitPointerIsIn(void *pointer) { return &StreamTracker.StreamList[0]; }
int LOAD_IsXAInQueue(void) { return 0; }
void CAMERA_RestoreMode(Camera *camera) { CHECK((camera == &theCamera) && held); }
int SOUND_IsInstanceSoundLoaded(unsigned char *sfxFileData, long soundNumber) { return 1; }

/* the sound of the doors: 3 is one that moves, 1 is one that stops */
void SOUND_StartInstanceSound(SoundInstance *soundInst)
{
    SFXMkr *marker = &level->SFXMarkerList[level->NumberOfSFXMarkers - 1];
    long number = soundInst - marker->sfxTbl;

    CHECK((marker->uniqueID == DOOR_SOUND) && ((number == 1) || (number == 3)));
    moves += (number == 3);
    stops += (number == 1);
    stopTime = (number == 1) ? ticks : stopTime;
}

Intro *INSTANCE_FindIntro(long unitID, long uniqueID)
{
    int i;

    CHECK(unitID == level->streamUnitID);

    for (i = 0; (i < level->numIntros) && (level->introList[i].UniqueID != uniqueID); i++)
    {
    }

    return (i < level->numIntros) ? &level->introList[i] : NULL;
}

static Event *event_of(int number)
{
    long i;

    for (i = 0; i < level->PuzzleInstances->numPuzzles; i++)
    {
        if (level->PuzzleInstances->eventInstances[i]->eventNumber == number)
        {
            return level->PuzzleInstances->eventInstances[i];
        }
    }

    return NULL;
}

static short *state_of(int number) { return event_of(number)->eventVariables; }

static void run(int frames)
{
    int i;

    for (; frames > 0; frames--, ticks++)
    {
        EVENT_DoProcess();
        EVENT_ProcessEvents(level->PuzzleInstances, level);
        loaded.flags = crossed.flags = 0;

        for (i = 0; i < COUNT(doors); i++)
        {
            if (doors[i].targetFrame != -1)
            {
                frame[i] = doors[i].targetFrame;
                doors[i].targetFrame = -1;
            }
        }
    }
}

static Instance *put_instance(Instance *instance, long id)
{
    Intro *intro = INSTANCE_FindIntro(level->streamUnitID, id);

    CHECK(intro != NULL);
    intro->instance = instance;
    intro->flags &= ~0x4000;
    *instance = (Instance){ .intro = intro, .object = &nothing, .introUniqueID = id, .currentStreamUnitID = level->streamUnitID, .position = intro->position, .next = list.first, .targetFrame = -1 };
    list.first = instance;

    return instance;
}

static int gate_is_shut(void)
{
    int i;

    for (i = 0; i < level->terrain->numBSPTrees; i++)
    {
        if (level->terrain->BSPTreeArray[i].ID == GATE_GROUP)
        {
            CHECK(((level->terrain->BSPTreeArray[i].flags & 0x1) == 0) == (frame[0] == GATE_SHUT));     /* what one sees is what stops him */
            return frame[0] == GATE_SHUT;
        }
    }

    CHECK(!"the gate");
    return 0;
}

/* the terrain of an upper door is neither drawn nor solid */
static int is_gone(int door)
{
    const int group = (door == NORTH_DOOR) ? PRIESTESS_NORTH_GROUP : PRIESTESS_SOUTH_GROUP;

    CHECK(level->terrain->BSPTreeArray[group].ID == group);

    return (level->terrain->BSPTreeArray[group].flags & 0x3) == 0x3;
}

/* The room loads with these variables in the save: those of the gate, the entrance and the fight. */
static void load_room(int gate, int seen, int fight, int wave)
{
    StreamUnit *unit = &StreamTracker.StreamList[0];
    long size, i;
    unsigned char *file = drm_save(&room, &size);

    CHECK(file != NULL);
    free(level);
    level = malloc((size_t)size);
    memcpy(level, file, (size_t)size);
    free(file);
    LOAD_RelocBinaryData((intptr_t *)level, size);
    unit->used = 2;
    unit->StreamUnitID = level->streamUnitID;
    unit->level = level;
    level->startUnitLoadedSignal = &loaded;
    level->startUnitMainSignal = &crossed;
    EVENT_Init();
    gameTrackerX = (GameTracker){ .playerInstance = &raziel, .instanceList = &list, .timeMult = 4096 };
    state_of(1)[0] = gate;
    state_of(3)[0] = seen;
    state_of(4)[0] = fight;
    state_of(4)[1] = wave;

    for (i = 0; i < level->numIntros; i++)
    {
        level->introList[i].flags |= 0x4000;        /* no object (LoadLevelObjects) */
    }

    list.first = NULL;
    raziel = (Instance){ .object = &nothing, .currentStreamUnitID = level->streamUnitID, .position = { 4000, 100, 0 } };
    put_instance(&her, PRIESTESS_ID);

    for (i = 0; i < COUNT(doors); i++)
    {
        put_instance(&doors[i], object[DOORS_AT + i].id);
        /* the save has the places of the gate and of the cells' doors */
        frame[i] = (gate + seen + fight == 0) ? 0 : (i == 0) ? GATE_SHUT : (i <= CELLS_SHOWN) ? 60 : 0;
    }

    EVENT_AddStreamToInstanceList(unit);
    answers = spectral = abilities = orderCount = calledCount = ticks = moves = stops = held = foesHeld = shotCount = 0;
    herLife = 1;
    loaded.flags = 1;
    run(1);
}

static void enter(int x, int y, int z)
{
    raziel.position = (Position){ x, y, z };
    crossed.flags = 1;
    run(30);
}

/* --- the scenarios --- */

static void test_prisoners(void)
{
    static const char *const objects[] = { "ronin", "wrshp", "knife", "stick", "human", "priests" };
    static const short places[][4] =
    {
        { PRIESTESS_SOUTH, 850, 0, 3200 }, { PRIESTESS_SOUTH + 1, 900, -800, 3200 }, { PRIESTESS_SOUTH + 2, 2240, -940, 3200 },
        { PRIESTESS_NORTH, 850, 6800, 3200 }, { PRIESTESS_NORTH + 1, 900, 7700, 3200 }, { PRIESTESS_NORTH + 2, 3400, 6900, 3200 },
        { PRIESTESS_NORTH + 3, 4850, 4900, 3200 }, { PRIESTESS_NORTH + 4, 4850, 1690, 3200 }
    };
    int seen[COUNT(objects)] = { 0 }, there[FOES + 1] = { 0 }, vampires = 0, i, j, k;
    const char *name;

    scenario = "the prisoners";
    make_room(0, NULL);
    called_story = 0;
    CHECK(priestess_fight(rooms, banks) && !room.bad && (called_story == 1));
    load_room(0, 0, 0, 0);

    for (i = 0; i < level->numIntros; i++)
    {
        Intro *intro = &level->introList[i];

        if (intro->flags & 0x8)
        {
            const long *command = (const long *)intro->data;
            int never = 0, hunts = 0, id = intro->UniqueID - PRIESTESS_PRISONERS;

            CHECK((id >= 0) && (id <= FOES) && (command != NULL));
            there[id]++;
            CHECK((strcmp(intro->name, "wrshp") == 0) || ((strcmp(intro->name, "ronin") == 0) && (id != FOES)));
            vampires += (strcmp(intro->name, "ronin") == 0);

            /* INICommand: a command and the count of its numbers, then the numbers */
            for (k = 0; (command[k] & 0xFFFF) != 0; k += 1 + (command[k] >> 16))
            {
                never |= ((command[k] & 0xFFFF) == 9);
                hunts |= ((command[k] & 0xFFFF) == 2) && (command[k + 1] == 11);
            }

            CHECK(never && hunts);
            CHECK((id != 0) || ((intro->position.x == -2300) && (intro->position.y == 700) && (intro->position.z == 7) && (intro->rotation.z == RONIN_TURN)));     /* the room's own */
            /* it looks at the middle, (500, 3400) */
            CHECK((rsin(intro->rotation.z) * (500 - intro->position.x) - rcos(intro->rotation.z) * (3400 - intro->position.y)) > 0);

            /* the game knows an object by its name and number too */
            for (j = 0; j < i; j++)
            {
                CHECK((strcmp(level->introList[j].name, intro->name) != 0) || (level->introList[j].intronum != intro->intronum));
            }
        }

        CHECK((strcmp(intro->name, "hunter") != 0) && (strcmp(intro->name, "vlgra") != 0));
    }

    for (i = 0; i <= FOES; i++)
    {
        CHECK(there[i] == 1);
    }

    CHECK(vampires == 7);

    for (name = (const char *)level->objectNameList; (unsigned char)*name != 255; name += 16)
    {
        for (k = 0; (k < COUNT(objects)) && (strcmp(name, objects[k]) != 0); k++)
        {
        }

        CHECK(k < COUNT(objects));
        seen[k]++;
    }

    for (k = 0; k < COUNT(objects); k++)
    {
        CHECK(seen[k] == 1);
    }

    scenario = "her places";
    CHECK(level->NumberOfPlanMarkers == COUNT(places));

    for (i = 0; i < COUNT(places); i++)
    {
        const PlanMkr *marker = &level->PlanMarkerList[i];

        CHECK((marker->id == (0x1000 | places[i][0])) && (marker->pos.x == places[i][1]) && (marker->pos.y == places[i][2]) && (marker->pos.z == places[i][3]));
    }
}

static void test_gate(void)
{
    int gate;

    scenario = "he can go out until he is in the middle";
    load_room(0, 0, 0, 0);
    enter(4000, 100, 0);
    run(300);
    CHECK(!gate_is_shut() && (moves == 0) && !held && (shotCount == 0));

    scenario = "nothing shuts in the other realm";
    spectral = 1;
    raziel.position = (Position){ 500, 100, 0 };
    run(300);
    CHECK(!gate_is_shut() && (moves == 0) && !held && (state_of(3)[0] == 0));

    scenario = "the gate shuts, and then her entrance goes on";
    spectral = 0;
    run(30);
    CHECK(gate_is_shut() && (state_of(1)[0] == 0) && (moves == 1) && (stops == 0) && held && (shotCount == 1) && (shot[0] == PATH_ID));
    run(30);
    CHECK((moves == 1) && (stops == 1) && (state_of(4)[0] == 0));

    scenario = "she is dead";
    load_room(1, 1, PRIESTESS_DEFEATED, 3);
    CHECK((herLife == -1) && !gate_is_shut());
    enter(4000, 100, 0);
    CHECK(!gate_is_shut() && (state_of(4)[0] == PRIESTESS_DEFEATED));
    raziel.position = (Position){ 500, 100, 0 };
    run(400);
    CHECK((orderCount == 0) && (calledCount == 1) && (called[0] == PRIESTESS_GUARD));

    scenario = "a save from before the fight, in which the switches worked";

    for (gate = 1; gate <= 3; gate++)
    {
        load_room(gate, 1, 0, 0);
        CHECK((herLife == 1) && (calledCount == 0) && !gate_is_shut() && (state_of(1)[0] == 0) && (state_of(3)[0] == 0));
    }

    scenario = "the guard is there until both doors are open";

    for (gate = 0; gate <= 3; gate++)
    {
        load_room(gate, gate != 0, gate != 0 ? PRIESTESS_DEFEATED : 0, 0);
        CHECK(calledCount == ((gate == 1) || (gate == 2)));
    }

    scenario = "he comes back to a fight that he left";
    load_room(0, 1, 4, 2);
    CHECK(!gate_is_shut() && (herLife == 1) && (state_of(3)[0] == 0) && (state_of(4)[0] == 0) && (state_of(4)[1] == 0) && (state_of(4)[2] == 0));

    for (gate = 1; gate <= CELLS_SHOWN; gate++)
    {
        CHECK(frame[gate] == 0);
    }

    raziel.position = (Position){ 500, 100, 0 };
    run(2);
    CHECK(gate_is_shut());
}

/* She answers after some frames, as in the game. */
static void answer(int which, int after)
{
    run(after);
    answers |= which;
    run(2);
}

static int open_cells(void)
{
    int open = 0, i;

    for (i = 0; i < CELLS_SHOWN; i++)
    {
        open |= (frame[i + 1] == 60) << i;
    }

    return open;
}

#define CELL(n)     (1 << ((n) - 1))

/* a short scene of one or more shots, from now to its end: it has these, and gives all back */
static void short_scene(const int *shots, int count, int longest)
{
    int i;

    CHECK(held && (shotCount == 1));

    for (i = 0; held; i++)
    {
        CHECK(i < longest);
        CHECK((state_of(4)[0] == 4) || (state_of(4)[0] == 5) || spectral);      /* the next step comes with the control */
        run(1);
    }

    CHECK(!foesHeld && (shotCount == count));

    for (i = 0; i < count; i++)
    {
        CHECK(shot[i] == PRIESTESS_CAMERAS + shots[i]);
    }
}

/* The waves with her first gallery in the south or in the north. `told`: the talk was already, and he saw her spell. */
static void fight(int north, int told)
{
    static const int spell[] = { 5, PRIESTESS_SPELL_GATHERS, PRIESTESS_SPELL_CASTS, PRIESTESS_SPELL_STRIKES, PRIESTESS_SPELL_SERVANT, PRIESTESS_STUN_BALCONY };
    static const int cells[2][WAVE_COUNT] = { { CELL(6), CELL(1), CELL(3) | CELL(4) | CELL(5) }, { CELL(6), CELL(4), CELL(6) | CELL(1) | CELL(2) } };
    static const int shots[2][WAVE_COUNT][3] = { { { 5 }, { 0 }, { 2, 3, 4 } }, { { 5 }, { 3 }, { 5, 0, 1 } } };        /* a cell's camera has its number less 1 */
    static const int foes[WAVE_COUNT] = { 1, 2, 3 };
    int side = 0, wave, i, from, moved, order = 1;

    load_room(0, 0, 0, 0);
    state_of(4)[3] = state_of(4)[4] = (short)told;
    herTime = 0;
    raziel.position = (Position){ 500, 100, 0 };
    run(1 + ENTRANCE - 3);
    CHECK((orderCount == 0) && (state_of(PRIESTESS_TALK_EVENT)[1] == 0) && held);       /* longer than her walk */

    run(10);
    CHECK((orderCount == 1) && (orders[0] == PRIESTESS_SIGNAL) && (state_of(4)[0] == 2) && held);        /* the camera shows her while she points */
    run(50);
    CHECK((state_of(PRIESTESS_TALK_EVENT)[1] == !told) && (state_of(4)[3] == 1) && (state_of(4)[0] == 4));
    CHECK(held);                                /* until the first cell is open */

    for (wave = 0; wave < WAVE_COUNT; wave++)
    {
        const int at = (wave == 0) ? 0 : ((wave == 1) ? north : !north), stun = 6 + ((wave == 0) ? 0 : 1 + at);

        run(200);
        CHECK((orderCount == order) && (open_cells() == 0) && (held == (wave == 0)));       /* the script waits for her */
        from = calledCount;
        moved = moves;
        shotCount = 0;
        side = (wave == 0) ? 0 : at ? PRIESTESS_NORTH : PRIESTESS_SOUTH;
        answers |= side;
        spectral = 1;
        answer(PRIESTESS_SIGNALLED, 5);
        CHECK((held == (wave == 0)) && (calledCount == from));              /* nor in the other realm */
        spectral = 0;
        run(5);
        CHECK(held && (open_cells() == 0));                                 /* he sees them shut first */
        run(8);
        CHECK((calledCount == from + foes[wave]) && (moves == moved + 1) && foesHeld);
        CHECK(open_cells() == cells[north][wave]);

        for (i = from; i < calledCount; i++)
        {
            Intro *in = INSTANCE_FindIntro(level->streamUnitID, called[i]);
            int k, near = 0;

            /* each one is behind a door of its wave: the test's doors have no places, so by the room's */
            static const short cell[CELLS_SHOWN][2] = { { 500, -100 }, { 3000, 900 }, { 3000, 5900 }, { 500, 6900 }, { -2000, 5900 }, { -2000, 900 } };

            for (k = 0; k < CELLS_SHOWN; k++)
            {
                near |= (cells[north][wave] & (1 << k)) && (abs(in->position.x - cell[k][0]) < 700) && (abs(in->position.y - cell[k][1]) < 800);
            }

            CHECK(near);
        }

        CHECK(orderCount == order);             /* they are there before her bolts */

        if ((wave == 0) && !told)
        {
            short_scene(spell, COUNT(spell), 260);
            /* the bolt arrives 82 ticks after the order. Then he sees her servant, and then her trance starts. */
            CHECK((herTime - orderTime[order] > 82 + 20) && (ticks - herTime > 30));
            herTime = 0;
        }
        else
        {
            short_scene(shots[north][wave], (wave == 2) ? 3 : 1, 100);
        }

        CHECK((herTime == 0) && (state_of(4)[4] == 1));
        CHECK((orderCount == order + 1) && (orders[order] == PRIESTESS_CAST) && (orderTime[order] - calledTime[from] >= 60));
        CHECK((stops == moves) && (open_cells() == cells[north][wave]));
        run(500);
        CHECK((orderCount == order + 1) && (open_cells() == cells[north][wave]) && !held);  /* as long as he needs */
        CHECK(gate_is_shut() && (herLife == 1));

        shotCount = 0;
        spectral = 1;
        answer(PRIESTESS_ALONE, 1);
        CHECK(!held);
        spectral = 0;
        run(5);
        CHECK(held && (orderCount == order + 1));       /* one sees the barrier before it falls */
        short_scene(&stun, 1, 80);
        CHECK((orderCount == order + 2) && (orders[order + 1] == PRIESTESS_WAKE) && (ticks - orderTime[order + 1] > 30));
        run(100);
        CHECK((orderCount == order + 2) && !held);      /* she waits for him */
        order += 2;

        if (wave < WAVE_COUNT - 1)
        {
            /* a spear from the hall: the doors stay open, because he can be in a cell */
            answer(PRIESTESS_HURT, 1);
            run(100);
            CHECK((orderCount == order) && (open_cells() == cells[north][wave]));
            raziel.position.z = 3200;
            run(2);
            CHECK(open_cells() == 0);
            run(70);
            CHECK(stops == moves);
            raziel.position.z = 0;
            answers &= ~(PRIESTESS_SOUTH | PRIESTESS_NORTH);
        }
    }

    scenario = "her end";
    answer(PRIESTESS_HURT, 1);
    CHECK((orders[orderCount - 1] == PRIESTESS_FLEE) && (orderCount == order + 1) && (calledCount == 6));
    run(500);
    CHECK((herLife == 1) && (state_of(1)[0] == 0));     /* the switches need 1 */
    spectral = 1;                                       /* she would not hear it there */
    answer(PRIESTESS_GAVE_UP, 1);
    run(100);
    CHECK((state_of(PRIESTESS_SOUTH_EVENT)[1] == 0) && (state_of(PRIESTESS_NORTH_EVENT)[1] == 0));
    spectral = 0;
    run(100);
    CHECK((state_of(PRIESTESS_SOUTH_EVENT)[1] == (side == PRIESTESS_SOUTH)) && (state_of(PRIESTESS_NORTH_EVENT)[1] == (side == PRIESTESS_NORTH)));
    CHECK((state_of(4)[0] == PRIESTESS_DEFEATED) && (state_of(1)[0] == 1));
    run(500);
    CHECK((orderCount == order + 1) && (calledCount == 6) && (herLife == 1));      /* the rest is the scene's */
}

static void test_fight(void)
{
    scenario = "the south gallery first";
    fight(0, 0);
    scenario = "the north gallery first, after a death";
    fight(1, 1);

    scenario = "his health ends in the talk: he can go on, and the first wave waits for him";
    load_room(0, 0, 0, 0);
    raziel.position = (Position){ 500, 100, 0 };
    run(200);
    spectral = 1;
    run(500);
    CHECK((orderCount == 1) && !held && (state_of(4)[0] == 4) && (calledCount == 0));
    raziel.position = (Position){ 4000, 100, 0 };

    scenario = "his health ends while the cell opens";
    spectral = 0;
    shotCount = 0;
    answers = PRIESTESS_SIGNALLED;
    run(30);
    CHECK(held && foesHeld);
    spectral = 1;
    run(300);
    CHECK(!held && foesHeld && (orderCount == 2) && (state_of(4)[0] == 10));
    spectral = 0;
    run(3);
    CHECK(!foesHeld && (orderCount == 2) && (orders[1] == PRIESTESS_CAST) && (state_of(4)[0] == 5));

    scenario = "he comes in from the other realm";
    load_room(0, 0, 0, 0);
    spectral = 1;
    raziel.position = (Position){ 500, 100, 0 };
    run(500);
    CHECK((state_of(3)[0] == 0) && (state_of(4)[0] == 0) && (state_of(4)[3] == 0));
    spectral = 0;
    run(ENTRANCE + 70);
    CHECK(state_of(PRIESTESS_TALK_EVENT)[1] == 1);
}

/* Each switch opens its own door, in any order, also after a save. A save from before that has the south one first. */
static void test_switches(void)
{
    static const struct { const char *name; int first, reload; } row[] =
    {
        { "the south switch first", 6, 0 }, { "the north switch first", 7, 0 },
        { "a save after the south switch", 6, 1 }, { "a save after the north switch", 7, 1 }
    };
    int i, own;

    for (i = 0; i < COUNT(row); i++)
    {
        const int first = row[i].first, second = 6 + 7 - first;
        const int door = (first == 6) ? SOUTH_DOOR : NORTH_DOOR, other = NORTH_DOOR + SOUTH_DOOR - door;

        scenario = row[i].name;
        load_room(1, 1, PRIESTESS_DEFEATED, 3);
        run(100);
        CHECK((moves == 0) && (frame[door] == 0) && (frame[other] == 0));
        state_of(first)[1] = 1;
        run(2);
        CHECK((moves == 1) && (stops == 0) && (state_of(1)[0] == 2) && (frame[door] == 60) && (frame[other] == 0));
        CHECK(!is_gone(door) && !is_gone(other));      /* one sees how it lifts */
        run(100);
        CHECK(is_gone(door) && !is_gone(other));
        CHECK((moves == 1) && (stops == 1) && (state_of(1)[0] == 2));

        if (row[i].reload)
        {
            own = state_of(first)[0];
            load_room(2, 1, PRIESTESS_DEFEATED, 3);
            CHECK(calledCount == 1);        /* the guard, for the other one */
            state_of(first)[0] = own;
            state_of(first)[1] = 1;
            run(100);
            CHECK((moves == 0) && (state_of(1)[0] == 2));
        }

        state_of(second)[1] = 1;
        run(100);
        CHECK((moves == stops) && (state_of(1)[0] == 3) && (frame[other] == 60) && is_gone(other));
        CHECK(moves == (row[i].reload ? 1 : 2));
    }

    scenario = "an older save after the south switch";
    load_room(2, 1, PRIESTESS_DEFEATED, 3);
    state_of(6)[1] = 1;
    run(100);
    CHECK((moves == 0) && (state_of(1)[0] == 2));
    state_of(7)[1] = 1;
    run(100);
    CHECK((moves == 1) && (state_of(1)[0] == 3) && (frame[NORTH_DOOR] == 60));

    scenario = "nothing opens before her defeat, or again";

    for (i = 0; i <= 3; i += 3)
    {
        load_room(i, 1, (i == 0) ? 0 : PRIESTESS_DEFEATED, 3);
        state_of(6)[1] = state_of(7)[1] = 1;
        run(100);
        CHECK((moves == 0) && (state_of(1)[0] == i));
    }
}

static void test_refusals(void)
{
    static const struct { const char *name; int without; const char *gone; } rows[] =
    {
        { "no Priestess", 0, "priests1" }, { "no gate", 0, "spldum10" }, { "no door of the last cell", 0, "spldum6" },
        { "no camera for the gate", 0, "campath1" }, { "no target for it", 0, "campath2" },
        { "no ronin", 0, "ronin1" }, { "no villager", 0, "vlgra1" }, { "no hunter", 0, "hunter1" }, { "a list without the hunter", 0, "hunter" },
        { "another entrance", 3, NULL }, { "another upper door", 6, NULL }
    };
    int i;

    for (i = 0; i < COUNT(rows); i++)
    {
        scenario = rows[i].name;
        make_room(rows[i].without, rows[i].gone);
        CHECK(!priestess_fight(rooms, banks));
    }

    scenario = "huba4 has no scene with the door";
    make_room(0, NULL);
    make_donor(-7);
    CHECK(!priestess_fight(rooms, banks));
}

int main(void)
{
    int i;

    test_prisoners();
    test_gate();
    test_fight();
    test_switches();
    test_refusals();
    drm_free(&room);
    drm_free(&rooms[HUBA4]);

    for (i = 0; i < UNDERCITY_FILES; i++)
    {
        free(banks[i].snf);
        free(banks[i].smf);
    }

    free(level);

    return 0;
}
