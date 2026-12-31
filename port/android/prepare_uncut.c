/* Windows host tool for tools/android_uncut.py. Use the launcher's validators and converter. */
#include <stdio.h>
#include <string.h>
#include "proto_disc.h"
#include "lost_levels.h"

static void progress(void *context, const char *line)
{
    (void)context;
    puts(line);
    fflush(stdout);
}

int main(int argc, char **argv)
{
    char path[FOLDER_PATH], report[4096];
    int missing = 0;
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
    if (argc > 1 && !strcmp(argv[1], "--check")) return 0;

    game_folder(FOLDER_DISC, path, sizeof(path));
    char image[FOLDER_PATH];
    if (!proto_disc_image_in(path, image, sizeof(image)) ||
        !proto_disc_is_game(image, GAME_RETAIL, report, sizeof(report)))
    {
        fprintf(stderr, "Expected the US retail disc in %s\n", path);
        return 1;
    }
    if (!(argc > 1 ? lost_levels_check_remaster(argv[1], path, sizeof(path))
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
    return 0;
}
