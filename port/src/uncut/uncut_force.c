/*
 * -uncut: the plain force that Raziel starts with, and the amplified force that
 * Turel's soul gives.
 *
 * The plain force throws an enemy lower than the retail game does, as the May 12,
 * 1999 prototype. The hit and a wall in the way do no damage, but the wall stops
 * his healing for a time. The amplified force has the retail game's damage and
 * throw, and opens the doors that ask for it.
 * The Soul Reaver's projectiles follow the same rules for the throw and the
 * wall. Their hit does the blade's damage (REAVER.c).
 *
 * The plain force has no ripples on its projectile, and no rings close in on the
 * Reaver while Raziel aims it. The amplified force has both.
 *
 * A projectile stops at the bars of undrct12.
 *
 * Also the end of a projectile that something absorbs (Turel's, and the bolt of
 * Raziel's possession), and the speed of a force field's pulse above 30 FPS.
 *
 * Changes razLaunchForce (RAZLIB.c), MON_DefaultMessageHandler (MONMSG.c) and
 * EVENT_GetTGroupValue (EVENT.c).
 *
 * Called from PhysObGetWeapon, GetPhysObCollisionType, CollidePhysicalObject and CheckForceCollision
 * (PHYSOBS.c). Also from MON_DefaultMessageHandler (MONMSG.c), MON_LaunchMonster
 * (MONLIB.c) and MON_ImpactEntry (MONSTER.c), and from FX_StartInstanceEffect,
 * FX_DrawFField (FX.c), SoulReaverCharge (REAVER.c) and RONINBSS_Message
 * (roninbss.c). All are fixups. Turel (uncut_turel_shot.c), the Priestess
 * (uncut_priestess.c) and the bolt (uncut_possession_bolt.c) call port_uncut_absorb.
 */
#include "uncut_force.h"
#include "Game/COLLIDE.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/PHYSOBS.h"
#include "Game/MONSTER/MONLIB.h"
#include "port_options.h"

/* An unused MonsterVars.auxFlags bit: the plain force threw this enemy */
#define PLAIN_THROW 0x00800000UL

int port_hud_ticks(void);             /* gpu_hooks.c */

int port_uncut_force_amplified(void)
{
    return port_has_flag("-uncut") && ((INSTANCE_Query(gameTrackerX.playerInstance, queryRazielAbilities) & ABILITY_AMPLIFIED_FORCE) != 0);
}

int port_uncut_force_plain(void)
{
    return port_has_flag("-uncut") && !port_uncut_force_amplified();
}

PhysObWeaponAttributes *port_uncut_force_weapon(Instance *instance, PhysObWeaponAttributes *weapon)
{
    static PhysObWeaponAttributes own;

    /* the enemies' projectiles have the same record */
    if ((weapon == NULL) || (instance->parent != gameTrackerX.playerInstance) || !port_has_flag("-uncut"))
    {
        return weapon;
    }

    own = *weapon;

    if (port_uncut_force_amplified())
    {
        /* the push of the April 14, 1999 prototype's amplified projectile */
        own.knockBackDistance = 600;
        own.knockBackFrames = 6;
    }
    else
    {
        own.Damage = 0;
    }

    return &own;
}

void port_uncut_force_mark(Instance *instance, int plain)
{
    MonsterVars *mv;

    mv = (MonsterVars *)instance->extraData;

    mv->auxFlags &= ~PLAIN_THROW;

    if (plain != 0)
    {
        mv->auxFlags |= PLAIN_THROW;
    }
}

int port_uncut_force_impact(Instance *instance)
{
    MonsterVars *mv;

    mv = (MonsterVars *)instance->extraData;

    if (!(mv->auxFlags & PLAIN_THROW))
    {
        return 0x3000;
    }

    /* as MON_ImpactEntry of the May prototype: for this time he does not heal, and Raziel can grab him */
    mv->damageTimer = MON_GetTime(instance) + mv->subAttr->combatAttributes->damageTime;
    mv->mvFlags |= 0x10;

    return 0;
}

int port_uncut_force_ripples(Instance *instance)
{
    return (instance->parent != gameTrackerX.playerInstance) || (CheckPhysObFamily(instance, 7) == 0) ||
           (((evObjectBirthProjectileData *)instance->extraData)->joint != 0) || !port_uncut_force_plain();
}

int port_uncut_force_stops(const Level *level)
{
    return port_has_flag("-uncut") && (_stricmp(level->worldName, "undrct12") == 0);
}

void port_uncut_absorb(Instance *instance, int time, Instance *Force, int node)
{
    PhysObData *Data;
    PhysObWeaponAttributes *weapon;

    weapon = PhysObGetWeapon(instance);

    if (weapon != NULL)
    {
        COLLIDE_SegmentCollisionOff(instance, weapon->LeftHandSphere);
        COLLIDE_SegmentCollisionOff(instance, weapon->RightHandSphere);
        COLLIDE_SegmentCollisionOff(instance, weapon->ThrowSphere);
    }

    Data = (PhysObData *)instance->extraData;

    /* ExecuteGravitate draws it to Force and scales it down to nothing. Its
     * own speed would take it off that line. */
    Data->Mode = (Data->Mode & ~0x10) | 0x24000;

    instance->xVel = instance->yVel = instance->zVel = 0;

    Data->Force = Force;

    Data->LinkNode = node;

    /* one step a frame */
    Data->Steps = time / gameTrackerX.timeMult;
    Data->Step = 0;
}

int port_uncut_field_ticks(void)
{
    return port_has_flag("-uncut") ? port_hud_ticks() : 1;
}
