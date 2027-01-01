/*
 * The files with the voices of a language: the sounds of the voices and of the intro movie, and the
 * texts of those sounds. All are from the player's Soul Reaver 1 & 2 Remastered.
 * The game copies them one time into "lost\voices\<language>" (language_copy_get in subtitle_files.c).
 *
 * Used by port/src/voices.c and port/src/subtitles.c, and by the launcher's QoLs (port/launcher/qols.c).
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "lost_levels.h"
#include "voice_files.h"

/* the folder of the copies in "lost" */
#define VOICES "voices"

/* The sounds without a text, and the second recording of each line of the men in the town. The
 * others have the name of their text (subtitle_names). */
static const struct { short voice; char name[9]; } own_names[] =
{
    { VOICE_INTRO, "KAININT" },
    { 0, "RAZMSC08" }, { 1, "RAZMSC04" }, { 2, "RAZMSC01" }, { 3, "RAZMSC07" }, { 4, "RAZMSC03" }, { 5, "KANPIL13" }, { 6, "RAZMSC06" },
    { 7, "KANPIL11" }, { 12, "MALEB19" }, { 13, "MALEA19" }, { 16, "RAZMSC02" }, { 19, "RAZMSC11" }, { 23, "MALEB08" }, { 25, "KANPIL12" },
    { 26, "RAZMSC10" }, { 27, "KANPIL08" }, { 30, "MALEB02" }, { 34, "RCLASH14" }, { 36, "MALEB01" }, { 40, "MALEB04" }, { 45, "RAZMSC05" },
    { 47, "FEMALE18" }, { 49, "MALEB13" }, { 51, "MALEB09" }, { 53, "MALEB03" }, { 56, "MALEB14" }, { 59, "MALEB15" }, { 64, "MALEB07" },
    { 75, "MALEB10" }, { 77, "MALEB11" }, { 82, "RAZOPN12" }, { 84, "RCLASH13" }, { 86, "WCLCAT09" }, { 92, "RCLASH08" }, { 93, "MALEB12" },
    { 96, "RAZMSC09" }, { 98, "RCLASH07" }, { 102, "FEMALE16" }, { 114, "SCLSKN21" }, { 115, "WCLCAT06" }, { 122, "FEMALE19" }, { 123, "MALEB06" },
    { 131, "MCLMOR05" }, { 137, "RAZOPN14" }, { 138, "MALEB05" }, { 140, "ALUKA10" }, { 141, "WRAITH08" }, { 146, "MALEB16" }, { 147, "WRAITH09" },
    { 148, "RCLASH09" }, { 149, "MALEB20" }, { 150, "MALEA20" }, { 155, "MORLOC11" }, { 157, "MORLOC10" }, { 158, "RCLASH05" }, { 159, "WCLCAT05" },
    { 167, "SCLSKN22" }, { 171, "RCLASH11" }, { 178, "KANPIL10" }, { 179, "KANORC08" }, { 184, "SCLSKN00" }, { 190, "SCLSKN20" }, { 193, "WCLCAT04" },
    { 196, "SLUAGH07" }, { 198, "MCLMOR04" }, { 201, "SKINER12" }, { 209, "MALEB17" }, { 210, "MALEA17" }, { 212, "MCLMOR06" }, { 214, "WCLCAT07" },
    { 218, "ACLALU09" }, { 220, "MORLOC12" }, { 221, "KANPIL07" }, { 226, "SCLSKN24" }, { 229, "RCLASH12" }, { 231, "MCLMOR03" }, { 232, "ACLALU07" },
    { 237, "ACLALU24" }, { 241, "WALLCR09" }, { 242, "MORLOC08" }, { 249, "RONIN11" }, { 251, "SKINER09" }, { 254, "WRAITH07" }, { 258, "ACLALU10" },
    { 263, "SCLSKN28" }, { 272, "MALEA18" }, { 276, "MALEB18" }, { 277, "WRAITH10" }, { 279, "SLUAGH05" }, { 283, "RONIN09" }, { 286, "RAZOPN13" },
    { 287, "ALUKA08" }, { 289, "MORLOC09" }, { 294, "RAZCLS01" }, { 295, "WALLCR10" }, { 308, "SKINER11" }, { 313, "SCLSKN29" }, { 320, "WRAITH06" },
    { 324, "SLUAGH06" }, { 329, "ALUKA09" }, { 333, "SLUAGH04" }, { 339, "WALLCR11" }, { 341, "RONIN13" }, { 343, "KANKRT05" }, { 348, "RONIN12" },
    { 356, "SKINER10" }, { 358, "WALLCR12" }, { 363, "ALUKA11" }, { 368, "SLUAGH08" }, { 370, "ALUKA12" }, { 371, "RAZKRT04" }, { 373, "SKINER13" },
    { 385, "WALLCR13" }, { 414, "FEMALE17" }, { 426, "RONIN10" }
};

static const char *sound_name(int voice)
{
    int i;

    for (i = 0; i < (int)(sizeof(own_names) / sizeof(own_names[0])); i++)
    {
        if (own_names[i].voice == voice)
        {
            return own_names[i].name;
        }
    }

    return subtitle_names[voice];
}

static int copy_voices(const char *remaster, int language)
{
    int ok = 1, i;

    for (i = VOICE_INTRO; ok && (i < SUBTITLE_VOICES); i++)
    {
        ok = language_copy_file(remaster, "TRACKS", VOICES, language, sound_name(i), ".OGG") &&
            ((i == VOICE_INTRO) || (subtitle_names[i][0] == '\0') || language_copy_file(remaster, "TEXT", VOICES, language, subtitle_names[i], ".TXT"));
    }

    return ok && language_copy_complete(VOICES, language);
}

int voice_files_found(int language)
{
    return language_copy_found(VOICES, language);
}

int voice_files_get(int language)
{
    return language_copy_get(VOICES, language, copy_voices);
}

unsigned char *voice_file_sound(int voice, int language, long *size)
{
    char path[MAX_PATH];

    language_copy_path(VOICES, language, sound_name(voice), ".OGG", path, sizeof(path));

    return lost_levels_read_file(path, size);
}

int voice_file_text(int voice, int language, char text[SUBTITLE_FILE_SIZE])
{
    char path[MAX_PATH];

    language_copy_path(VOICES, language, subtitle_names[voice], ".TXT", path, sizeof(path));

    return subtitle_file_load(path, text);
}
