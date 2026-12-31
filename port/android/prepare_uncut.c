/* Windows host tool for tools/android_uncut.py. Use the launcher's validators and converter. */
#include <stdio.h>
#include <string.h>
#include "proto_disc.h"
#include "lost_levels.h"
#include "defiance_level.h"

static void progress(void *context, const char *line)
{
    (void)context;
    puts(line);
    fflush(stdout);
}

/* prepare [--check] [--remaster <folder>] [--defiance <folder>] */
int main(int argc, char **argv)
{
    char path[FOLDER_PATH], defiance[FOLDER_PATH], report[4096];
    const char *remaster_arg = NULL, *defiance_arg = NULL;
    int missing = 0, check = 0;
    for (int i = 1; i < argc; ++i)
    {
        if (!strcmp(argv[i], "--check")) check = 1;
        else if (!strcmp(argv[i], "--remaster") && i + 1 < argc) remaster_arg = argv[++i];
        else if (!strcmp(argv[i], "--defiance") && i + 1 < argc) defiance_arg = argv[++i];
        else
        {
            fprintf(stderr, "Unknown argument %s\n", argv[i]);
            return 1;
        }
    }
    for (int i = 0; i < PROTO_DISC_COUNT; ++i)
    {
        if (!proto_disc_locate(i, path, sizeof(path), NULL, 0))
        {
            fprintf(stderr, "Missing prototype %s\n", proto_disc_name(i));
            missing = 1;
            continue;
        }
        printf("Disc\t%d\t%s\n", i, path);
    }
    if (missing) return 1;
    if (check) return 0;

    game_folder(FOLDER_DISC, path, sizeof(path));
    char image[FOLDER_PATH];
    if (!proto_disc_image_in(path, image, sizeof(image)) ||
        !proto_disc_is_game(image, GAME_RETAIL, report, sizeof(report)))
    {
        fprintf(stderr, "Expected the US retail disc in %s\n", path);
        return 1;
    }
    /* before the conversion, which takes minutes */
    if (!(defiance_arg ? defiance_check(defiance_arg, defiance, sizeof(defiance))
                       : defiance_find(defiance, sizeof(defiance))))
    {
        fprintf(stderr, "Cannot find the installed Legacy of Kain: Defiance Remastered. Use --defiance to specify its folder.\n");
        return 1;
    }
    if (!(remaster_arg ? lost_levels_check_remaster(remaster_arg, path, sizeof(path))
                       : lost_levels_find_remaster(path, sizeof(path))))
    {
        fprintf(stderr, "Cannot find the installed Soul Reaver I-II remaster. Use --remaster to specify its folder.\n");
        return 1;
    }
    if (!lost_levels_extract(path, progress, NULL, report, sizeof(report)) || !lost_levels_ready())
    {
        fprintf(stderr, "Lost Levels conversion failed. %s\n", report);
        return 1;
    }
    /* it is there already when Steam has it */
    if (!defiance_converted() && !defiance_convert(defiance, report, sizeof(report)))
    {
        fprintf(stderr, "Cathedral Pinnacle conversion failed. %s\n", report);
        return 1;
    }
    return 0;
}
