/*
 * -uncut: in play, the six lights of the lock in retreat7 (uncut_kain3_lock.c). Each one is a flame of its
 * element, with a glow until it is in its bowl. The object that it burns on goes along the light's path.
 *
 * The disc's flame (particles 126 and 127) has one colour, stands beside its object and starts under it. So
 * the port starts it with other values.
 *
 * Called from port_uncut_frame (uncut_possession.c), and from CAMERA_SetMode (CAMERA.c, fixup).
 */
#include "common.h"
#include "event_variable.h"
#include "port_options.h"
#include "uncut_kain3_rules.h"
#include "Game/FX.h"
#include "Game/INSTANCE.h"
#include "Game/LOAD3D.h"
#include "Game/STREAM.h"

#define FLAME           126             /* and the next one */
#define OTHER_COLOUR    0x1             /* FXParticle.flag_bits: red and blue change places in the spectral realm */
#define WIDE_LENS       157             /* the game's own is 320 */

#define RGB(r, g, b)    ((r) | ((g) << 8) | ((b) << 16))

/* Sunlight, Water, Stone, Fire, Spirit, Sound. They add up, so each is darker than it looks */
static const long colour[KAIN3_LIGHTS] =
{
    RGB(105, 92, 18), RGB(12, 34, 150), RGB(62, 62, 62), RGB(150, 46, 3), RGB(8, 112, 20), RGB(72, 8, 118)
};

/* The two particles of a flame, by the state of the light. `up` has the middle of the whole flame at the object, or over the
 * edge of the bowl */
static const struct { short size, radius, up, spread, rise; } flame[][2] =
{
    [KAIN3_ON_DOOR] = { { 34, 14, -40, 20, 40 }, { 30, 10, -34, 20, 40 } },
    [KAIN3_FLIES] = { { 54, 16, -30, 40, 50 }, { 50, 10, -24, 40, 50 } },
    [KAIN3_IN_BOWL] = { { 84, 60, 60, 60, 110 }, { 96, 40, 76, 50, 130 } }
};

/* its size, and its share of the colour in tenths */
static const struct { short size, bright; } glow[] = { [KAIN3_ON_DOOR] = { 120, 6 }, [KAIN3_FLIES] = { 260, 7 }, [KAIN3_IN_BOWL] = { 0, 0 } };

/* a variable of the hall's events, or 0 while the hall is not in memory */
static int hall_variable(int event, int variable)
{
    long unit = LOAD_HashUnit(KAIN3_HALL);

    return (STREAM_GetLevelWithID(unit) != NULL) ? port_event_variable(unit, event, variable) : 0;
}

/* 1, or 0 when the game has no memory for it now */
static int burn(Instance *instance, int light, int state)
{
    int i;

    FX_EndInstanceEffects(instance);

    for (i = 0; i < 2; i++)
    {
        FXParticle *f = FX_StartGenericParticle(instance, FLAME + i, 0, 0, 0);

        if (f == NULL)
        {
            return 0;
        }

        f->startColor = (f->startColor & ~0xFFFFFF) | colour[light];
        f->flag_bits &= ~OTHER_COLOUR;
        f->size = flame[state][i].size;
        f->birthRadius = flame[state][i].radius;
        f->offset.x = f->offset.y = 0;
        f->offset.z = flame[state][i].up;
        f->direction.x = f->direction.y = flame[state][i].spread;
        f->direction.z = flame[state][i].rise;
    }

    if (glow[state].size != 0)
    {
        const long c = colour[light];
        const int n = glow[state].bright;
        long dim = RGB((c & 0xFF) * n / 10, ((c >> 8) & 0xFF) * n / 10, ((c >> 16) & 0xFF) * n / 10);

        FX_DoInstanceOneSegmentGlow(instance, 0, &dim, 1, 0, glow[state].size, glow[state].size);
    }

    return 1;
}

void port_kain3_lights(void)
{
    int i;

    if (STREAM_GetLevelWithID(LOAD_HashUnit(KAIN3_HALL)) == NULL)
    {
        return;
    }

    for (i = 0; i < KAIN3_LIGHTS; i++)
    {
        Instance *instance = INSTANCE_Find(KAIN3_LIGHT_ID + i);
        int state = hall_variable(KAIN3_LIGHT_EVENT + i / 3, i % 3);

        /* The object does not use work0, as its path is its intro's. It is 0 when the object comes into the room */
        if ((instance != NULL) && (instance->matrix != NULL) && (instance->work0 != state + 1) && burn(instance, i, state))
        {
            instance->work0 = state + 1;
        }
    }
}

int port_kain3_lens(int retail)
{
    return (port_has_flag("-uncut") && (hall_variable(KAIN3_LOCK_EVENT, KAIN3_WIDE) != 0)) ? WIDE_LENS : retail;
}
