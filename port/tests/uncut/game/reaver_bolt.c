/*
 * -uncut: the colours of a Reaver's bolt and of its impact (port/src/uncut/uncut_reaver_bolt.c).
 *
 * The game's own code starts each sprite and each ring from its lists. The launcher's light of the
 * Reaver (qol.c) has no part in the colours. All numbers of the lists, the picture and the glows here
 * are invented.
 */
#include <string.h>

#include "Game/CAMERA.h"
#include "Game/FX.h"
#include "Game/OBTABLE.h"
#include "Game/PHYSOBS.h"
#include "Game/REAVER.h"
#include "Game/STREAM.h"

#include "settings.h"
#include "uncut_reaver.h"
#include "uncut_spirit.h"
#include "../../common/check.h"

FXParticle *FX_StartGenericParticle(Instance *instance, int num, int segOverride, int lifeOverride, int InitFlag);
FXBlastringEffect *FX_StartGenericBlastring(Instance *instance, int num, int segOverride, int matrixSegOverride);

enum { FREE, ATTACHED, PLAIN, SPRITES };                            /* PLAIN is attached and has no picture */
enum { SIZE = 210, LIFE = 9, BIRTHS = -1, CORE = 105, CORE_LIFE = 2 };
enum { SPRITE = 0x181018, RING = 0x201008, RING_END = 0x030201, ADDS = 0x2000000 };
enum { TPAGE = 0x3A, SUBTRACTS = 0x5A, THROWN = 0x10, ENDS = 0x80000 };
enum { TUREL = 9 };                                                 /* the charge that the Reaver takes from him */

GameTracker gameTrackerX;
ObjectAccess objectAccess[40];
PortSettings port_settings;
Camera theCamera;

static const struct bolt { const char *name; int number, amplified; unsigned long color; } bolts[] =
{
    { "Spectral", 1, 0, 0 },
    { "Spectral with the ability", 1, 1, 0 },
    { "Material", REAVER_MATERIAL, 0, 0 },
    { "amplified", REAVER_MATERIAL, 1, 0x3F7FFF },
    { "Sunlight", REAVER_SUNLIGHT, 0, 0x007FFF },
    { "Water", REAVER_WATER, 0, 0 },
    { "Stone", REAVER_STONE, 0, 0 },
    { "Fire", REAVER_FIRE, 0, 0 },
    { "Spirit", REAVER_SPIRIT, 0, 0x3FFF3F },
    { "Sound", REAVER_SOUND, 0, 0xFF007F },
    { "Turel's charge", TUREL, 0, 0x55FF7F },
    { "Turel's charge with the ability", TUREL, 1, 0x55FF7F }
};

static TextureMT3 pictures[2] =
{
    [1] = { .u0 = 1, .v0 = 2, .clut = 3, .u1 = 4, .v1 = 5, .tpage = TPAGE, .u2 = 6, .v2 = 7, .color = 0x2A112233 }
};
static ReaverTuneData tune =
{
    .spectralGlowColor = 0x111111, .materialGlowColor = 0x0A1428, .sunlightGlowColor = 0x004080, .waterGlowColor = 0x222222,
    .stoneGlowColor = 0x333333, .fireGlowColor = 0x444444, .spiritGlowColor = 0x104010, .soundGlowColor = 0x200010,
    .spectralInnerColor = 0x103018
};
static Instance raziel, bolt;
static union { PhysObData object; evObjectBirthProjectileData projectile; } data;
static union { FXParticle particle; FXBlastringEffect ring; } memory[8];
static int uncut, amplified, dead, made;

int port_has_flag(const char *name)
{
    return uncut && (strcmp(name, "-uncut") == 0);
}

uintptr_t INSTANCE_Query(Instance *instance, int query)
{
    CHECK((instance == &raziel) && (query == queryRazielAbilities));

    return amplified ? ABILITY_AMPLIFIED_REAVER : 0;
}

/* The game has taken it away, and the bolt flies on (ProcessSpecialAbilities, RAZIEL.c) */
Instance *port_uncut_blade(void)
{
    return NULL;
}

void CollideReaverProjectile(Instance *instance, GameTracker *gameTracker)
{
    CHECK(!"called");
}

char *MEMPACK_Malloc(unsigned long allocSize, unsigned char memType)
{
    CHECK((memType == MEMORY_TYPE_FX) && (made < COUNT(memory)) && (allocSize <= sizeof(memory[0])));

    return memset(&memory[made++], 0, sizeof(memory[0]));
}

void __wrap_FX_Die(FX_PRIM *fxPrim, FXTracker *fxTracker)
{
    dead++;
}

static void set_lists(void)
{
    static GenericParticleParams sprites[SPRITES];
    static GenericBlastringParams ring = { .startColor = RING, .endColor = RING_END, .stay_in_place = 1 };
    static GenericFXObject lists = { .ParticleList = sprites, .BlastList = &ring };
    static FX_PRIM face = { .process = (void *)pictures };          /* FX_GetTextureObject reads the first face so */
    static Model model = { .faceList = (MFace *)&face };
    static Model *models[] = { &model };
    static Object effects = { .data = &lists, .modelList = models }, reaver = { .data = &tune };
    int i;

    for (i = 0; i < SPRITES; i++)
    {
        sprites[i] = (GenericParticleParams){ .type = (i != FREE), .size = SIZE, .numberBirthParticles = BIRTHS, .texture = (i == PLAIN) ? -1 : 0,
                                              .startColor_red = 0x18, .startColor_green = 0x10, .startColor_blue = 0x18, .primLifeTime = LIFE };
    }

    objectAccess[10].object = &effects;
    objectAccess[SREAVR].object = &reaver;
}

/* The black core is the glow again, smaller, and takes light away */
static void check_core(const FXParticle *core, const FXParticle *glow)
{
    FXParticle same = *glow;
    TextureMT3 dark = pictures[1];

    dark.tpage = SUBTRACTS;
    CHECK(memcmp(core->texture, &dark, sizeof(dark)) == 0);

    same.next = core->next;
    same.texture = core->texture;
    same.fxprim_process = core->fxprim_process;
    same.fxprim_modify_process = core->fxprim_modify_process;
    same.size = CORE;
    same.primLifeTime = CORE_LIFE;
    same.startColor = ADDS | 0xFFFFFF;
    CHECK(memcmp(core, &same, sizeof(same)) == 0);
}

static void check_effects(int number, unsigned long color, int black)
{
    const TextureMT3 *picture = &pictures[1], before = *picture;
    FXBlastringEffect *ring;
    FXParticle *sprite;
    int i;

    data.projectile.joint = number + 2;
    made = 0;

    for (i = 0; i < SPRITES; i++)
    {
        unsigned long blend = (i == PLAIN) ? 0 : ADDS;

        sprite = FX_StartGenericParticle(&bolt, i, 0, 0, 0);
        CHECK((unsigned long)sprite->startColor == (blend | ((color != 0) ? color : SPRITE)));
        CHECK((sprite->texture == ((i == PLAIN) ? NULL : picture)) && (sprite->size == SIZE));
        CHECK(memcmp(picture, &before, sizeof(before)) == 0);

        if (black && (i == ATTACHED))
        {
            check_core(&memory[made - 1].particle, sprite);
        }
    }

    CHECK(made == SPRITES + black);

    ring = FX_StartGenericBlastring(&bolt, 0, 0, 0);
    CHECK((ring->startColor == (long)(((color != 0) && (number != TUREL)) ? color : RING)) && (ring->color == ring->startColor));
    CHECK((ring->endColor == RING_END) && (ring->stay_in_place == 1));
}

/* the bolt in flight, or its impact, without and with the launcher's light */
static void check_bolt(const struct bolt *b, int ends)
{
    unsigned long color = uncut ? b->color : 0;
    int black = uncut && !ends && b->amplified && (b->number == REAVER_MATERIAL), light;
    char name[128];

    for (light = 0; light < 2; light++)
    {
        snprintf(name, sizeof(name), "%s, uncut %d, end %d, light %d", b->name, uncut, ends, light);
        scenario = name;
        port_settings.fireReaverLight = light;
        amplified = b->amplified;
        bolt.collideFunc = CollideReaverProjectile;
        memset(&data, 0, sizeof(data));
        data.object.Mode = THROWN | (ends ? ENDS : 0);
        check_effects(b->number, color, black);
    }
}

static void at(const FX_PRIM *sprite, int x, int y, int z)
{
    CHECK((sprite->position.x == x) && (sprite->position.y == y) && (sprite->position.z == z));
}

/* Each sprite of the core stays on the line from the bolt to the camera, before the glow. The impact has
 * no core. */
static void check_flight(void)
{
    static MATRIX middle;
    FX_PRIM sprite = { .timeToLive = CORE_LIFE, .matrix = (FX_MATRIX *)&bolt, .v0 = { CORE, 4096, CORE } };
    void (*start)(FX_PRIM *, Instance *, FXParticle *, FXTracker *), (*process)(FX_PRIM *, FXTracker *);
    FXParticle *core;

    scenario = "the black core flies";
    made = 0;
    data.projectile.joint = REAVER_MATERIAL + 2;
    data.object.Mode = THROWN;
    theCamera.core.position = (Position){ 400, -800, 1200 };
    bolt.matrix = &middle;
    FX_StartGenericParticle(&bolt, ATTACHED, 0, 0, 0);
    CHECK(made == 2);
    core = &memory[1].particle;
    start = core->fxprim_modify_process;
    process = core->fxprim_process;

    start(&sprite, &bolt, core, NULL);
    at(&sprite, 100, -200, 300);
    middle.t[0] = 4000;
    process(&sprite, NULL);
    at(&sprite, 3100, -200, 300);
    CHECK((dead == 0) && (core->numberBirthParticles == BIRTHS) && (sprite.v0.x == CORE));
    process(&sprite, NULL);
    CHECK(dead == 1);

    scenario = "a bolt that is not drawn";
    bolt.matrix = NULL;
    start(&sprite, &bolt, core, NULL);
    at(&sprite, 3100, -200, 300);

    scenario = "the black core in the impact";
    data.object.Mode = THROWN | ENDS;
    start(&sprite, &bolt, core, NULL);
    CHECK((core->numberBirthParticles == 0) && (sprite.v0.x == 0) && (sprite.v0.z == 0));
}

int main(void)
{
    static const struct { const char *name; void (*collide)(), *data; } others[] =
    {
        { "the plain force", CollidePhysicalObject, &data }, { "no projectile", NULL, &data }, { "a bolt without data", CollideReaverProjectile, NULL }
    };
    int i, ends;

    set_lists();
    gameTrackerX.playerInstance = &raziel;
    bolt.extraData = &data;

    for (i = 0; i < COUNT(bolts); i++)
    {
        for (uncut = 0; uncut < 2; uncut++)
        {
            for (ends = 0; ends < 2; ends++)
            {
                check_bolt(&bolts[i], ends);
            }
        }
    }

    uncut = amplified = 1;
    check_flight();

    for (i = 0; i < COUNT(others); i++)
    {
        scenario = others[i].name;
        bolt.collideFunc = others[i].collide;
        bolt.extraData = others[i].data;
        check_effects(REAVER_MATERIAL, 0, 0);
        check_effects(REAVER_SUNLIGHT, 0, 0);
    }

    puts("PASS reaver bolt");

    return 0;
}
