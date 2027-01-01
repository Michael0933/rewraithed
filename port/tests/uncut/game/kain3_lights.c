/* The lights of the lock in retreat7 in play (uncut_kain3_lights.c), with the game's effects (FX.c) and camera (CAMERA.c). The
 * flame's particles and the hall are the test's own. */
#include "common.h"
#include "Game/CAMERA.h"
#include "Game/FX.h"
#include "Game/INSTANCE.h"
#include "Game/LOAD3D.h"
#include "Game/OBTABLE.h"
#include "Game/STREAM.h"
#include "uncut_kain3_rules.h"
#include "../../common/check.h"

#include <stdlib.h>
#include <string.h>

enum { HALL = 77, FLAME = 126, SWAPS = 1, GAME_LENS = 320, SCENE = 5, PLAY = 13 };

GameTracker gameTrackerX;
ObjectAccess objectAccess[32];
long cameraMode;

static Instance light[KAIN3_LIGHTS];
static MATRIX pose;
static Level level;
static GenericParticleParams particles[FLAME + 2];
static GenericFXObject effects = { .ParticleList = particles };
static Object particle = { .data = &effects };
/* of the Reaver's bolts */
void port_qol_bind_reaver_ember(Instance *instance, FXParticle *emitter) { (void)instance, (void)emitter; }
void port_uncut_bolt_sprite(Instance *bolt, FXParticle *emitter) { (void)bolt, (void)emitter; }

static FXGeneralEffect *effect[4 * KAIN3_LIGHTS];      /* those that the game has now */
static int births, full;        /* of effects. 1: there is no memory for more */
static int state[KAIN3_LIGHTS], wide, here = 1, uncut = 1;

int port_has_flag(const char *name) { return uncut && (strcmp(name, "-uncut") == 0); }
long LOAD_HashUnit(char *name) { CHECK(strcmp(name, "retreat7") == 0); return HALL; }
Level *STREAM_GetLevelWithID(long id) { return (here && (id == HALL)) ? &level : NULL; }

char *MEMPACK_Malloc(unsigned long size, unsigned char type)
{
    int i;

    if (full)
    {
        return NULL;
    }

    for (i = 0; effect[i] != NULL; i++)
    {
        CHECK(i + 1 < (int)(sizeof(effect) / sizeof(effect[0])));
    }

    (void)type;
    effect[i] = calloc(1, size);
    births++;

    return (char *)effect[i];
}

void MEMPACK_Free(char *memory)
{
    int i;

    for (i = 0; effect[i] != (FXGeneralEffect *)memory; i++)
    {
        CHECK(i + 1 < (int)(sizeof(effect) / sizeof(effect[0])));
    }

    effect[i] = NULL;
    free(memory);
}

Instance *INSTANCE_Find(long id)
{
    CHECK((id >= 7800) && (id < 7800 + KAIN3_LIGHTS));

    return &light[id - 7800];
}

int port_event_variable(long unit, int event, int variable)
{
    CHECK(unit == HALL);

    if (event == 4)
    {
        CHECK(variable == 2);
        return wide;
    }

    CHECK((event == 2) || (event == 3));

    return state[(event - 2) * 3 + variable];
}

/* the flame's particles of a light, and its glow (NULL: none) */
static FXGlowEffect *look(int i, FXParticle *flame[2])
{
    FXGlowEffect *glow = NULL;
    int flames = 0, k;

    for (k = 0; k < 4 * KAIN3_LIGHTS; k++)
    {
        if ((effect[k] == NULL) || (effect[k]->instance != &light[i]))
        {
            continue;
        }

        if (effect[k]->effectType == FX_EFFECT_TYPE_GLOW)
        {
            CHECK(glow == NULL);
            glow = (FXGlowEffect *)effect[k];
            continue;
        }

        CHECK(flames < 2);
        flame[flames++] = (FXParticle *)effect[k];
    }

    CHECK(flames == 2);

    return glow;
}

static int hue(long colour)
{
    const int r = colour & 0xFF, g = (colour >> 8) & 0xFF, b = (colour >> 16) & 0xFF;

    return (r >= 2 * (g + b)) ? 'r' : (g >= 2 * (r + b)) ? 'g' : (b >= 2 * (r + g)) ? 'b' : ((r == g) && (g == b)) ? 'w' : (b < r) && (b < g) ? 'y' : 'p';
}

static void test_flames(void)
{
    static const char element[] = "ybwrgp";     /* Sunlight, Water, Stone, Fire, Spirit, Sound */
    FXParticle *flame[2];
    FXGlowEffect *glow;
    int i, k, now;

    scenario = "no flame before the game has a place for the object";
    port_kain3_lights();
    CHECK(effect[0] == NULL);

    for (i = 0; i < KAIN3_LIGHTS; i++)
    {
        light[i].matrix = &pose;
    }

    for (now = KAIN3_ON_DOOR; now <= KAIN3_IN_BOWL; now++)
    {
        for (i = 0; i < KAIN3_LIGHTS; i++)
        {
            state[i] = now;
        }

        port_kain3_lights();

        for (i = 0; i < KAIN3_LIGHTS; i++)
        {
            scenario = "a flame in the colour of its element, over its object and not beside it";
            glow = look(i, flame);

            for (k = 0; k < 2; k++)
            {
                CHECK(hue(flame[k]->startColor) == element[i]);
                CHECK((flame[k]->offset.x == 0) && (flame[k]->offset.y == 0) && !(flame[k]->flag_bits & SWAPS));
                CHECK((now == KAIN3_IN_BOWL) ? (flame[k]->offset.z > 0) : (flame[k]->offset.z < 0));
                CHECK((flame[k]->size > 0) && (flame[k]->size < particles[FLAME].size));
            }

            scenario = "a glow until it is in the bowl";
            CHECK((glow != NULL) == (now != KAIN3_IN_BOWL));
        }
    }

    scenario = "a light that stays as it is burns on, and one that flies starts anew";
    births = 0;
    port_kain3_lights();
    CHECK(births == 0);
    state[1] = KAIN3_FLIES;
    port_kain3_lights();
    CHECK((births == 3) && (look(1, flame) != NULL));

    scenario = "a new object for the light, as after a load";
    FX_EndInstanceEffects(&light[2]);
    light[2] = (Instance){ .matrix = &pose };
    port_kain3_lights();
    look(2, flame);

    scenario = "no memory for a flame: it comes later";
    FX_EndInstanceEffects(&light[2]);
    light[2].work0 = 0;
    full = 1;
    port_kain3_lights();
    full = 0;
    port_kain3_lights();
    look(2, flame);

    scenario = "the hall is not in memory";
    here = 0;
    light[3].work0 = 0;
    port_kain3_lights();
    CHECK(light[3].work0 == 0);
    here = 1;
}

static int lens_of(int from, int mode)
{
    static SplineKey key[2];
    static Spline spline = { .key = key, .numkeys = 2 };
    static MultiSpline path = { .positional = &spline };
    Camera camera = { .mode = (short)from, .stack = -1, .focusInstance = &light[0], .Spline00 = &path, .Spline01 = &path, .data.Cinematic.posSpline = &path };

    camera.core.projDistance = GAME_LENS;
    CAMERA_SetMode(&camera, mode);

    return camera.core.projDistance;
}

static void test_lens(void)
{
    scenario = "a cut of a scene has the game's lens";
    CHECK(lens_of(PLAY, SCENE) == GAME_LENS);

    scenario = "the still picture from above has a wider one, and the game's own camera never";
    wide = 1;
    CHECK(lens_of(SCENE, SCENE) == 157);
    CHECK(lens_of(SCENE, PLAY) == GAME_LENS);

    scenario = "not with the hall away, and not without -uncut";
    here = 0;
    CHECK(lens_of(SCENE, SCENE) == GAME_LENS);
    here = 1;
    uncut = 0;
    CHECK(lens_of(SCENE, SCENE) == GAME_LENS);
}

int main(void)
{
    int i;

    gameTrackerX.playerInstance = &light[0];
    objectAccess[10].object = &particle;

    for (i = 0; i < 2; i++)         /* beside its object, and with red and blue that change places */
    {
        particles[FLAME + i] = (GenericParticleParams){ .size = 100, .offset = { 90, 10, 120 }, .spectral_colorize = 1, .startColor_red = 240, .texture = -1, .lifeTime = -1, .primLifeTime = 13 };
    }

    test_flames();
    test_lens();
    puts("PASS kain3_lights");

    return 0;
}
