/*
 * -uncut: the bolt of each Reaver, and its impact, in the Reaver's own colour.
 *
 * The disc has effects for the bolts of the Spectral, the Material, the Fire and the Sound Reaver.
 * Sunlight and Spirit borrow Fire's, and the rings of an impact are orange or blue. The bolt of
 * the amplified Reaver is red with a black core, as its blade. Its impact has no core.
 *
 * The bolts of Water and Stone look like the plain force, and keep its ring. The bolt with Turel's
 * charge has green sprites and the disc's rings.
 *
 * Called from FX_StartGenericParticle and FX_StartGenericBlastring (FX.c, fixups).
 */
#include "reaver_light.h"
#include "uncut_reaver.h"
#include "uncut_turel_fight.h"
#include "Game/CAMERA.h"
#include "Game/FX.h"
#include "Game/PHYSOBS.h"
#include "port_options.h"

#define ATTACHED        1       /* FXParticle.type: its sprites stay with the bolt */
#define BLEND           0x60    /* TextureMT3.tpage */
#define SUBTRACTS       0x40
#define CORE_SIZE       50      /* of the glow's, in percent */
#define CORE_FRAMES     2       /* until the next sprite of the core is there */
#define ENDS            0x80000 /* PhysObData.Mode: the clip of the impact */

void FX_Die(FX_PRIM *fxPrim, FXTracker *fxTracker);

/* The Reaver of a bolt that gets a new colour, or 0 */
static int recoloured(const Instance *bolt)
{
    int number = port_has_flag("-uncut") ? port_qol_projectile_reaver(bolt) : 0;

    return ((number == REAVER_SUNLIGHT) || (number == REAVER_SPIRIT) || (number == REAVER_SOUND) || (number == REAVER_CHARGED) ||
        ((number == REAVER_MATERIAL) && port_uncut_reaver_amplifies())) ? number : 0;
}

/* The Reaver's glow at full brightness. Some glows are very dark. The green of Turel's charge is the
 * colour after the glows, that of the spectral blade. */
static unsigned long hue(int number)
{
    unsigned long glow = (&port_uncut_reaver_tune()->spectralGlowColor)[number - 1], color = 0;
    int brightest = port_qol_brightest_channel(glow), shift;

    for (shift = 0; shift < 24; shift += 8)
    {
        color |= (((glow >> shift) & 0xFF) * 255 / brightest) << shift;
    }

    return color;
}

/* A core is a quarter of the way from the bolt to the camera. There the other sprites are behind it, and
 * it looks a third larger. */
static void place_core(FX_PRIM *sprite, const Instance *bolt)
{
    const Position *camera = &theCamera.core.position;
    const MATRIX *middle;

    if (bolt->matrix == NULL)
    {
        return;
    }

    middle = &bolt->matrix[sprite->work0];

    sprite->position.x = middle->t[0] + (camera->x - middle->t[0]) / 4;
    sprite->position.y = middle->t[1] + (camera->y - middle->t[1]) / 4;
    sprite->position.z = middle->t[2] + (camera->z - middle->t[2]) / 4;
}

/* FXParticle.fxprim_modify_process: a new sprite of a core. The effects of the flight go on in the
 * impact, until the bolt is gone. The core stops there, with an empty sprite. */
static void start_core(FX_PRIM *sprite, Instance *bolt, FXParticle *core, FXTracker *tracker)
{
    (void)tracker;

    if (((PhysObData *)bolt->extraData)->Mode & ENDS)
    {
        core->numberBirthParticles = 0;
        sprite->v0.x = sprite->v0.z = 0;
    }

    place_core(sprite, bolt);
}

/* FXParticle.fxprim_process: it does not fade */
static void process_core(FX_PRIM *sprite, FXTracker *tracker)
{
    if (--sprite->timeToLive <= 0)
    {
        FX_Die(sprite, tracker);
        return;
    }

    place_core(sprite, (Instance *)sprite->matrix);
}

/* A smaller sprite that takes the light from the middle of `glow` */
static void add_black_core(const FXParticle *glow)
{
    static TextureMT3 dark;     /* FX.c reads it at each frame */
    FXParticle *core = FX_GetParticle(glow->instance, 0);

    if (core == NULL)
    {
        return;
    }

    dark = *glow->texture;
    dark.tpage = (dark.tpage & ~BLEND) | SUBTRACTS;

    *core = *glow;
    core->size = glow->size * CORE_SIZE / 100;
    core->primLifeTime = CORE_FRAMES;
    core->texture = &dark;
    core->fxprim_modify_process = start_core;
    core->fxprim_process = process_core;
    core->startColor |= 0xFFFFFF;

    FX_InsertGeneralEffect(core);
}

void port_uncut_bolt_sprite(Instance *bolt, FXParticle *emitter)
{
    int number = recoloured(bolt);

    if (number == 0)
    {
        return;
    }

    emitter->startColor = (emitter->startColor & 0x3000000) | hue(number);

    if ((number == REAVER_MATERIAL) && (emitter->type == ATTACHED) && (emitter->texture != NULL) &&
        !(((PhysObData *)bolt->extraData)->Mode & ENDS))
    {
        add_black_core(emitter);
    }
}

void port_uncut_bolt_ring(Instance *bolt, FXBlastringEffect *ring)
{
    int number = recoloured(bolt);

    if ((number != 0) && (number != REAVER_CHARGED))
    {
        ring->startColor = ring->color = hue(number);
    }
}
