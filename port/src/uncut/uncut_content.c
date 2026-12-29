/*
 * -uncut: the debug menu's "Cut Content" page, and which of the Soul Reaver's
 * elements Raziel holds (uncut_reaver.c has what they do).
 *
 * The page is at the bottom of the debug menu. It turns possession
 * (uncut_possession.c), the Spirit Glyph (uncut_spirit.c), the amplified force
 * (uncut_force.c) and the amplified Soul Reaver on and off. It also picks one of
 * five reavers: Sunlight, Water, Stone, Spirit or Sound. The game has Fire already.
 *
 * A pick gives Raziel the Soul Reaver ability if he lacks it (Special Abilities in
 * the debug menu), and the reaver with that element. Without a pick he has the
 * ability and the plain blade. A wound and the spectral realm bring the plain blade,
 * as they do for the Fire Reaver in the release. The page marks the element that he
 * holds, so he can pick a lost one again.
 *
 * The script of a forge (`forges`) gives Raziel the ability and the reaver
 * (RazielPost). A loaded game starts with the plain blade, as in the release: the
 * ability alone gives no element.
 *
 * Called from port_uncut_frame (uncut_possession.c), and from SOUND_ProcessMusicLoad
 * (SOUND.c) and EVENT_DoGameAction (EVENT.c) (fixups).
 */
#include "common.h"
#include "Game/GAMELOOP.h"
#include "Game/INSTANCE.h"
#include "Game/DEBUG.h"
#include "uncut_content.h"
#include "uncut_force.h"
#include "uncut_possession.h"
#include "uncut_reaver.h"
#include "uncut_spirit.h"
#include "port_options.h"

#include <stdio.h>

extern GameTracker gameTrackerX;

#define ABILITY_REAVER  0x8                 /* Raziel holds the Soul Reaver */
#define ABILITY_SOUL_REAVER 0x9             /* the debug menu's Soul Reaver ability */

static long cutReavers;         /* 1 << reaver number, one at most */
static long shownReavers;       /* what the page showed last frame */
static int pendingReaver;       /* imbue this for a few more frames */
static int pendingFrames;

extern long debugGameTime;      /* DEBUG.c */

static void set_game_time(long *time)
{
    GAMELOOP_SetGameTime(*time);
}

DebugMenuLine port_cutContentMenu[] = {
    {DEBUG_LINE_TYPE_MENU, 0, 0, "MAIN MENU...", (long *)standardMenu, 0},
    {DEBUG_LINE_TYPE_BIT, 0, 0, "Possession", (long *)&debugRazielFlags1, ABILITY_POSSESSION},
    {DEBUG_LINE_TYPE_BIT, 0, 0, "Spirit Glyph", (long *)&debugRazielFlags1, ABILITY_SPIRIT_GLYPH},
    {DEBUG_LINE_TYPE_BIT, 0, 0, "Amplified Force", (long *)&debugRazielFlags1, ABILITY_AMPLIFIED_FORCE},
    {DEBUG_LINE_TYPE_BIT, 0, 0, "Amplified Soul Reaver", (long *)&debugRazielFlags1, ABILITY_AMPLIFIED_REAVER},
    {DEBUG_LINE_TYPE_BIT, 0, 0, "Sunlight Reaver", &cutReavers, 1 << REAVER_SUNLIGHT},
    {DEBUG_LINE_TYPE_BIT, 0, 0, "Water Reaver", &cutReavers, 1 << REAVER_WATER},
    {DEBUG_LINE_TYPE_BIT, 0, 0, "Stone Reaver", &cutReavers, 1 << REAVER_STONE},
    {DEBUG_LINE_TYPE_BIT, 0, 0, "Spirit Reaver", &cutReavers, 1 << REAVER_SPIRIT},
    {DEBUG_LINE_TYPE_BIT, 0, 0, "Sound Reaver", &cutReavers, 1 << REAVER_SOUND},
    {DEBUG_LINE_TYPE_BIT, 0, 0, "Show Time Of Day", &gameTrackerX.debugFlags2, 0x10000},
    {DEBUG_LINE_TYPE_LONG, 0, 2359, "Time Of Day", &debugGameTime, (intptr_t)set_game_time},
    {DEBUG_LINE_TYPE_ENDLIST, 0, 0, "", &gameTrackerX.debugFlags, 0},
};

/* the reaver Raziel holds, from the debug flags the game keeps in step */
static int held_reaver(void)
{
    unsigned long mask = (debugRazielFlags2 >> 10) & 0xFF;
    int n = 0;

    if (!(debugRazielFlags1 & ABILITY_REAVER))
    {
        return 0;
    }

    while (mask != 0)
    {
        mask >>= 1;
        n++;
    }

    return n;
}

static int in_material(void)
{
    return gameTrackerX.gameData.asmData.MorphType == 0;
}

static void pick(int reaver)
{
    if (reaver != 0)
    {
        /* the Soul Reaver ability (Raziel menu, Special Abilities), for
         * good; ProcessSpecialAbilities births and picks up the reaver */
        debugRazielFlags1 |= ABILITY_SOUL_REAVER;

        if (in_material())
        {
            /* the pick-up imbues it Material: imbue it again after that */
            pendingReaver = reaver;
            pendingFrames = 4;
        }
        else
        {
            /* the spectral realm has the plain Spectral blade only */
            debugRazielFlags2 = 0;
        }

        printf("[rewraithed] -uncut: reaver %d (%s realm)\n", reaver, in_material() ? "material" : "spectral");
    }
    else
    {
        /* the Soul Reaver stays: back to the realm's plain blade */
        debugRazielFlags2 = 0;
        pendingFrames = 0;

        printf("[rewraithed] -uncut: plain reaver\n");
    }
}

static void add_debug_menu_line(void)
{
    int i;

    for (i = 0; standardMenu[i].type != DEBUG_LINE_TYPE_ENDLIST; i++)
    {
        if (standardMenu[i].var_address == (long *)port_cutContentMenu)
        {
            return;
        }
    }

    /* the fixup's spare line after the list's end (DEBUG.c) */
    if (standardMenu[i + 1].var_address == (long *)port_cutContentMenu)
    {
        DebugMenuLine end = standardMenu[i];

        standardMenu[i] = standardMenu[i + 1];
        standardMenu[i].type = DEBUG_LINE_TYPE_MENU;
        standardMenu[i + 1] = end;
    }
}

/* Each forge's scene has a line, but only the first forge speaks. When Raziel
 * already holds another forge's reaver, the line plays nothing and the scene goes
 * on silent (EVENT_ExecuteActionCommand, ATTR_VOICEPLAY, fixups). */
static const struct
{
    long unit, voice;
    int reaver;
} forges[] =
{
    { 7008, 409, REAVER_FIRE },       /* the Fire Forge: huba12, uncut_fire_forge.c */
    { 21429, 395, REAVER_WATER },      /* aluka47, lost_levels.c */
    { 18356, 395, REAVER_SUNLIGHT },      /* forge6, uncut_sunlight_forge.c */
    { 3408, 395, REAVER_SPIRIT },       /* city4, uncut_spirit_forge.c */
    { -27782, 395, REAVER_STONE },     /* nightb10, uncut_stone_forge.c */
    { -4755, 395, REAVER_SOUND }       /* cathy44, uncut_sound_forge.c */
};

#define FORGES          ((int)(sizeof(forges) / sizeof(forges[0])))

/* huba12's music is aluka47's, "al". Leaving the forge (music variable
 * 126 back to 0), "al" restarts its aluka section, which only ends for a
 * change of music 32 beats (about 19 s) into it: aluka music in huba11 and
 * huba10, or a bar of it. Instead a change away from "al" fades it out and
 * loads the new music, as a plane shift does; the forge stays set (126)
 * while it fades, so the aluka section doesn't start. */
static int musicLeavingForge;

int port_uncut_music_change(const char *from, const char *to)
{
    if (!port_has_flag("-uncut") || (strncmp(from, "al", 2) != 0) || (strncmp(to, "al", 2) == 0))
    {
        return 0;
    }

    printf("[rewraithed] -uncut: the music changes from %s to %s, fading %s out\n", from, to, from);

    musicLeavingForge = 1;

    return 1;
}

void port_uncut_music_wait(int state)
{
    extern AadMemoryStruct *aadMem;

    if (!musicLeavingForge || (aadMem == NULL))
    {
        return;
    }

    if (state == MUSIC_STATE_MAIN_MUSIC_FADEING_OUT)
    {
        aadMem->userVariables[126] = 1;
    }
    else
    {
        /* Raziel's forge modifier is already off: the next music finds it clear */
        aadMem->userVariables[126] = 0;

        musicLeavingForge = 0;
    }
}

long port_uncut_forge_voice(long number)
{
    Instance *player = gameTrackerX.playerInstance;
    long others = 0;
    int i, here = -1;

    if (!port_has_flag("-uncut") || (player == NULL))
    {
        return number;
    }

    for (i = 0; i < FORGES; i++)
    {
        if ((forges[i].unit == player->currentStreamUnitID) && (forges[i].voice == number))
        {
            here = i;
        }
        else
        {
            others |= REAVER_BIT(forges[i].reaver);
        }
    }

    if ((here >= 0) && (INSTANCE_Query(player, queryRazielAbilities) & others))
    {
        printf("[rewraithed] -uncut: the forge's voice %ld is skipped (not the first forge)\n", number);
        return -1;
    }

    return number;
}

/* once a frame with -uncut (port_uncut_frame) */
void port_cut_content_frame(void)
{
    add_debug_menu_line();

    if (gameTrackerX.playerInstance == NULL)
    {
        return;
    }

    if (cutReavers != shownReavers)
    {
        long added = cutReavers & ~shownReavers;
        int n;

        /* one at a time: the one just turned on wins */
        if (added != 0)
        {
            cutReavers = added & -added;
        }

        for (n = REAVER_LAST; (n > 0) && !(cutReavers & (1 << n)); n--)
        {
        }

        pick(n);

        shownReavers = cutReavers;
        return;
    }

    if (pendingFrames > 0)
    {
        debugRazielFlags2 = REAVER_BIT(pendingReaver);

        /* counted in play only: Raziel does not pick it up in the menu */
        if (gameTrackerX.gameMode == 0)
        {
            pendingFrames--;
        }

        return;
    }

    /* a wound, the other realm, water or a source changed it */
    cutReavers = shownReavers = (held_reaver() >= REAVER_FIRST) ? 1 << held_reaver() : 0;
}
