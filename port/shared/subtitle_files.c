/*
 * The files with the texts of a language: one small file for each voice, and one with
 * the lines of the menus and hints. Also which languages the player has.
 *
 *  - The player's own: "subtitles\<language>\<voice number>.txt" next to the game. It comes
 *    first, so it can also correct a text.
 *  - Those of the player's Soul Reaver 1 & 2 Remastered. They are copied into
 *    "lost\text\<language>". The voices of the disc are English, so the copy of another
 *    language gets the times of the English voices.
 *  - Steam's file about that game has the language that the player chose there.
 *
 * The language_copy functions make and find such a copy. The voices have one too (voice_files.c).
 *
 * Used by port/src/language.c and port/src/subtitles.c, by lost_levels_extract
 * (lost_levels.c), by voice_files.c and by the launcher's QoLs (port/launcher/qols.c).
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_folders.h"
#include "lost_levels.h"
#include "settings.h"
#include "subtitle_files.h"

/* This file comes last, so a copy that stopped halfway does not count. */
#define COMPLETE "COMPLETE"

/* the folder of the copies in "lost" */
#define TEXTS "text"
#define STRINGS "STRINGS"

const char *const subtitle_folders[LANGUAGE_COUNT] = { "en", "fr", "de", "it", "es" };

/* Each line of the men in the town is there two times, as one recording, and has one file. */
const char subtitle_names[SUBTITLE_VOICES][9] =
{
    "", "", "", "", "", "", "", "",
    "FEMALE10", "SKINER02", "RONIN05", "RONIN04", "", "", "FEMALE08", "FEMALE01",
    "", "RONIN03", "RONIN06", "", "RAZPIL02", "ALUKA03", "MORLOC01", "MALEA08",
    "MALEA08", "", "", "", "ALUKA05", "FEMALE02", "MALEA02", "MALEA02",
    "FEMALE06", "SKINER04", "", "ALUKA01", "MALEA01", "MALEA01", "SKINER06", "FEMALE03",
    "MALEA04", "MALEA04", "KANOPN01", "KANPIL05", "ALUKA06", "", "MORLOC04", "",
    "RONIN07", "MALEA13", "MALEA13", "MALEA09", "MALEA09", "MALEA03", "MALEA03", "MORLOC05",
    "MALEA14", "MALEA14", "FEMALE04", "MALEA15", "MALEA15", "RAZPIL25", "RONIN08", "FEMALE07",
    "MALEA07", "MALEA07", "ALUKA02", "FEMALE09", "MALEA16", "ALUKA04", "RONIN02", "FEMALE13",
    "ALUKA07", "KANKRT23", "FEMALE15", "MALEA10", "MALEA10", "MALEA11", "MALEA11", "ELDCLS01",
    "RAZSKN03", "SKINER03", "", "SKINER07", "", "ELDOPN01", "", "SKINER05",
    "FEMALE11", "WALLCR02", "MORLOC03", "RONIN01", "", "MALEA12", "MALEA12", "SKINER08",
    "", "WALLCR06", "", "RAZEGL08", "FEMALE12", "WALLCR07", "", "RAZALU02",
    "WALLCR04", "MORLOC06", "MORLOC02", "RAZEGL05", "WALLCR05", "WRAITH01", "FEMALE14", "RAZEGL04",
    "RAZEGL03", "WRAITH04", "", "", "RAZSKN02", "MORLOC07", "ARIMSC01", "RAZKRT03",
    "RAZALU01", "RAZEGL06", "", "MALEA06", "MALEA06", "SLUAGH01", "ARIKRT22", "ACLALU01",
    "RAZALU21", "ARIKRT21", "SLUAGH02", "", "WALLCR03", "ACLALU21", "RAZTRN02", "ARIKRT20",
    "WRAITH05", "", "MALEA05", "MALEA05", "", "", "ACLALU04", "WRAITH03",
    "MOBMSC01", "SLUAGH03", "", "", "", "", "", "RAZEGL07",
    "WRAITH02", "KANPIL01", "ELDEGL04", "", "ELDSKN20", "", "", "",
    "ELDUND02", "ACLALU06", "ELDOPN02", "ACLALU02", "SCLSKN26", "RAZKRT20", "RAZTRN01", "",
    "FEMALE05", "RAZPIL23", "WALLCR01", "", "RAZTRN30", "ACLALU23", "WALLCR08", "RAZPIL21",
    "RAZUCT04", "RAZSKN05", "", "", "RAZPIL22", "KANKRT22", "RAZASH04", "ELDEGL03",
    "", "RAZASH05", "ACLALU03", "MCLMOR20", "RAZALU05", "RCLASH10", "", "RAZPIL09",
    "ELDEGL06", "", "RAZALU03", "RAZKRT01", "", "RAZRZC04", "", "ACLALU22",
    "RAZOPN22", "", "ELDPIL20", "RAZALU04", "KANPIL06", "RAZEGL02", "RAZSKN23", "ARIPIL21",
    "MCLASH07", "", "", "RCLASH06", "", "RAZOPN04", "", "RAZKRT02",
    "RAZKRT21", "SKINER01", "", "RAZORC23", "", "", "RCLASH03", "KANORC06",
    "KANPIL02", "GRDTMB01", "", "RAZUCT01", "RAZPIL01", "", "ELDEGL01", "",
    "", "RAZALU24", "RAZPIL08", "RAZORC35", "SCLSKN04", "", "RAZOPN03", "ELDUND21",
    "ELDMSC30", "", "", "RAZPIL07", "ACLALU05", "ELDMSC32", "RAZUND03", "RAZORC02",
    "RAZPIL05", "", "RAZUND01", "", "RAZORC03", "RAZOPN11", "", "ELDTRN24",
    "ELDMSC06", "WCLCAT01", "", "RAZUCT02", "ELDTRN05", "ARIKRT02", "RAZORC36", "",
    "ELDCAT21", "ACLALU08", "MCLMOR02", "RAZSKN21", "WCLCAT08", "RCLASH02", "RAZASH03", "RAZPIL20",
    "", "RAZOPN07", "RAZTRN03", "SCLSKN25", "", "", "RAZOPN05", "",
    "RAZMOR03", "ACLALU12", "ARIPIL01", "", "RAZORC34", "RAZALU20", "", "",
    "ELDTRN21", "", "ELDORC31", "RAZASH20", "MCLMOR21", "RAZMOR20", "", "",
    "SCLSKN01", "PRIUCT02", "KANORC04", "RAZORC38", "ELDTMB02", "RCLASH01", "RAZCAT01", "GRDTMB02",
    "RAZMOR21", "ELDUND01", "ELDUND20", "ARIHNT02", "", "RAZMOR01", "RAZORC31", "ACLALU11",
    "ELDORC30", "", "PRIUCT01", "RAZORC20", "ELDEGL02", "RAZSKN04", "RAZTMB31", "ELDRZC20",
    "", "ELDPIL01", "MCLMOR01", "RAZRZC02", "", "RAZCTY20", "ELDTRN23", "RAZPIL27",
    "RCLASH04", "", "RAZOPN10", "RAZUCT03", "ELDTRN25", "", "ELDTMB20", "PRIUCT03",
    "ELDTRN02", "RAZCTY01", "RAZTMB21", "", "RAZASH06", "", "ELDTRN06", "",
    "RAZTMB20", "KANKRT02", "RAZORC37", "ELDPIL24", "", "ACLALU20", "ELDPIL21", "KANPIL09",
    "ARIPIL04", "RAZORC01", "ELDMSC05", "KANKRT04", "", "RAZORC39", "", "RAZORC33",
    "RAZASH02", "ELDTMB01", "RAZOPN08", "", "RAZORC21", "RAZALU23", "RAZRZC03", "ELDTMB22",
    "", "ARIHNT01", "", "", "ELDTRN22", "", "RAZEGL01", "RAZTMB02",
    "ELDHNT09", "RAZKRT22", "SCLSKN27", "ELDTRN01", "RAZSAC01", "RAZCTY02", "RAZCAT02", "RAZOPN21",
    "ELDCAT22", "", "ARIPIL20", "SCLSKN02", "ELDUND22", "RAZTMB30", "ELDTRN07", "RAZPIL04",
    "ELDHNT01", "KANKRT01", "RAZPIL03", "ELDMSC03", "ELDCAT23", "ELDMSC04", "ARIHNT03", "ELDHNT05",
    "RAZPIL30", "KANORC05", "ELDMSC31", "ELDHNT10", "RAZASH01", "ARIALU20", "ELDSKN23", "ELDMSC34",
    "RAZOPN02", "ELDMSC33", "ARIKRT01", "RAZPIL06", "KANKRT20", "ELDTRN03", "", "RAZMOR02",
    "RAZRZC01", "RAZCTY03", "ELDHNT03", "RAZCAT21", "ELDHNT04", "ELDALU20", "KANKRT21", "ELDALU22",
    "KANKRT03", "ELDALU21", "", "ELDSKN22", "RAZORC22", "KANORC03", "ELDMSC01", "RAZSKN20",
    "ELDHNT02", "MOBMSC02", "ELDMSC02", "KANPIL04", "MOBMSC03", "ELDTRN08", "ELDCLS03", "ELDSKN21",
    "ELDASH21", "ELDCAT20", "WCLCAT03", "ARIPIL03", "RAZORC32", "ELDUND03", "RAZOPN09", "ELDTMB21",
    "RAZTMB03", "ELDHNT08", "ELDHNT06", "ELDMSC07", "RAZPIL24", "RAZOPN20", "RAZOPN01", "RAZPIL26",
    "RAZSKN01", "ELDPIL22", "RAZTRN04", "ELDCLS02", "SCLSKN03", "ARIPIL02", "ELDTRN04", "KANORC20",
    "KANORC02", "ELDHNT07", "WCLCAT02", "KANORC07", "ELDASH20", "RAZCAT20", "RAZOPN00", "KANPIL03",
    "ELDPIL23", "ELDORC20", "RAZTMB01", "RAZCAT03", "ELDEGL05", "KANORC01", "RAZORC30"
};

/* --- a copy of the Remaster's files --- */

void language_copy_path(const char *folder, int language, const char *name, const char *end, char *out, size_t size)
{
    char lost[MAX_PATH];

    lost_levels_folder(lost, sizeof(lost));
    snprintf(out, size, "%s\\%s\\%s\\%s%s", lost, folder, subtitle_folders[language], name, end);
}

int language_copy_complete(const char *folder, int language)
{
    char path[MAX_PATH];

    language_copy_path(folder, language, COMPLETE, ".TXT", path, sizeof(path));

    return lost_levels_write_file(path, "", 0, NULL, 0);
}

static int is_copied(const char *folder, int language)
{
    char path[MAX_PATH];

    language_copy_path(folder, language, COMPLETE, ".TXT", path, sizeof(path));

    return GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
}

int language_copy_found(const char *folder, int language)
{
    char remaster[MAX_PATH];

    return is_copied(folder, language) || lost_levels_find_remaster(remaster, sizeof(remaster));
}

int language_copy_get(const char *folder, int language, int (*copy)(const char *remaster, int language))
{
    char remaster[MAX_PATH];

    return is_copied(folder, language) || (lost_levels_find_remaster(remaster, sizeof(remaster)) && copy(remaster, language));
}

int language_copy_file(const char *remaster, const char *from, const char *folder, int language, const char *name, const char *end)
{
    char path[MAX_PATH];
    unsigned char *data;
    long size = 0;
    int ok;

    snprintf(path, sizeof(path), "%s\\%s\\%s\\%s%s", remaster, from, subtitle_folders[language], name, end);
    data = lost_levels_read_file(path, &size);
    language_copy_path(folder, language, name, end, path, sizeof(path));
    ok = (data != NULL) && lost_levels_write_file(path, data, (size_t)size, NULL, 0);
    free(data);

    return ok;
}

/* --- the text of a voice --- */

int subtitle_file_load(const char *path, char text[SUBTITLE_FILE_SIZE])
{
    FILE *file = fopen(path, "rb");

    text[0] = '\0';

    if (file == NULL)
    {
        return 0;
    }

    text[fread(text, 1, SUBTITLE_FILE_SIZE - 1, file)] = '\0';
    fclose(file);

    return 1;
}

int subtitle_file_entries(char *text, SubtitleEntry entries[SUBTITLE_ENTRIES])
{
    char *line = (strncmp(text, "\xEF\xBB\xBF", 3) == 0) ? text + 3 : text;     /* the mark that some editors write first */
    char *next;
    int count;

    for (count = 0; (line != NULL) && (count < SUBTITLE_ENTRIES); line = next)
    {
        int minutes = 0, seconds = 0, thousandths = 0, used = 0;

        next = strchr(line, '\n');

        if (next != NULL)
        {
            *next++ = '\0';
        }

        if (*line == '[')
        {
            sscanf(line, "[%d:%d:%d]%n", &minutes, &seconds, &thousandths, &used);
        }

        if ((used == 0) && ((*line == '[') || (count > 0)))
        {
            continue;       /* a damaged time, or an empty line at the end */
        }

        line += used;
        line[strcspn(line, "\r")] = '\0';
        entries[count].from = (minutes * 60 + seconds) * 1000 + thousandths;
        entries[count++].text = line + strspn(line, " ");
    }

    return count;
}

/* --- the copy of the texts --- */

/* the length of a voice, in samples. All languages have the same rate. 0 when it is not known */
static double voice_length(const char *remaster, int language, const char *name)
{
    enum { LAST_PAGE = 65536 };     /* a page of an Ogg file is not larger, and the last one has the length */

    char path[MAX_PATH];
    unsigned char *data;
    double length = 0;
    long size = 0, at;

    snprintf(path, sizeof(path), "%s\\TRACKS\\%s\\%s.OGG", remaster, subtitle_folders[language], name);
    data = lost_levels_read_file(path, &size);

    for (at = size - 14; (data != NULL) && (at >= 0) && (at > size - LAST_PAGE); at--)
    {
        if (memcmp(&data[at], "OggS", 4) == 0)
        {
            unsigned int samples;

            memcpy(&samples, &data[at + 6], sizeof(samples));
            length = samples;
            break;
        }
    }

    free(data);

    return length;
}

/* the text that starts nearest to this time, or -1. The empty ones, which clear the screen, do not count */
static int nearest_text(const SubtitleEntry *entries, int count, int time)
{
    int best = -1, i;

    for (i = 0; i < count; i++)
    {
        if ((*entries[i].text != '\0') && ((best < 0) || (abs(entries[i].from - time) < abs(entries[best].from - time))))
        {
            best = i;
        }
    }

    return best;
}

/* The length of the two voices gives about the right time. A text and one of the voice's own start
 * together when none is nearer to either of them. */
void subtitle_file_times(SubtitleEntry *entries, int count, const SubtitleEntry *spoken, int spoken_count, double scale)
{
    enum { NEAR_ENOUGH = 2000 };

    SubtitleEntry scaled[SUBTITLE_ENTRIES];
    int i;

    for (i = 0; i < count; i++)
    {
        scaled[i].from = (int)(entries[i].from * scale + 0.5);
        scaled[i].text = entries[i].text;
    }

    for (i = count - 1; i >= 0; i--)
    {
        int own = scaled[i].from, near_one = nearest_text(spoken, spoken_count, own);
        int time = (near_one >= 0) ? spoken[near_one].from : own;

        entries[i].from = ((abs(time - own) < NEAR_ENOUGH) && (nearest_text(scaled, count, time) == i)) ? time : own;

        if ((i + 1 < count) && (entries[i].from > entries[i + 1].from))
        {
            entries[i].from = entries[i + 1].from;      /* an empty one, before a text that has moved */
        }
    }
}

/* the Remaster's text of a voice: 1 when it has the file */
static int read_remaster(const char *remaster, int language, const char *name, char text[SUBTITLE_FILE_SIZE])
{
    char path[MAX_PATH];

    snprintf(path, sizeof(path), "%s\\TEXT\\%s\\%s.TXT", remaster, subtitle_folders[language], name);

    return subtitle_file_load(path, text);
}

static int copy_voice(const char *remaster, int language, const char *name)
{
    static char text[SUBTITLE_FILE_SIZE], english_text[SUBTITLE_FILE_SIZE], out[SUBTITLE_FILE_SIZE + 32 * SUBTITLE_ENTRIES];
    SubtitleEntry entries[SUBTITLE_ENTRIES], english[SUBTITLE_ENTRIES];
    char path[MAX_PATH];
    int count, i, length = 0;

    if (!read_remaster(remaster, language, name, text))
    {
        return 0;
    }

    count = subtitle_file_entries(text, entries);

    if (language != LANGUAGE_ENGLISH)
    {
        double own = voice_length(remaster, language, name), spoken = voice_length(remaster, LANGUAGE_ENGLISH, name);

        read_remaster(remaster, LANGUAGE_ENGLISH, name, english_text);
        subtitle_file_times(entries, count, english, subtitle_file_entries(english_text, english), ((own > 0) && (spoken > 0)) ? spoken / own : 1);
    }

    for (i = 0; i < count; i++)
    {
        int time = entries[i].from;

        length += snprintf(out + length, sizeof(out) - length, "[%d:%02d:%03d] %s\n", time / 60000, time / 1000 % 60, time % 1000, entries[i].text);
    }

    language_copy_path(TEXTS, language, name, ".TXT", path, sizeof(path));

    return lost_levels_write_file(path, out, (size_t)length, NULL, 0);
}

int subtitle_files_copy(const char *remaster, int language)
{
    int ok = language_copy_file(remaster, "TEXT", TEXTS, language, STRINGS, ".TXT"), i;

    for (i = 0; ok && (i < SUBTITLE_VOICES); i++)
    {
        ok = (subtitle_names[i][0] == '\0') || copy_voice(remaster, language, subtitle_names[i]);
    }

    return ok && language_copy_complete(TEXTS, language);
}

/* --- the game's and the launcher's questions --- */

int subtitle_files_found(int language)
{
    return language_copy_found(TEXTS, language);
}

int subtitle_files_get(int language)
{
    return language_copy_get(TEXTS, language, subtitle_files_copy);
}

FILE *subtitle_file_strings(int language)
{
    char path[MAX_PATH];

    language_copy_path(TEXTS, language, STRINGS, ".TXT", path, sizeof(path));

    return fopen(path, "rb");
}

int subtitle_file_read(int voice, int language, char text[SUBTITLE_FILE_SIZE])
{
    char folder[MAX_PATH], path[MAX_PATH];

    game_folder_own(folder, sizeof(folder));
    snprintf(path, sizeof(path), "%s\\subtitles\\%s\\%d.txt", folder, subtitle_folders[language], voice);

    if (subtitle_file_load(path, text))
    {
        return 1;
    }

    if ((voice >= SUBTITLE_VOICES) || (subtitle_names[voice][0] == '\0'))
    {
        return 0;
    }

    language_copy_path(TEXTS, language, subtitle_names[voice], ".TXT", path, sizeof(path));

    return subtitle_file_load(path, text);
}

int subtitle_files_language(void)
{
    char remaster[MAX_PATH], path[MAX_PATH + 40], line[256], name[32];
    int language = LANGUAGE_ENGLISH, i;
    FILE *file = NULL;

    if (lost_levels_find_remaster(remaster, sizeof(remaster)))
    {
        /* "<library>\steamapps\common\Soul Reaver I-II\1" */
        snprintf(path, sizeof(path), "%s\\..\\..\\..\\appmanifest_2521380.acf", remaster);
        file = fopen(path, "r");
    }

    if (file == NULL)
    {
        return language;
    }

    while (fgets(line, sizeof(line), file) != NULL)
    {
        if (sscanf(line, " \"language\" \"%31[^\"]\"", name) == 1)
        {
            for (i = 0; i < LANGUAGE_COUNT; i++)
            {
                language = (_stricmp(name, port_language_names[i]) == 0) ? i : language;
            }

            break;
        }
    }

    fclose(file);

    return language;
}
