/*
 * -uncut: the Priestess' fight in the Lost Levels' Undercity (undrct17). The room's script leads her with orders, and
 * waits for her answers (uncut_priestess_scene.c).
 *
 * She points, and the script opens the cells of a wave. She sends a bolt to each enemy of the wave: her servants have
 * double health and blows. While one of them lives she is in a trance behind a barrier. When all are dead, the script
 * lets the barrier fall, and one hit of any weapon hurts her. Then she vanishes as Kain does, and appears on a
 * gallery beside the hall. After the third hit she runs to the door of that gallery and beats on it. There the scene
 * of her end starts (uncut_priestess_story.c). Her voice is in uncut_priestess_voice.c.
 *
 * The retail game has no code for her object, priests. Her steps, the orders and most of the answers are those of the
 * February 16, 1999 prototype's module. This port adds the bolts, the barrier, the stun, the three hits, the teleport
 * and the order of the clips at the door.
 *
 * In the hall no glyph works but the plane shift, and a soul that nobody eats ends by itself (uncut_spirit.c).
 *
 * Called from MonsterTranslateAnim (MONAPI.c), MON_DamageEffect (MONSTER.c) and RazielQuery (RAZIEL.c) (fixups), and from
 * uncut_possession.c, uncut_spirit.c and music_change.c.
 */
#include "uncut_force.h"
#include "uncut_possession.h"
#include "uncut_priestess.h"
#include "uncut_priestess_voice.h"
#include "uncut_reaver.h"
#include "Game/FX.h"
#include "Game/INSTANCE.h"
#include "Game/MATH3D.h"
#include "Game/MEMPACK.h"
#include "Game/MONSTER/HUMAN.h"
#include "Game/MONSTER/MONAPI.h"
#include "Game/MONSTER/MONLIB.h"
#include "Game/MONSTER/MONMSG.h"
#include "Game/MONSTER/MONSTER.h"
#include "Game/PHYSOBS.h"
#include "Game/PLAN/PLANAPI.h"
#include "Game/SAVEINFO.h"
#include "Game/SOUND.h"
#include "Game/STATE.h"
#include "Game/STREAM.h"
#include "port_options.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern GameTracker gameTrackerX;

#define PRIESTESS_TYPE      0x12008     /* MonsterAttributes.whatAmI */
#define CLIPS               17
#define CLIP_TURNS          12          /* she turns to the one who stands behind her. She ends with her back to where she looked. */
#define CLIP_TURNED         13          /* and these two start so */
#define CLIP_STUN           14          /* no list of her object has it */

/* mvFlags */
#define SCRIPTED            0x4
#define IS_DEAD             0x200
#define IS_DYING            0x200000
#define WALKS               0x40000
#define NEVER_HEALS         0x2000

#define CLIP_ENDED          0x10        /* Instance.flags2 */
#define NEVER_SAVED         0x20000     /* Instance.flags2, as INICommand 9 sets it */
#define JUMPS               0x20000000  /* the frame in which Kain has his new place */

/* places in MonsterAttributes.auxAnimList */
enum
{
    ANIM_HANDS_UP,
    ANIM_END_RUN,
    ANIM_KNOCK,
    ANIM_LOOK_BACK,
    ANIM_RUN = 6,
    ANIM_SNAP_OUT = 8,
    ANIM_SIGNAL,
    ANIM_GATHER,
    ANIM_CAST,
    ANIM_TRANCE
};

/* what she does. From TURNS_TO_RUN on it is her escape, which only her death ends. */
enum
{
    STANDS,
    IS_HIT,
    VANISHES,
    IS_AWAY,
    APPEARS,
    SIGNALS,
    GATHERS,
    CASTS,
    SENDS_BOLTS,
    IN_TRANCE,
    STUNNED,
    TURNS_TO_RUN,
    RUNS_AWAY,
    ENDS_RUN,
    KNOCKS,
    LOOKS_BACK,
    PLEADS
};

/* MonsterAttributes.tunData of her object */
typedef struct
{
    short doors[2];                     /* plan markers of the prototype, which no room has */
    short runEnds;                      /* this near to the door */
    short stepBack;
    short givesUp;                      /* when Raziel is this near. Here a scene decides */
    short signalFrame;
    short castFrame;
} PriestessTune;

typedef struct
{
    short step;
    short barrier;                      /* it is up */
    short ledge;                        /* PRIESTESS_SOUTH or _NORTH, or 0: her balcony */
    short way;                          /* the place that she runs to */
    long stepTime;                      /* the next bolt, or the end of this step */
    long blowTime;                      /* the next blow that one hears */
    PriestessVoice voice;
} PriestessVars;

/* A wave has three. The rest is for monsters that the script does not know. */
#define MAX_SERVANTS        6

enum { SERVANT_NONE, SERVANT_CHOSEN, SERVANT_WAITS, SERVANT_FLIES, SERVANT_POSSESSED };

static struct
{
    long id;                            /* introUniqueID */
    long bolt;
    long flight;                        /* the time in the air, in GameTracker.timeMult */
    int state;
} servant[MAX_SERVANTS];

#define BOLT_TYPE           7
#define BOLT_SEGMENT        1
#define BOLT_FLIGHT         (30 * 4096) /* in GameTracker.timeMult */
#define BOLT_GAP            130         /* ms from one bolt to the next */

#define SIGN_FRAME          13          /* her arm goes up */

#define HITS                3
#define HIT_MS              TICKS(15)   /* from a hit until she vanishes, as Kain */
#define PLEASE_MS           TICKS(44)   /* from "No!" to "Please!", as in the disc's voice */
#define RUN_MS              3000        /* the longest part of the way takes 1700 */
#define WAY_NEAR            300         /* a corner of the way */

#define FADE                30          /* frames to vanish, to be away and to appear, as Kain's */
#define FADE_MS             (FADE * 33)

#define BARRIER_COLOR       0x202080    /* blue, green, red */
#define BLOW_COLOR          0xA0A0FF
#define GLOW_MS             300
#define CLANG_SFX           21          /* the bosses' sound of a blow without damage. Raziel's bank has it. */
#define BOLT_SFX            11          /* as Raziel's force shot. His bank has it too. */

/* Raziel's modes on a floor: he stands, walks, sneaks, runs, turns, fights or picks something up. The others are
 * jumps, walls, throws, grabs, hits that he takes and his look around. */
#define ON_FLOOR            0x3204A07

/* --- helpers --- */

static PriestessTune *tune_of(Instance *instance)
{
    return (PriestessTune *)((MonsterAttributes *)instance->data)->tunData;
}

static PriestessVars *vars_of(Instance *instance)
{
    return (PriestessVars *)((MonsterVars *)instance->extraData)->extraVars;
}

static int near(Position *a, Position *b, int distance)
{
    return MATH3D_LengthXY(a->x - b->x, a->y - b->y) < distance;
}

/* a place of a gallery (PRIESTESS_PLACE): 1, or 0 for one that the room does not have */
static int place_of(Instance *instance, int ledge, int place, Position *at)
{
    return PLANAPI_FindNodePositionInUnit(STREAM_GetStreamUnitWithID(instance->currentStreamUnitID), at, PRIESTESS_PLACE(ledge, place), 5);
}

/* --- her servants --- */

static int is_dead(Instance *instance)
{
    return (((MonsterVars *)instance->extraData)->mvFlags & (IS_DEAD | IS_DYING)) != 0;
}

/* the living monster with this ID, also one that the other realm hides */
static Instance *find_monster(long id)
{
    Instance *instance = INSTANCE_Find(id);

    return ((instance != NULL) && (instance->extraData != NULL) && !is_dead(instance)) ? instance : NULL;
}

int port_uncut_in_priestess_hall(const Instance *instance)
{
    return port_has_flag("-uncut") && (instance != NULL) && (instance->currentStreamUnitID == PRIESTESS_HALL);
}

int port_uncut_priestess_servant(Instance *instance)
{
    int i;

    for (i = 0; i < MAX_SERVANTS; i++)
    {
        if ((servant[i].state == SERVANT_POSSESSED) && (servant[i].id == instance->introUniqueID) && !is_dead(instance))
        {
            return 1;
        }
    }

    return 0;
}

/* each living monster of her room, a human or a vampire */
static void choose_servants(Instance *instance)
{
    Instance *i;
    int count = 0;

    memset(servant, 0, sizeof(servant));

    for (i = gameTrackerX.instanceList->first; (i != NULL) && (count < MAX_SERVANTS); i = i->next)
    {
        MonsterAttributes *attributes = (MonsterAttributes *)i->data;

        if ((i != instance) && (i != gameTrackerX.playerInstance) && (i->currentStreamUnitID == instance->currentStreamUnitID) &&
            (attributes != NULL) && (attributes->magicnum == MAGIC_MONSTER) && (attributes->whatAmI & 0xA) &&
            (find_monster(i->introUniqueID) == i))
        {
            servant[count].id = i->introUniqueID;
            servant[count++].state = SERVANT_CHOSEN;
        }
    }
}

static int servants_in(int first, int last)
{
    int count = 0;
    int i;

    for (i = 0; i < MAX_SERVANTS; i++)
    {
        count += (servant[i].state >= first) && (servant[i].state <= last);
    }

    return count;
}

/* The dead are free again. A bolt whose target is dead goes out by itself. */
static void free_the_dead(void)
{
    int i;

    for (i = 0; i < MAX_SERVANTS; i++)
    {
        if (((servant[i].state == SERVANT_POSSESSED) || (servant[i].state == SERVANT_CHOSEN)) && (find_monster(servant[i].id) == NULL))
        {
            servant[i].state = SERVANT_NONE;
        }
    }
}

/* --- her bolts --- */

/* A bolt has no matrices in its first frame, and nothing has them in the other realm. ExecuteGravitate reads those of
 * both without a check. */
static void bolt_process(Instance *bolt, GameTracker *gameTracker)
{
    PhysObData *Data = (PhysObData *)bolt->extraData;
    Instance *target;
    int arrived;
    int i;

    for (i = 0; (i < MAX_SERVANTS) && ((servant[i].bolt != bolt->introUniqueID) || (servant[i].state == SERVANT_NONE)); i++)
    {
    }

    target = (i < MAX_SERVANTS) ? find_monster(servant[i].id) : NULL;

    if (target == NULL)
    {
        Data->Mode &= ~0x4000;

        if (i < MAX_SERVANTS)
        {
            servant[i].state = SERVANT_NONE;
        }

        INSTANCE_KillInstance(bolt);
        return;
    }

    if ((bolt->matrix == NULL) || (target->matrix == NULL) || (gameTrackerX.timeMult == 0))
    {
        return;
    }

    if (servant[i].state == SERVANT_WAITS)
    {
        INSTANCE_Post(bolt, 0x800010, SetObjectThrowData(target, NULL, THROW_TYPE_TARGET, THROW_SPIN_TYPE_NONE, 1, 0, 0, 0));
        port_uncut_absorb(bolt, BOLT_FLIGHT, target, 1);
        servant[i].state = SERVANT_FLIES;
    }

    /* The game counts its steps in frames, as long as the first one. A frame of a skipped scene (cutscene_hooks.c) is
     * much shorter. The last step removes the bolt. */
    servant[i].flight += gameTrackerX.timeMult;
    arrived = servant[i].flight >= BOLT_FLIGHT;
    Data->Step = arrived ? Data->Steps - 1 : (short)(((servant[i].flight >> 8) * (Data->Steps - 1)) / (BOLT_FLIGHT >> 8));

    ProcessPhysicalObject(bolt, gameTracker);

    if (arrived)
    {
        INSTANCE_Post(target, 0x100001A, 1);
        servant[i].state = SERVANT_POSSESSED;
    }
}

/* the next bolt */
static void send_bolt(Instance *instance)
{
    Instance *bolt;
    int i;

    for (i = 0; (i < MAX_SERVANTS) && (servant[i].state != SERVANT_CHOSEN); i++)
    {
    }

    if (i == MAX_SERVANTS)
    {
        return;
    }

    bolt = PHYSOB_BirthProjectile(instance, BOLT_SEGMENT, BOLT_TYPE)->birthInstance;

    if (bolt == NULL)
    {
        servant[i].state = SERVANT_NONE;
    }
    else
    {
        bolt->processFunc = bolt_process;
        bolt->flags2 |= STAYS_AWAKE;
        servant[i].bolt = bolt->introUniqueID;
        servant[i].state = SERVANT_WAITS;
        SOUND_Play3dSound(&instance->position, BOLT_SFX, 0, (i == 0) ? 120 : 80, HEARD_FAR);
    }
}

/* --- her barrier --- */

static void barrier(Instance *instance, int up)
{
    static Position middle = { 0, 0, 0xE0 };
    PriestessVars *vars = vars_of(instance);

    if (vars->barrier != up)
    {
        vars->barrier = up;

        if (up)
        {
            priestess_hum_rises(instance, &vars->voice);
            FX_StartFField(instance, 0x122, &middle, 0x80, 0x20, 0x40, BARRIER_COLOR);
        }
        else
        {
            FX_EndFField(instance);
            priestess_voice(instance, &vars->voice, 0);     /* the hum ends before her cry starts */
        }
    }
}

/* A blow without damage, as with the retail bosses (KAIN_DamageEffect). One blow can send more than one message. */
static void shrug_off(Instance *instance)
{
    PriestessVars *vars = vars_of(instance);
    long color = BLOW_COLOR;

    if (MON_GetTime(instance) >= vars->blowTime)
    {
        vars->blowTime = MON_GetTime(instance) + GLOW_MS;
        SOUND_Play3dSound(&instance->position, CLANG_SFX, 650, 80, HEARD_NEAR);

        if (vars->barrier)
        {
            FXGlowEffect *glow = FX_DoInstanceOneSegmentGlow(instance, 1, &color, 1, 1200, 250, 250);

            if (glow != NULL)
            {
                glow->lifeTime = GLOW_MS;
            }
        }
    }
}

/* --- her teleport --- */

/* From her balcony she goes to the gallery that is farther from Raziel, by Kain's rule
 * (KAIN_FindFarthestMarkerPosition), and from there to the other one. */
static int next_ledge(Instance *instance, int ledge)
{
    Position *raziel = &gameTrackerX.playerInstance->position;
    Position south, north;

    if ((ledge == 0) && place_of(instance, PRIESTESS_SOUTH, 0, &south) && place_of(instance, PRIESTESS_NORTH, 0, &north))
    {
        return near(raziel, &south, MATH3D_LengthXY(raziel->x - north.x, raziel->y - north.y)) ? PRIESTESS_NORTH : PRIESTESS_SOUTH;
    }

    return (ledge == PRIESTESS_SOUTH) ? PRIESTESS_NORTH : PRIESTESS_SOUTH;
}

/* KAIN_Teleport, at the end of its pause. She looks at the hall. */
static void jump(Instance *instance)
{
    PriestessVars *vars = vars_of(instance);
    Position at;

    vars->ledge = next_ledge(instance, vars->ledge);

    if (place_of(instance, vars->ledge, 0, &at))
    {
        instance->position = instance->oldPos = at;
        instance->rotation.z = (vars->ledge == PRIESTESS_SOUTH) ? 2048 : 0;
        instance->flags2 |= JUMPS;
    }
}

/* --- what the script and Raziel do to her --- */

/* the clip that plays shows her with her back to where she looks */
static int body_is_turned(Instance *instance)
{
    const G2AnimSection *section = &instance->anim.section[0];

    return (section->keylistID == CLIP_TURNED) || (section->keylistID == CLIP_STUN) ||
        ((section->keylistID == CLIP_TURNS) && (section->elapsedTime > 0));
}

/* Such a clip has a half turn, so she turns against it. The pose that the new clip starts from
 * (G2AnimSection_InterpToKeylistAtTime) turns too, or she would whirl round. Her hips have the turn. */
static void turn_round(Instance *instance)
{
    G2AnimInterpInfo *blend = instance->anim.section[0].interpInfo;

    instance->rotation.z = (instance->rotation.z + 2048) & 0xFFF;

    if ((blend != NULL) && (blend->stateBlockList != NULL))
    {
        G2AnimQuatInfo *hips = &blend->stateBlockList->quatInfo[1];
        G2Quat from = hips->srcQuat;

        hips->srcQuat.x = -from.y;
        hips->srcQuat.y = from.x;
        hips->srcQuat.z = from.w;
        hips->srcQuat.w = -from.z;

        /* destTrans is the way from srcTrans */
        hips->destTrans.x += 2 * hips->srcTrans.x;
        hips->destTrans.y += 2 * hips->srcTrans.y;
        hips->srcTrans.x = -hips->srcTrans.x;
        hips->srcTrans.y = -hips->srcTrans.y;
    }
}

static void set_step(Instance *instance, int step)
{
    /* mode 1 plays the clip one time, 2 repeats it, and 0 leaves the clip that plays */
    static const struct { char anim, mode; } clips[] =
    {
        [IS_HIT] = { ANIM_SNAP_OUT, 1 }, [SIGNALS] = { ANIM_SIGNAL, 1 }, [GATHERS] = { ANIM_GATHER, 1 }, [CASTS] = { ANIM_CAST, 1 },
        [IN_TRANCE] = { ANIM_TRANCE, 2 }, [RUNS_AWAY] = { ANIM_RUN, 2 }, [ENDS_RUN] = { ANIM_END_RUN, 1 },
        [KNOCKS] = { ANIM_KNOCK, 2 }, [LOOKS_BACK] = { ANIM_LOOK_BACK, 1 }, [PLEADS] = { ANIM_HANDS_UP, 2 }
    };
    MonsterAttributes *attributes = (MonsterAttributes *)instance->data;
    PriestessVars *vars = vars_of(instance);
    int turned = body_is_turned(instance);

    vars->step = step;

    if (clips[step].mode != 0)
    {
        MON_PlayAnimFromList(instance, attributes->auxAnimList, clips[step].anim, clips[step].mode);
    }
    else if ((step == STANDS) || (step == APPEARS) || (step == TURNS_TO_RUN))
    {
        MON_PlayAnimID(instance, attributes->idleList->anim, 2);
    }

    switch (step)
    {
    case IS_HIT:
        vars->stepTime = MON_GetTime(instance) + HIT_MS;
        break;
    case VANISHES:
        MON_StartSpecialFade(instance, 4096, FADE);
        SOUND_Play3dSound(&instance->position, PRIESTESS_VANISH_SFX, 0, 90, HEARD_FAR);
        vars->stepTime = MON_GetTime(instance) + 33 + FADE_MS;
        break;
    case IS_AWAY:
        vars->stepTime = MON_GetTime(instance) + FADE_MS;
        break;
    case APPEARS:
        jump(instance);
        MON_StartSpecialFade(instance, 0, FADE);
        SOUND_Play3dSound(&instance->position, PRIESTESS_APPEAR_SFX, 0, 90, HEARD_FAR);
        vars->stepTime = MON_GetTime(instance) + 33 + FADE_MS;
        break;
    case IN_TRANCE:
        barrier(instance, 1);
        break;
    case STUNNED:
        MON_PlayAnimID(instance, CLIP_STUN, 2);
        barrier(instance, 0);
        priestess_cry(instance, &vars->voice, PRIESTESS_CRY_ALONE, 0);
        break;
    case TURNS_TO_RUN:
        priestess_cry(instance, &vars->voice, PRIESTESS_CRY_RUNS, TICKS(1));        /* after that of the hit */
        break;
    case RUNS_AWAY:
        vars->stepTime = MON_GetTime(instance) + RUN_MS;
        break;
    case KNOCKS:
        ((MonsterVars *)instance->extraData)->auxFlags |= PRIESTESS_AT_DOOR;
        priestess_cry(instance, &vars->voice, PRIESTESS_CRY_KNOCKS, 0);
        break;
    case LOOKS_BACK:
        priestess_cry(instance, &vars->voice, PRIESTESS_CRY_NO, 0);
        priestess_cry(instance, &vars->voice, PRIESTESS_CRY_PLEASE, PLEASE_MS);
        break;
    }

    if (body_is_turned(instance) != turned)
    {
        turn_round(instance);
    }
}

/* 0 for an element (its bit in MonsterVars.damageType) that does nothing to her */
static int hurts(Instance *instance, long element)
{
    MonsterSubAttributes *sub = ((MonsterVars *)instance->extraData)->subAttr;

    switch (element)
    {
    case DAMAGE_WATER:
        return sub->waterVuln;
    case DAMAGE_FIRE:
        return sub->fireVuln;
    case DAMAGE_SUNLIGHT:
        return sub->sunVuln;
    case DAMAGE_SOUND:
        return sub->soundVuln;
    }

    return 1;
}

/* One hit for each wave. The scene at the end needs her alive: she keeps one point. */
static void hurt(Instance *instance)
{
    MonsterVars *mv = (MonsterVars *)instance->extraData;
    PriestessVars *vars = vars_of(instance);

    if (vars->step != STUNNED)
    {
        shrug_off(instance);
        return;
    }

    vars->blowTime = MON_GetTime(instance) + HIT_MS + 2 * FADE_MS;      /* until she is away */
    mv->auxFlags |= PRIESTESS_HURT;
    mv->hitPoints -= mv->maxHitPoints / HITS;
    priestess_cry(instance, &vars->voice, PRIESTESS_CRY_HURT, 0);

    if (mv->hitPoints > 0)
    {
        set_step(instance, IS_HIT);
    }
    else
    {
        mv->hitPoints = 1;
        set_step(instance, STANDS);
    }
}

/* She takes the hits, and what a script sends. Nothing else moves her: she would fall off the balcony, and the script
 * would wait for her. So no throw, no grab and no force has an effect. */
static void read_messages(Instance *instance)
{
    MonsterVars *mv = (MonsterVars *)instance->extraData;
    const int step = vars_of(instance)->step, bleeds = (step == STUNNED) || (step == IS_HIT);      /* the blow comes before its effect */
    Message *message;

    while ((message = DeMessageQueue(&mv->messageQueue)) != NULL)
    {
        switch (message->ID)
        {
        case 0x1000000:
            /* the plain force has no power */
            if (((evMonsterHitData *)message->Data)->power > 0)
            {
                hurt(instance);
            }

            break;
        case 0x100001F:
        case 0x1000021:
            if (hurts(instance, ((evMonsterHitData *)message->Data)->power) != 0)
            {
                hurt(instance);
            }

            break;
        case 0x100000C:
            if (hurts(instance, message->Data) != 0)
            {
                hurt(instance);
            }

            break;
        case 0x1000019:
            hurt(instance);
            break;
        case 0x400000:
            if (bleeds)
            {
                MON_DefaultMessageHandler(instance, message);
            }
            else if (instance->fadeValue == 0)
            {
                SVector at = ((evFXHitData *)message->Data)->location;

                FX_MakeHitFX(&at);
            }

            break;
        case 0x40003:
        case 0x4000C:
        case 0x4000D:
        case 0x4000F:
        case 0x40010:
        case 0x40016:
        case 0x40017:
            MON_DefaultMessageHandler(instance, message);
            break;
        case 0x8000008:
        {
            int turned = body_is_turned(instance);

            MON_DefaultMessageHandler(instance, message);

            if (body_is_turned(instance) != turned)
            {
                turn_round(instance);
            }

            break;
        }
        }
    }
}

static void PRIESTS_Message(Instance *instance, unsigned long message, unsigned long data)
{
    static const short steps[] =
    {
        [PRIESTESS_SIGNAL] = SIGNALS, [PRIESTESS_CAST] = GATHERS, [PRIESTESS_WAKE] = STUNNED,
        [PRIESTESS_FLEE] = TURNS_TO_RUN, [PRIESTESS_PLEAD] = LOOKS_BACK
    };
    PriestessVars *vars = vars_of(instance);

    /* The glyphs, and Raziel who circles her. On a walk she would read them (MON_Wander). */
    switch (message)
    {
    case 0x40009:
    case 0x80001:
    case 0x80002:
    case 0x80003:
    case 0x80004:
    case 0x80005:
    case 0x80006:
    case 0x80008:
        return;
    }

    if (message != 0x1000017)
    {
        MonsterMessage(instance, message, data);
        return;
    }

    /* An order in her teleport would leave her half seen, and one in the escape would break it. Only at the door she pleads. */
    if ((data >= sizeof(steps) / sizeof(steps[0])) || (steps[data] == 0) || is_dead(instance) ||
        ((vars->step >= IS_HIT) && (vars->step <= APPEARS)) ||
        ((vars->step == KNOCKS) != (data == PRIESTESS_PLEAD)) || ((vars->step >= TURNS_TO_RUN) && (vars->step != KNOCKS)))
    {
        return;
    }

    if (instance->currentMainState != MONSTER_STATE_IDLE)
    {
        MON_SwitchStateDoEntry(instance, MONSTER_STATE_IDLE);
    }

    ((MonsterVars *)instance->extraData)->auxFlags &= ~PRIESTESS_ANSWERS;
    set_step(instance, steps[data]);
}

/* A script's stop would drop him from a jump or a wall, and break off a throw. In a fall he keeps the mode that he
 * had before, but no floor. */
static int raziel_can_stop(void)
{
    Instance *raziel = gameTrackerX.playerInstance;

    return (raziel->tface != NULL) && ((INSTANCE_Query(raziel, queryMode) & ~ON_FLOOR) == 0);
}

/* Raziel never finds her stunned, or without an enemy, so he cannot grab her */
static uintptr_t PRIESTS_Query(Instance *instance, unsigned long query)
{
    uintptr_t ret;

    if (query == querySpecialInfo)
    {
        ret = (((MonsterVars *)instance->extraData)->auxFlags & PRIESTESS_ANSWERS) | vars_of(instance)->ledge;

        return raziel_can_stop() ? ret : (ret & ~PRIESTESS_CUES);
    }

    ret = MonsterQuery(instance, query);

    if ((query == queryHitState) && !is_dead(instance))
    {
        ret = 0;
    }

    return ret;
}

/* --- her states --- */

/* MON_DeadEntry lets a save keep a body. The fight starts again when the room loads, and a wave of bodies would be
 * over at once. */
static void forget_the_bodies(void)
{
    long id;

    for (id = PRIESTESS_PRISONERS; id < PRIESTESS_WORSHIPPER; id++)
    {
        Instance *prisoner = INSTANCE_Find(id);

        if ((prisoner != NULL) && (prisoner->extraData != NULL) && is_dead(prisoner))
        {
            prisoner->flags2 |= NEVER_SAVED;
        }
    }
}

static void PRIESTS_Process(Instance *instance, GameTracker *gameTracker)
{
    MonsterProcess(instance, gameTracker);

    forget_the_bodies();
    priestess_voice(instance, &vars_of(instance)->voice, vars_of(instance)->barrier);
}

static void PRIESTS_Init(Instance *instance)
{
    MonsterVars *mv = (MonsterVars *)instance->extraData;
    PriestessVars *vars = (PriestessVars *)MEMPACK_Malloc(sizeof(PriestessVars), MEMORY_TYPE_PRIESTSDATA);

    memset(vars, 0, sizeof(*vars));
    memset(servant, 0, sizeof(servant));

    mv->extraVars = vars;

    MON_DefaultInit(instance);

    mv->mvFlags |= NEVER_HEALS;

    instance->processFunc = PRIESTS_Process;

    /* The fight goes on below her, far from her. It starts again when the room loads. */
    instance->flags2 |= STAYS_AWAKE | NEVER_SAVED;
}

static void PRIESTS_CleanUp(Instance *instance)
{
    barrier(instance, 0);

    MEMPACK_Free((char *)vars_of(instance));

    memset(servant, 0, sizeof(servant));

    MON_CleanUp(instance);
}

static void PRIESTS_IdleEntry(Instance *instance)
{
    set_step(instance, STANDS);
}

static void PRIESTS_Idle(Instance *instance)
{
    MonsterVars *mv = (MonsterVars *)instance->extraData;
    PriestessVars *vars = vars_of(instance);
    PriestessTune *tune = tune_of(instance);
    int ended = (instance->flags2 & CLIP_ENDED) != 0;
    int over = MON_GetTime(instance) >= vars->stepTime;
    Position goal;

    free_the_dead();

    switch (vars->step)
    {
    case IS_HIT:
        if (over)
        {
            set_step(instance, VANISHES);
        }

        break;
    case VANISHES:
        if (over)
        {
            set_step(instance, IS_AWAY);
        }

        break;
    case IS_AWAY:
        if (over)
        {
            set_step(instance, APPEARS);
        }

        break;
    case APPEARS:
        instance->flags2 &= ~JUMPS;

        if (over)
        {
            set_step(instance, SIGNALS);
        }

        break;
    case SIGNALS:
        if (G2EmulationInstanceQueryPassedFrame(instance, 0, SIGN_FRAME) != 0)
        {
            SOUND_Play3dSound(&instance->position, PRIESTESS_SIGN_SFX, 0, 116, HEARD_NEAR);
        }

        /* then she holds the pose */
        if (ended || (G2EmulationInstanceQueryPassedFrame(instance, 0, tune->signalFrame) != 0))
        {
            mv->auxFlags |= PRIESTESS_SIGNALLED;
        }

        break;
    case GATHERS:
        if (ended)
        {
            set_step(instance, CASTS);
        }

        break;
    case CASTS:
        if (ended || (G2EmulationInstanceQueryPassedFrame(instance, 0, tune->castFrame) != 0))
        {
            choose_servants(instance);
            vars->stepTime = MON_GetTime(instance);
            set_step(instance, SENDS_BOLTS);
        }

        break;
    case SENDS_BOLTS:
        if (over)
        {
            send_bolt(instance);
            vars->stepTime = MON_GetTime(instance) + BOLT_GAP;
        }

        /* a scene that holds her gives her back when the camera is on her */
        if ((servants_in(SERVANT_CHOSEN, SERVANT_FLIES) == 0) && !(mv->mvFlags & SCRIPTED))
        {
            set_step(instance, IN_TRANCE);
        }

        break;
    case IN_TRANCE:
        if (servants_in(SERVANT_POSSESSED, SERVANT_POSSESSED) == 0)
        {
            mv->auxFlags |= PRIESTESS_ALONE;
        }

        break;
    case TURNS_TO_RUN:
        vars->way = 1;

        if (!place_of(instance, vars->ledge, vars->way, &goal))
        {
            set_step(instance, ENDS_RUN);       /* a room without the places: she knocks where she stands */
        }
        else if (MON_TurnToPosition(instance, &goal, mv->subAttr->speedFleeTurn) != 0)
        {
            set_step(instance, RUNS_AWAY);
        }

        break;
    case RUNS_AWAY:
    {
        Position after;
        int last = !place_of(instance, vars->ledge, vars->way + 1, &after);

        place_of(instance, vars->ledge, vars->way, &goal);

        /* each body that she touches moves her off the line, so she steers all the way */
        MON_TurnToPosition(instance, &goal, mv->subAttr->speedFleeTurn);

        if (over || near(&instance->position, &goal, last ? tune->runEnds : WAY_NEAR))
        {
            vars->way += !last;
            vars->stepTime = MON_GetTime(instance) + RUN_MS;

            if (last)
            {
                set_step(instance, ENDS_RUN);
            }
        }

        break;
    }
    case ENDS_RUN:
        if (ended)
        {
            set_step(instance, KNOCKS);
        }

        break;
    case LOOKS_BACK:
        if (ended)
        {
            set_step(instance, PLEADS);
        }

        break;
    }

    read_messages(instance);

    /* she turns as a script wants it. No message is left for it. */
    if (mv->mvFlags & SCRIPTED)
    {
        MON_Idle(instance);
    }
}

/* The walk that the script orders. MON_Wander would go on to other places. */
static void PRIESTS_Wander(Instance *instance)
{
    if (((MonsterVars *)instance->extraData)->mvFlags & WALKS)
    {
        MON_Wander(instance);
    }
    else
    {
        MON_SwitchState(instance, MONSTER_STATE_IDLE);
        read_messages(instance);
    }
}

/* a script ends her life: she falls where she stands, with no push from an enemy */
static void PRIESTS_GeneralDeathEntry(Instance *instance)
{
    MonsterVars *mv = (MonsterVars *)instance->extraData;

    mv->enemy = NULL;

    /* no soul and no mana (MON_DeadEntry, MON_BirthMana): the scene has her soul */
    mv->soulJuice = 0;
    mv->chance = 100;

    barrier(instance, 0);
    priestess_cry(instance, &vars_of(instance)->voice, PRIESTESS_CRY_DIES, 0);

    /* The script's death sends no hit, so nothing would bleed. The values are those of his own blow (ATTACK.c). */
    MON_DamageEffect(instance, (evFXHitData *)SetFXHitData(gameTrackerX.playerInstance, 41, 32, 256));
    MON_GeneralDeathEntry(instance);
}

static MonsterStateChoice PRIESTS_StateChoiceTable[] =
{
    {MONSTER_STATE_IDLE, {PRIESTS_IdleEntry, PRIESTS_Idle}},
    {MONSTER_STATE_WANDER, {MON_WanderEntry, PRIESTS_Wander}},
    {MONSTER_STATE_GENERALDEATH, {PRIESTS_GeneralDeathEntry, MON_GeneralDeath}},
    {MONSTER_STATE_DEAD, {HUMAN_DeadEntry, HUMAN_Dead}},
    {-1, {NULL, NULL}}
};

static MonsterFunctionTable PRIESTS_FunctionTable =
{
    PRIESTS_Init,
    PRIESTS_CleanUp,
    NULL,
    PRIESTS_Query,
    PRIESTS_Message,
    PRIESTS_StateChoiceTable,
    monVersion,
    OVERLAY_BUILD_DATE
};

void port_uncut_priestess_bind(Object *object)
{
    MonsterAttributes *attributes = (MonsterAttributes *)object->data;

    if ((attributes == NULL) || (attributes->whatAmI != PRIESTESS_TYPE) || (attributes->tunData == NULL) ||
        (object->numAnims < CLIPS) || (object->relocModule != NULL) || !port_has_flag("-uncut"))
    {
        return;
    }

    /* the module flag and no module, as with Turel (uncut_turel.c) */
    object->oflags &= ~0x8000000;

    object->relocModule = &PRIESTS_FunctionTable;

    printf("[rewraithed] -uncut: the Priestess (priests) bound to C\n");
}
