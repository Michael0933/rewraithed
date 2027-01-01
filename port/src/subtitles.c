/*
 * Subtitles: the text of the voice that plays, in the lower bar of a scene or
 * at the same place in play. The discs have no text for their voices, so it comes
 * from small files, one for each voice (subtitle_files.c). A voice without a file
 * has no subtitle. The files are timed for the English voices. When a dub plays (voices.c), its own
 * text and length give the times.
 *
 *  - port_subtitles_voice notes the voice. Called from voiceCmdPlay (VOICEXA.c, fixup).
 *  - port_subtitles_draw draws the text of the moment. Called from cutscene_hooks.c.
 *  - port_subtitles_start finds the texts of the language (language.c), and copies them one
 *    time while the subtitles are on. Called from pc_main.c, and from the page of the
 *    options (game_options.c).
 *
 * The clock is the game's position on the disc, so a pause stops the text too.
 */
#include "common.h"
#include "Game/GAMELOOP.h"
#include "Game/VOICEXA.h"
#include "Game/DRAW.h"
#include "Game/MENU/MENU.h"

#include "language.h"
#include "settings.h"
#include "small_text.h"
#include "subtitle_files.h"
#include "subtitles.h"
#include "voice_files.h"
#include "voices.h"

#include <stdio.h>
#include <string.h>

extern GameTracker gameTrackerX;
extern XAVoiceTracker voiceTracker;
extern XAVoiceListEntry *voiceList;

enum
{
    SECTORS = 150,          /* in a second */
    START = 150,            /* the tracker's sectors are so much below those of the files */
    LAST_SECTORS = 8,       /* the game ends a voice so much before its end (VOICEXA_Tick) */
    TICKS = 30              /* of fps30Count in a second. It is also how long a text stays after the voice */
};

/* --- the text of a voice --- */

static int voice = -1;
static int loaded;          /* its file was read */
static int heard;           /* the drive has reached it. Before, currentSector is of the voice before */
static int over;            /* it ended at the tick ended_at */
static unsigned long ended_at;

static char text[SUBTITLE_FILE_SIZE];
static SubtitleEntry entries[SUBTITLE_ENTRIES];
static int entry_count;

void port_subtitles_voice(int index)
{
    voice = index;
    loaded = heard = over = 0;
}

/* --- its rows. The screen is 512 x 240, and the lower bar of a scene starts at 210 --- */

#define SCALE   0.8f
#define WIDTH   440
#define ROWS    2
#define STEP    11          /* from row to row */
#define MIDDLE  227         /* of the rows. Two rows start just below the hints and the spiral of the health */

typedef struct
{
    int count;              /* up to one more than there is room for */
    struct { const char *text; int length; } row[ROWS + 1];
} Rows;

static Rows cut_rows(const char *line)
{
    Rows rows;

    for (rows.count = 0; (rows.count <= ROWS) && (*line != '\0'); rows.count++)
    {
        int length = port_small_text_line(line, WIDTH, SCALE);

        rows.row[rows.count].text = line;
        rows.row[rows.count].length = length;
        line += length;
        line += strspn(line, " ");
    }

    return rows;
}

/* A text of three rows or more becomes two, one after the other. */
static void divide_long_texts(int length)
{
    int i;

    for (i = 0; (i < entry_count) && (entry_count < SUBTITLE_ENTRIES); i++)
    {
        char *line = entries[i].text, *middle = strchr(line + strlen(line) / 2, ' ');
        int end = (i + 1 < entry_count) ? entries[i + 1].from : length * 1000 / SECTORS;

        if ((middle != NULL) && (cut_rows(line).count > ROWS))
        {
            memmove(&entries[i + 1], &entries[i], (entry_count++ - i) * sizeof(entries[0]));
            *middle = '\0';
            entries[i + 1].text = middle + 1;
            entries[i + 1].from = (entries[i].from + end) / 2;
        }
    }
}

/* the first sector of the voice, as the tracker counts them */
static int voice_start(void)
{
    return voiceTracker.xaFileInfo[voice >> 4].startPos - START;
}

static void load_text(void)
{
    static char spoken_text[SUBTITLE_FILE_SIZE];

    SubtitleEntry own[SUBTITLE_ENTRIES];
    int length = voiceTracker.endSector - voice_start(), spoken = port_voices_spoken(), i;
    int words = (spoken != LANGUAGE_ENGLISH) && voice_file_text(voice, spoken, spoken_text);

    loaded = 1;
    entry_count = 0;

    if (words && (spoken == port_language()))
    {
        entry_count = subtitle_file_entries(spoken_text, entries);     /* the words that are heard, at their times */
    }
    else if (subtitle_file_read(voice, port_language(), text))
    {
        entry_count = subtitle_file_entries(text, entries);

        if (spoken != LANGUAGE_ENGLISH)
        {
            subtitle_file_times(entries, entry_count, own, subtitle_file_entries(spoken_text, own), (double)length / voiceList[voice].length);
        }
    }

    for (i = 0; i < entry_count; i++)
    {
        port_font_text(entries[i].text);
    }

    divide_long_texts(length);
}

/* --- the player's files --- */

static int found;

int port_subtitles_found(void)
{
    return found;
}

void port_subtitles_start(void)
{
    loaded = 0;
    found = port_settings.subtitles ? subtitle_files_get(port_language()) : subtitle_files_found(port_language());

    if (port_settings.subtitles && !found)
    {
        printf("[rewraithed] no subtitles: they need the texts of Soul Reaver 1 & 2 Remastered\n");
    }
}

/* --- the clock --- */

/* milliseconds from the start of the voice, or -1 when its text is over */
static int voice_time(void)
{
    const XAVoiceTracker *vt = &voiceTracker;
    int start = voice_start(), sector;
    unsigned long after = 0;

    heard = heard || (vt->voiceStatus == 2);
    sector = heard ? vt->currentSector - start : 0;

    if (vt->voiceStatus == 0)
    {
        if (!over)
        {
            over = 1;
            ended_at = gameTrackerX.fps30Count;
        }

        /* A new level starts fps30Count at 0 again. */
        after = gameTrackerX.fps30Count - ended_at;

        if ((after >= TICKS) || (sector < vt->endSector - start - LAST_SECTORS))
        {
            return -1;
        }
    }

    return sector * 1000 / SECTORS + (int)after * 1000 / TICKS;
}

/* --- drawing --- */

/* DisplayHintBox (MENU.c) has the height of one row. This is the same box for more */
static void draw_high_box(int width, int y0, int y1)
{
    int x0 = 251 - width / 2, x1 = 261 + width / 2, middle = (y0 + y1) / 2, i;

    for (i = 0; i < 2; i++)
    {
        DRAW_TranslucentQuad(x0 - 14, middle, x0, y1, x0, y0, x1, y1, 0, 0, 0, 0, gameTrackerX.primPool, &gameTrackerX.drawOT[1]);
        DRAW_TranslucentQuad(x0, y0, x1, y1, x1, y0, x1 + 14, middle, 0, 0, 0, 0, gameTrackerX.primPool, &gameTrackerX.drawOT[1]);
    }
}

static void draw_line(const char *line)
{
    static const SmallColour bright = { 128, 128, 128 };
    Rows cut = cut_rows(line);
    int rows = MIN(cut.count, ROWS), i;
    int accents = (port_language() != LANGUAGE_ENGLISH), step = STEP + accents;     /* they are above their letters */
    float widest = 0, y = MIDDLE - rows * step / 2.0f;

    for (i = 0; i < rows; i++)
    {
        float width = port_small_text_width(cut.row[i].text, cut.row[i].length, SCALE);

        widest = MAX(widest, width);
        port_small_text(cut.row[i].text, cut.row[i].length, 256 - width / 2, y + i * step, SCALE, bright);
    }

    /* The game draws the bars of a scene over the box. */
    if (rows == 1)
    {
        DisplayHintBox(widest, y - 1);
    }
    else
    {
        draw_high_box(widest, y - 2 - 2 * accents, y + rows * step + 1);
    }
}

void port_subtitles_draw(void)
{
    const char *line = "";
    int time, i;

    if (!port_settings.subtitles || !found || (voice < 0) || (gameTrackerX.gameMode != 0))
    {
        return;
    }

    if (!loaded)
    {
        load_text();
    }

    time = voice_time();

    if (time < 0)
    {
        voice = -1;
        return;
    }

    for (i = 0; (i < entry_count) && (entries[i].from <= time); i++)
    {
        line = entries[i].text;
    }

    if (*line != '\0')
    {
        draw_line(line);
    }
}
