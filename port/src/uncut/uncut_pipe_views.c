/*
 * -uncut: what the scene of the Pinnacle (uncut_pinnacle_scene.c) shows of the seven rooms with a sounding
 * pipe. The rooms are far away from it, and the game loads nothing while a line plays. So each one has a view, a
 * room of its own beside the Pinnacle (pipes1 to pipes7). It has only the walls that its cameras see (uncut_view_room.c), and
 * its webs.
 *
 *  - No doorway shows it, and nobody can go there. A save has nothing of it. It is so far under the Pinnacle that
 *    one does not hear the pipes there.
 *
 * Called from uncut_files.c, after the ways of the Cathedral and before the Pinnacle's.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "uncut_pipe_views.h"
#include "uncut_routes.h"
#include "uncut_view_room.h"

typedef struct
{
    const char *room;
    short light;                /* in percent, of the wide view. In a pipe it is IN_A_PIPE or more */
    short web, webs;            /* the first web's place in the Cathedral's list, and how many */
    View wide;                  /* the room with its landmark, and the mouth of the pipe */
    View pipe[2];               /* in the pipe, to the web */
} Place;

#define IN_A_PIPE       200
#define UNDER           20000   /* a view is so far under the Pinnacle's origin */

/* in the order of the scene */
static const Place places[PIPE_ROOMS] =
{
    { "cathy67", 140, 4, 1, { { { 2800, 4100, -400 }, { 2500, 4330, -270 } }, { { -1700, 6100, 1000 }, { -1830, 6230, 1070 } } },
        { { { { -3440, 7990, 1230 }, { -3785, 8823, 1200 } }, { { -4742, 11133, 1300 }, { -4742, 11133, 1350 } } } } },
    { "cathy38", 240, 2, 1, { { { -5900, 21650, 7600 }, { -5700, 21340, 7560 } }, { { -3300, 17600, 7050 }, { -3300, 17600, 7050 } } },
        { { { { -2919, 18453, 7177 }, { -2500, 17500, 7250 } }, { { 397, 13440, 7777 }, { 397, 13440, 7877 } } } } },
    { "cathy40", 240, 3, 1, { { { -1900, -9900, 450 }, { -2260, -9650, 680 } }, { { -6300, -7900, 1900 }, { -6430, -7830, 2060 } } },
        { { { { -6000, -8000, 3700 }, { -6700, -7300, 3750 } }, { { -10380, -3698, 3900 }, { -10380, -3698, 3950 } } } } },
    { "cathy68", 180, 5, 1, { { { 3700, 350, 2450 }, { 4100, 320, 2480 } }, { { 9000, 0, 2750 }, { 9000, 0, 2780 } } },
        { { { { 8000, -200, 2500 }, { 9000, -160, 2600 } }, { { 14256, 44, 3300 }, { 14256, 44, 3400 } } } } },
    { "cathy69", 140, 6, 1, { { { 3700, -4000, 1850 }, { 3340, -4130, 2050 } }, { { -1000, -5900, 3300 }, { -1070, -5970, 3400 } } },
        { { { { -750, -3600, 3500 }, { -1150, -4500, 3500 } }, { { -2904, -8718, 3600 }, { -2904, -8718, 3650 } } } } },
    { "cathy19", 180, 7, 2, { { { 1500, 12700, 7450 }, { 1460, 13090, 7480 } }, { { 1440, 18307, 7450 }, { 1440, 18307, 7510 } } },
        { { { { -428, 18341, 8136 }, { -50, 19000, 8200 } }, { { 2599, 23991, 8736 }, { 2599, 23991, 8836 } } },
          { { { -550, 8450, 7750 }, { -300, 7750, 7900 } }, { { 1067, 4493, 8863 }, { 1200, 4200, 8963 } } } } },
    { "cathy8", 400, 0, 2, { { { -1000, 10000, 17800 }, { -1450, 9700, 17930 } }, { { -8800, 5700, 18900 }, { -8900, 5650, 19100 } } },
        { { { { -5439, 7777, 18800 }, { -6250, 7200, 19000 } }, { { -11989, 3324, 20900 }, { -11989, 3324, 21000 } } },
          { { { -6800, 14250, 19550 }, { -7400, 14950, 19640 } }, { { -11704, 18725, 20200 }, { -11704, 18725, 20293 } } } } }
};

static ViewPlan plan_of(const Place *p)
{
    const short inside = (short)MAX(p->light, IN_A_PIPE);
    const ViewPlan plan = { { p->wide, p->pipe[0], p->pipe[1] }, { p->light, inside, inside }, 1 + p->webs, { 0, 0, -UNDER }, 0, 0.53, 0.32 };

    return plan;
}

int pipe_room_webs(int room, int *web)
{
    *web = places[room].web;

    return places[room].webs;
}

static const Place *place_of(int web)
{
    const Place *p = places;

    while ((web < p->web) || (web >= p->web + p->webs))
    {
        p++;
    }

    return p;
}

void pipe_view_sound(int web, short at[3])
{
    const Place *p = place_of(web);
    const ViewPlan plan = plan_of(p);
    int k;

    for (k = 0; k < 3; k++)     /* between the two cameras */
    {
        at[k] = (short)((p->wide.eye[0][k] + p->pipe[web - p->web].eye[0][k]) / 2);
    }

    view_place(&plan, at, at);
}

void pipe_view_name(int room, char *name, size_t size)
{
    snprintf(name, size, PIPE_VIEW "%d", room + 1);
}

/* --- a view --- */

/* 1, or 0 for a room that is not as expected */
static int make_view(Drm *d, Drm *room, int number)
{
    const Place *p = &places[number];
    const ViewPlan plan = plan_of(p);
    char name[16];
    Stage s;
    int i;

    pipe_view_name(number, name, sizeof(name));

    if (!view_room(d, room, name, &plan))
    {
        return 0;
    }

    hide_doorway(d, 1, "cathy56", VIEW_DOORWAY + number);
    add_object_name(d, "WEB");
    stage_open(&s, d, p->webs + 2 * (1 + p->webs), VIEW_CAMERA(number, 0), 1);
    s.soft = 1;

    for (i = 0; i < p->webs; i++)
    {
        const long web = intro_of(room, PIPE_WEB_ID + p->web + i);
        short at[3];

        intro_place(room, web, at);
        view_place(&plan, at, at);

        if ((web == 0) || (stage_take(&s, room, "WEB", g32(room, web + I_NUMBER), VIEW_WEB_ID + p->web + i, i + 1, at, g16(room, web + I_TURN)) == 0))
        {
            return 0;
        }
    }

    for (i = 0; i <= p->webs; i++)
    {
        view_setup(&s, &plan, i, (i == 0) ? VIEW_TICKS : IN_PIPE_TICKS);
    }

    return stage_close(&s) && !room->bad;
}

static int made;

int pipe_views_made(void)
{
    return made;
}

int uncut_pipe_views(UncutReadFile read, UncutAddFile add, void *ctx, char *report, size_t reportSize)
{
    unsigned char *file[2][PIPE_ROOMS] = { { NULL } };
    long size[2][PIPE_ROOMS];
    char name[16];
    int i;

    made = uncut_way_made(WAY_CATHEDRAL);

    for (i = 0; made && (i < PIPE_ROOMS); i++)
    {
        Drm room = { NULL }, view = { NULL };
        unsigned char *data = read_unit_file(read, ctx, places[i].room, "drm", &size[0][i]);

        file[1][i] = read_unit_file(read, ctx, places[i].room, "crm", &size[1][i]);
        made = (data != NULL) && (file[1][i] != NULL) && (size[1][i] == CRM_SIZE) && level_load(&room, data, size[0][i]) && make_view(&view, &room, i) &&
            ((file[0][i] = drm_save(&view, &size[0][i])) != NULL);
        free(data);
        drm_free(&room);
        drm_free(&view);
        snprintf(report, reportSize, "%s is missing or not as expected", places[i].room);
    }

    for (i = 0; i < PIPE_ROOMS; i++)
    {
        pipe_view_name(i, name, sizeof(name));

        if (made)
        {
            add_unit_file(add, ctx, name, "drm", file[0][i], size[0][i]);
            add_unit_file(add, ctx, name, "crm", file[1][i], size[1][i]);
        }

        free(file[0][i]);
        free(file[1][i]);
    }

    if (made)
    {
        snprintf(report, reportSize, "%d rooms with a pipe", PIPE_ROOMS);
    }
    else if (!uncut_way_made(WAY_CATHEDRAL))
    {
        snprintf(report, reportSize, "the pipes of the Cathedral are shut");
    }

    return made;
}
