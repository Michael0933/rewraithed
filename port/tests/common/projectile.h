/* A projectile that touches an enemy's body */
#ifndef REWRAITHED_TEST_PROJECTILE_H
#define REWRAITHED_TEST_PROJECTILE_H

#include "Game/PHYSOBS.h"

static Instance shot;
static PhysObData shotData;
static MATRIX matrices[2];
static HSphere weaponSphere = {.id = 9}, bodySphere = {.id = 8};
static CollideInfo contact;
static PhysObWeaponAttributes weapon = {.Damage = 4096, .knockBackDistance = 200, .knockBackFrames = 4};
static PhysObProjData looks[12];        /* one for each evObjectBirthProjectileData.joint */
static PhysObProjectileProperties properties = {.Properties = {.ID = 0xB00B, .family = 7}, .data = looks};
static Model model;
static Model *models[2] = {&model, &model};
static Object force = {.data = &properties, .modelList = models};

/* `look` flies from `from` and touches `target` */
static void touch(Instance *from, int look, Instance *target, Level *level)
{
    int i;

    memset(&shotData, 0, sizeof(shotData));

    for (i = 0; i < COUNT(looks); i++)
    {
        looks[i] = (PhysObProjData){.model = 1, .startAnim = -1, .loopAnim = -1, .endAnim = -1, .weapon = &weapon};
    }

    shot = (Instance){.object = &force, .data = &properties, .extraData = &shotData, .parent = from, .xVel = 300, .matrix = matrices, .oldMatrix = matrices, .collideInfo = &contact};
    shotData.Mode = 0x10;
    shotData.throwingInstance = from;
    ((evObjectBirthProjectileData *)&shotData)->joint = look;
    contact = (CollideInfo){.type0 = 1, .prim0 = &weaponSphere, .inst0 = &shot, .type1 = 1, .prim1 = &bodySphere, .inst1 = target, .level = level};
}

#endif
