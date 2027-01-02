/*
 * The music when Raziel changes area, solves a glyph, meets a boss or loads a game.
 *
 * The music of an area has a control track. It reads the music's variables, which the
 * game sets in SOUND_SetMusicVariable (SOUND.c).
 *
 *  - Out of a glyph room: the control track keeps a copy of the room's flag. In the Sound
 *    Glyph's music it goes round without an end while the two are different, and the game
 *    hangs. So the copy changes with the flag.
 *  - Out of the Sound Glyph's room by its shaft, without -uncut: the glyph's theme plays on in the shaft.
 *    For that the control track sets the room's flag again by itself. The flag ends with
 *    the shaft, as no other area's music can start before.
 *  - Into a glyph room, a forge or a battle: the "solved" flag of an earlier room ends. The
 *    music takes it for this room's puzzle.
 *  - Into a boss's room: the music counts the "solved" flags of the boss's scenes, and
 *    selects the battle's theme by the count. The count comes from the room's script, as a
 *    save has the script and not the count. After a skipped scene it comes from there too.
 *  - Back in Dumah's hall after his death: the area's music. He dies in another room, and his
 *    music has no count for that.
 *  - Into a forge, with -uncut: the music remembers one used forge for all of them, and the
 *    Force Glyph's altar has the Abbey's forge. So this comes from the room's script too, also
 *    after a load. A used forge has its theme for after the forging (uncut_music.c).
 *  - Into a glyph's room, with -uncut: the same for each glyph. The Sunlight Glyph's room has the
 *    Underworld's music. Without the way to it (uncut_sunlight_way.c) it can have the Smokestack's.
 *  - In the Priestess' hall, with -uncut: her piece from the shutting gate until Raziel can
 *    move in her first wave. Then the area's battle music until she is dead, also when he
 *    looks at no enemy.
 *  - In Turel's arena and Dumah's hall, with -uncut: the area's battle music in the same way, in
 *    both realms. It plays from the end of the boss's first scene until the end of his death
 *    scene. Dumah's fight in other rooms has the disc's own rule.
 *  - On the way to the Cathedral's Pinnacle and in it, with -uncut: no music until the valve in its niche starts the
 *    pipes. The way is its bridge and the room before that.
 *  - Into a third area while the transition plays: the music of Raziel's area loads, up to
 *    the last bar of the transition.
 *  - After a load or a new start: the music has none of the last game's variables, realm
 *    and waiting changes.
 *
 * The launcher's QoLs window has "Faster music change between areas", on by default. Without
 * it, the old area's music plays for 32 beats or more, and so does the transition. With it,
 * the old music ends at its next bar. The transition ends after 8 beats, and has the same
 * phrases with fewer turns of its pulse. After combat, the combat's theme does not fade for
 * 16 beats first. Combat itself, battles and glyphs still end first.
 *
 * Called from SOUND_SetMusicVariable, SOUND_ProcessMusicLoad and SOUND_ShutdownMusic (fixups),
 * and from cutscene_hooks.c.
 */
#include "common.h"
#include "Game/GAMELOOP.h"
#include "Game/LOAD3D.h"
#include "Game/SOUND.h"
#include "Game/STREAM.h"
#include "Game/PSX/AADLIB.h"
#include "Game/PSX/AADSEQEV.h"

#include "event_variable.h"
#include "settings.h"
#include "uncut_boss_music.h"  /* TUREL_COUNT */
#include "uncut_fire_glyph_music.h" /* GLYPH_SOLVED: the area's theme plays at the Fire and the Sunlight Glyph */
#include "uncut_forge_music.h" /* FORGE_SOLVED: and in a forge */
#include "uncut_glyph_music.h" /* TOMB_SOLVED: and the tomb's at the Sound Glyph */
#include "uncut_priestess.h"
#include "uncut_priestess_music.h"
#include "uncut_routes.h"
#include "uncut_solved_music.h"  /* SMOKESTACK_SOLVED, STONE_SOLVED, WATER_SOLVED: and at the other glyphs */

#include <stdio.h>
#include <string.h>

extern MusicLoadInfo musicInfo;     /* SOUND.c */

void SOUND_MusicInit();
void *port_ra_raziel(void);         /* fixup: RAZIEL.c's static Raziel */
int port_has_flag(const char *name);    /* pc_main.c */
int EnterCriticalSection(void);
void ExitCriticalSection(void);

/* the music's variables */
enum
{
    MOOD = 0,
    PLAY_ON = 3,                /* a room where the theme of the glyph room next to it plays on */
    BEATS = 8,                  /* of the theme that plays, or of the transition */
    FADE = 11,                  /* the volume of the combat's theme after the combat */
    SOLVED = 120,
    SEEN_GLYPH_ROOM = 122,      /* a control track's copy of GLYPH_ROOM */
    BATTLE_ROOM = 124,
    GLYPH_ROOM = 125,
    FORGE_ROOM = 126
};

#define COMBAT      4       /* a mood (SOUND_SetMusicModifier) */

#define BAR         4       /* beats. Music ends only at the end of a bar */
#define LEAST_BEATS 32      /* of a theme, and of the transition, before the end */
#define FADED       15      /* a combat's theme stops at 40 or less. Each beat takes 5 or 7 from it */

#define LOOP_START  46      /* the sequencer's command, by its place in midiMetaEventFunction */
#define SHORTER     4       /* a phrase of the transition has 16 beats, and one bar with the option */

#define NO_COUNT    255     /* this value of the script says nothing about the count */

#define DUMAH_HALL  -27789  /* nightb3 */
#define DUMAH_DIES  -27820  /* nighta4, the furnace. Its event 2 has his death */

/* of two rows for one room, the second one decides */
static const struct
{
    long unit;
    short event, variable;      /* the script's: how far the fight is */
    int count;                  /* the music's variable */
    unsigned char flags[3];     /* how many flags the scenes raise until then, from the value `first` on */
    short first;
    short scene;                /* the first event of a scene that sets the variable at its start, or 0.
                                 * While that event runs, the variable counts as 0 */
    short fight;                /* 1: with -uncut the battle music plays in each mood while the count is flags[1] */
} rooms[] =
{
    { 21001, 1, 0, 105, { 0, 1, 2 } },              /* skinnr9, Melchiah */
    { -4744, 4, 4, 108, { 0, 2, 3 } },              /* cathy55, Zephon */
    { 21388, 3, 4, 107, { 0, 1, NO_COUNT }, .scene = -2 },      /* aluka6, Rahab: his scene */
    { 21388, 1, 4, 107, { 2, NO_COUNT, NO_COUNT }, .first = 4 },    /* and his death */
    { DUMAH_HALL, 3, 1, 104, { 0, 2, 2 }, .fight = 1 },
    { 6738, 2, 0, 106, { 0, 1, 1 } },               /* boss2 */
    { 31442, 1, 4, 109, { 0, 0, 1 } },              /* pillars1, Kain */
    { -10922, 7, 0, TUREL_COUNT, { 0, 2, 2 }, .fight = 1 },     /* mrlock6, Turel: his scene */
    { -10922, 8, 4, TUREL_COUNT, { NO_COUNT, 3, 3 } }   /* and his death */
};

/* With -uncut. Event 1 of each room has its puzzle, or that of the room `of`. */
static const struct
{
    long unit;
    short variable, from;       /* the script's. The puzzle is solved from this value on */
    int solved;                 /* the music's variable */
    long of;
} puzzles[] =
{
    { 7008, 0, 1, FORGE_SOLVED },       /* huba12, the Fire Forge */
    { 21429, 0, 1, FORGE_SOLVED },      /* aluka47, the Water Forge */
    { 3408, 0, 1, FORGE_SOLVED },       /* city4, the Spirit Forge */
    { 18356, 0, 1, FORGE_SOLVED },      /* forge6, the Sunlight Forge */
    { -4755, 0, 1, FORGE_SOLVED },      /* cathy44, the Sound Forge */
    { -27785, 0, 1, FORGE_SOLVED },     /* nightb7, the Stone Forge */
    { 1006, 4, 2, FORGE_SOLVED },       /* out15, the Force Glyph */
    { 1480, 2, 2, GLYPH_SOLVED },       /* fire4, the Fire Glyph */
    { -10920, 3, 1, SMOKESTACK_SOLVED },    /* mrlock8, the Spirit Glyph: he has it */
    { 9100, 0, 3, GLYPH_SOLVED },           /* sunrm1, the Sunlight Glyph */
    { 9100, 0, 3, SMOKESTACK_SOLVED },      /* and without the way to it */
    { 6450, 0, 2, STONE_SOLVED },           /* stone11, the Stone Glyph */
    { 6448, 0, 2, STONE_SOLVED, 6450 },     /* stone9 and stone10, the rooms before it, where the theme starts */
    { 6449, 0, 2, STONE_SOLVED, 6450 },
    { -7531, 0, 2, WATER_SOLVED },          /* tower8, the Water Glyph */
    { -7532, 0, 2, WATER_SOLVED, -7531 },   /* tower7, the same */
    { -17475, 0, 3, TOMB_SOLVED },          /* soundg5, the Sound Glyph */
    { -17476, 0, 3, TOMB_SOLVED, -17475 }   /* soundg4, the same */
};

/* a variable of the room's event `number`, or -1 without that event */
static int script_state(const Level *level, int number, int variable)
{
    const Event *event = port_find_event(level, number);

    return (event != NULL) ? (unsigned short)event->eventVariables[variable] : -1;
}

/* the count by the script of the boss's room, or NO_COUNT if this row of rooms[] does not know it */
static int script_count(const Level *level, int row)
{
    int state = (level->streamUnitID == rooms[row].unit) ? script_state(level, rooms[row].event, rooms[row].variable) : -1;
    const Event *scene = ((state > 0) && (rooms[row].scene != 0)) ? port_find_event(level, rooms[row].scene) : NULL;

    state = ((scene != NULL) && (scene->processingPuppetShow != 0)) ? 0 : state - rooms[row].first;

    return ((state >= 0) && (state < COUNT(rooms[row].flags))) ? rooms[row].flags[state] : NO_COUNT;
}

static void count_flags(int variable)
{
    const Level *level = STREAM_GetLevelWithID(gameTrackerX.playerInstance->currentStreamUnitID);
    int forge = (variable == FORGE_ROOM);
    int i;

    for (i = 0; i < COUNT(rooms); i++)
    {
        int count = script_count(level, i);

        if (count != NO_COUNT)
        {
            aadSetUserVariable(rooms[i].count, count);
        }
    }

    if (!port_has_flag("-uncut"))
    {
        return;
    }

    if (forge)
    {
        aadSetUserVariable(FORGE_SOLVED, 0);
    }

    for (i = 0; i < COUNT(puzzles); i++)
    {
        if ((level->streamUnitID == puzzles[i].unit) && ((puzzles[i].solved == FORGE_SOLVED) == forge))
        {
            int state = (puzzles[i].of != 0) ? port_event_variable(puzzles[i].of, 1, puzzles[i].variable) : script_state(level, 1, puzzles[i].variable);

            aadSetUserVariable(puzzles[i].solved, state >= puzzles[i].from);
        }
    }
}

/* A skipped scene raises all its flags in one picture, and the music takes one at a bar. So some
 * are lost, and the boss's piece would play on in the fight. Here the last flag comes up again,
 * with the others counted. */
void port_music_after_skip(void)
{
    const Instance *raziel = gameTrackerX.playerInstance;
    const Level *level = (raziel != NULL) ? STREAM_GetLevelWithID(raziel->currentStreamUnitID) : NULL;
    int i;

    if ((level == NULL) || (aadMem->userVariables[BATTLE_ROOM] == 0))
    {
        return;
    }

    EnterCriticalSection();

    for (i = 0; i < COUNT(rooms); i++)
    {
        int count = script_count(level, i);

        if ((count != NO_COUNT) && (count > aadMem->userVariables[rooms[i].count]))
        {
            aadSetUserVariable(rooms[i].count, count - 1);
            aadSetUserVariable(SOLVED, 1);
        }
    }

    ExitCriticalSection();
}

static int mood;            /* as the game wants it */
static int battle;          /* 1: the battle music of the Priestess, Turel or Dumah plays on in each mood */

static int dumah_is_dead(void)
{
    return (gameTrackerX.playerInstance->currentStreamUnitID == DUMAH_HALL) && (port_event_variable(DUMAH_DIES, 2, 1) != 0);
}

void port_music_set(int variable, int value)
{
    Player *raziel = port_ra_raziel();      /* the game sets his copy of GLYPH_ROOM before PLAY_ON */

    /* the sequencer runs on another thread. Between two of these changes it could still hang */
    EnterCriticalSection();

    if ((variable == BATTLE_ROOM) && dumah_is_dead())
    {
        value = 0;
    }

    mood = (variable == MOOD) ? value : mood;
    aadSetUserVariable(variable, ((variable == MOOD) && battle) ? COMBAT : value);

    if ((value == 0) && ((variable == GLYPH_ROOM) || ((variable == PLAY_ON) && !(raziel->soundModifier & (1 << SOUND_MODIFIER_GLYPH_ROOM)))))
    {
        aadSetUserVariable(GLYPH_ROOM, 0);
        aadSetUserVariable(SEEN_GLYPH_ROOM, 0);
    }

    if ((variable >= BATTLE_ROOM) && (variable <= FORGE_ROOM) && (value != 0))
    {
        aadSetUserVariable(SOLVED, 0);
        count_flags(variable);
    }

    ExitCriticalSection();
}

/* The transition stops at a count of beats, wherever its notes are. So each phrase becomes
 * shorter in the loaded notes: fewer turns of the pulse, and long notes that match them.
 * The first track has only the tempo. */
static void shorten_phrases(void)
{
    AadSequenceHdr *notes = (AadSequenceHdr *)aadMem->dynamicSequenceAddressTbl[1][1];
    int track;

    for (track = 1; track < notes->numTracks; track++)
    {
        AadSequenceSlot reader = { 0 };
        unsigned char *time = (unsigned char *)notes + ((unsigned long *)&notes[1])[track];
        int pulse = 0;      /* its track: the loops follow each other at once */

        reader.sequencePosition[0] = time;

        while (aadQueueNextEvent(&reader, 0) == 0)
        {
            AadSeqEvent *event = reader.eventQueue[0];

            if (!pulse)
            {
                unsigned long ticks = event->deltaTime / SHORTER;
                unsigned char *last = time;

                while (*last & 0x80)
                {
                    last++;
                }

                for (; last >= time; last--, ticks >>= 7)
                {
                    *last = (*last & 0x80) | (ticks & 0x7F);
                }
            }

            /* 0 turns: the loop of the whole piece, without an end */
            if ((event->statusByte == LOOP_START) && (event->dataByte[0] != 0))
            {
                reader.sequencePosition[0][-1] /= SHORTER;
                pulse = 1;
            }

            /* the queue is empty again, and does not wait for a loop to play */
            time = reader.sequencePosition[0];
            reader.eventIn[0] = 0;
            reader.trackFlags[0] &= ~0x10;
        }
    }
}

/* With -uncut, these rooms name their music in their files. The game sees the name only when the valve of the Pinnacle
 * starts the pipes (uncut_pinnacle_scene.c). Without a name the old area's music fades out. */
static void hide_music(void)
{
    enum { PINNACLE = -4743, EVENT = 4 };
    static const long silent[] = { 80, 81, PINNACLE };      /* treat13, treat14, cathy56 */
    static long place[COUNT(silent)];                       /* of the name in the level, which the game can move in memory */
    Level *level;
    int i;

    if (!port_has_flag("-uncut") || !uncut_way_made(WAY_PINNACLE) || (gameTrackerX.playerInstance == NULL))
    {
        return;
    }

    level = STREAM_GetLevelWithID(gameTrackerX.playerInstance->currentStreamUnitID);

    for (i = 0; (i < COUNT(silent)) && (level != NULL); i++)
    {
        if (level->streamUnitID == silent[i])
        {
            if (level->dynamicMusicName != NULL)
            {
                place[i] = level->dynamicMusicName - (char *)level;
            }

            level->dynamicMusicName = ((place[i] != 0) && (port_event_variable(PINNACLE, EVENT, 0) != 0)) ? (char *)level + place[i] : NULL;
        }
    }
}

enum { NOT_HERS, HER_PIECE, HER_BATTLE };

/* What plays for the Priestess. It comes from the script of her hall (uncut_priestess_scene.c), as for the bosses. */
static int priestess_plays(void)
{
    const Level *level;
    int step;

    if (!port_uncut_in_priestess_hall(gameTrackerX.playerInstance))
    {
        return NOT_HERS;
    }

    level = STREAM_GetLevelWithID(PRIESTESS_HALL);
    step = script_state(level, PRIESTESS_FIGHT_EVENT, 0);

    if ((step < 0) || (step == PRIESTESS_DIES) || (step == PRIESTESS_DEFEATED))
    {
        return NOT_HERS;
    }

    if (script_state(level, PRIESTESS_FIGHT_EVENT, PRIESTESS_WAVE) > 0)
    {
        return HER_BATTLE;
    }

    return (script_state(level, PRIESTESS_ENTRANCE_EVENT, 0) == 1) ? HER_PIECE : NOT_HERS;
}

/* 1 while Raziel is in the room of a boss with a `fight`. A flag counts before the music takes it at
 * its next bar, so the music that starts there has the right mood. */
static int boss_fights(void)
{
    const Instance *raziel = gameTrackerX.playerInstance;
    const unsigned char *music = aadMem->userVariables;
    int i;

    if ((raziel == NULL) || (music[BATTLE_ROOM] == 0))
    {
        return 0;
    }

    for (i = 0; i < COUNT(rooms); i++)
    {
        if (rooms[i].fight && (raziel->currentStreamUnitID == rooms[i].unit) &&
            (music[rooms[i].count] + music[SOLVED] == rooms[i].flags[1]))
        {
            return 1;
        }
    }

    return 0;
}

static void battle_music(void)
{
    const int plays = priestess_plays(), was = battle;

    if (!port_has_flag("-uncut"))
    {
        return;
    }

    EnterCriticalSection();
    battle = (plays == HER_BATTLE) || boss_fights();

    if ((plays != NOT_HERS) || battle || was || (aadMem->userVariables[PRIESTESS_MUSIC] != 0))
    {
        aadSetUserVariable(PRIESTESS_MUSIC, plays == HER_PIECE);
        aadSetUserVariable(MOOD, battle ? COMBAT : mood);
    }

    ExitCriticalSection();
}

/* Each frame, as a theme of the old area can start while the change waits, and sets the
 * count to 0. The control tracks look only at the count's bar and its least value. Only that
 * needs QuickMusic. */
void port_music_quick(void)
{
    hide_music();
    battle_music();

    if (!port_settings.quickMusic)
    {
        return;
    }

    /* one frame long */
    if ((musicInfo.state == MUSIC_STATE_TRANSITION_MUSIC_LOADED) && (musicInfo.errorStatus == 0))
    {
        shorten_phrases();
    }

    EnterCriticalSection();

    if ((musicInfo.state == MUSIC_STATE_WAIT_FOR_MAIN_MUSIC_END) || (musicInfo.state == MUSIC_STATE_WAIT_FOR_TRANSITION_END))
    {
        aadMem->userVariables[BEATS] |= LEAST_BEATS;
        aadMem->userVariables[FADE] = FADED;    /* the next bank sets its own at its start */
    }

    ExitCriticalSection();
}

/* The next music is loaded and waits for the end of the transition: 1 to wait here. */
int port_music_hold(void)
{
    Level *level = STREAM_GetLevelWithID(gameTrackerX.playerInstance->currentStreamUnitID);
    char name[8], file[32];

    if ((level != NULL) && (level->dynamicMusicName != NULL))
    {
        snprintf(name, sizeof(name), "%.2s%s", level->dynamicMusicName, (musicInfo.currentMusicPlane != 0) ? "sp" : "ma");
        snprintf(file, sizeof(file), "\\kain2\\music\\%s\\%s.snd", name, name);

        if ((strcmpi(name, musicInfo.currentMusicName) != 0) && (LOAD_DoesFileExist(file) != 0))
        {
            strcpy(musicInfo.currentMusicName, name);

            musicInfo.state = MUSIC_STATE_MAIN_MUSIC_ENDED;

            return 1;
        }
    }

    return aadMem->userVariables[BEATS] < (port_settings.quickMusic ? BAR : LEAST_BEATS - BAR);
}

/* the state of the program's start */
void port_music_forget(void)
{
    SOUND_MusicInit();
    aadInstallEndSequenceCallback(NULL, 0);
    memset(aadMem->userVariables, 0, sizeof(aadMem->userVariables));

    /* Raziel's copy of the flags. RAZIEL_SetInteractiveMusic sends a flag only when the copy changes */
    ((Player *)port_ra_raziel())->soundModifier = 0;
}
