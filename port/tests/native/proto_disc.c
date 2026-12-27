/*
 * The discs that -uncut requires (port/shared/proto_disc.c), found among small
 * invented disc images. And the maps that the launcher takes from each disc
 * (port/shared/proto_areas.c), whatever its folder is called.
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "proto_areas.h"
#include "proto_disc.h"
#include "disc_image.h"

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

static char root[64];

static void save(const char *folder)
{
    char path[128];

    snprintf(path, sizeof(path), "%s/proto/%s", root, folder);
    mkdir(path, 0700);
    strcat(path, "/KAIN2.img");
    disc_write(path, SECTOR, IMAGE_SECTORS);
}

static void drop(const char *folder)
{
    char path[128];

    snprintf(path, sizeof(path), "%s/proto/%s/KAIN2.img", root, folder);
    unlink(path);
    *strrchr(path, '/') = '\0';
    rmdir(path);
}

static void save_early(const char *folder, unsigned city12, unsigned city16)
{
    disc_early(HASH_CITY12, city12, HASH_CITY16, city16);
    save(folder);
}

static void save_caves(const char *folder, unsigned mrlock7, unsigned mrlock8)
{
    disc_early(HASH_MRLOCK7, mrlock7, HASH_MRLOCK8, mrlock8);
    save(folder);
}

static void save_later(const char *folder, int cost)
{
    disc_later(cost);
    save(folder);
}

static int is_in(ProtoDisc disc, const char *folder)
{
    char found[256] = "";

    return proto_disc_locate(disc, found, sizeof(found), NULL, 0) && (strstr(found, folder) != NULL);
}

static int has_index(const char *date)
{
    char path[128];
    struct stat st;

    snprintf(path, sizeof(path), "%s/proto/%s/areas/index.txt", root, date);

    return stat(path, &st) == 0;
}

/* how many prototypes have their maps after a "Load Earlier Areas" */
static int extract(void)
{
    char report[2000];

    return proto_areas_extract(NULL, NULL, report, sizeof(report));
}

static void maps_of_each_disc(void)
{
    char dates[8][PROTO_DATE_SIZE];
    char found[256];
    char path[160];
    struct stat before, after;

    save_early("winter", 24332, 25224);     /* a disc without a date, in a folder that has none */
    assert(extract() == 0);
    disc_set_date(1905, 3, 4);                   /* no date of a game */
    save("winter");
    assert(extract() == 0);
    drop("winter");

    /* a game folder as the proto folder: the retail game's disc is no prototype */
    disc_retail();
    save("disc");
    snprintf(path, sizeof(path), "%s/proto/disc/KAIN2.img", root);
    disc_write(path, WHOLE_SECTOR, IMAGE_SECTORS);
    assert(extract() == 0);
    assert(!has_index("1999-07-28"));
    drop("disc");

    save_early("april", 24332, 25224);
    disc_set_date(1999, 4, 14);
    save("april");
    disc_set_date(1999, 7, 14);
    save("1999-06-18");                     /* the name of the folder comes first */
    disc_set_date(1999, 7, 14);
    save("july");
    disc_set_date(1999, 5, 12);
    snprintf(path, sizeof(path), "%s/proto/may.img", root);
    disc_write(path, SECTOR, IMAGE_SECTORS);    /* in no folder of its own */

    assert(extract() == 4);
    assert(has_index("1999-04-14") && has_index("1999-06-18") && has_index("1999-07-14") && has_index("1999-05-12"));
    assert(proto_areas_dates(dates, 8) == 4);
    assert((strcmp(dates[0], "1999-04-14") == 0) && (strcmp(dates[3], "1999-07-14") == 0));

    /* what is there is not made again */
    snprintf(path, sizeof(path), "%s/proto/1999-04-14/areas/index.txt", root);
    assert(chmod(path, 0400) == 0 && stat(path, &before) == 0);
    assert(extract() == 4);
    assert((stat(path, &after) == 0) && (before.st_ino == after.st_ino));

    /* but an index without its last line is */
    assert(chmod(path, 0600) == 0 && truncate(path, before.st_size - 1 - (long)strlen("format 1")) == 0);
    assert(extract() == 4);
    assert((stat(path, &after) == 0) && (before.st_size == after.st_size));

    /* where the July game finds its disc */
    assert(proto_disc_dated("1999-05-12", found, sizeof(found)) && (strstr(found, "may.img") != NULL));
    assert(!proto_disc_dated("1999-02-04", found, sizeof(found)));
    /* its folder is named by that day, the disc has another one */
    assert(proto_disc_dated("1999-06-18", found, sizeof(found)) && (strstr(found, "1999-06-18") != NULL));
}

static void missing(ProtoDisc disc, const char *why)
{
    char problem[300] = "";

    assert(!proto_disc_locate(disc, NULL, 0, problem, sizeof(problem)));
    assert(strstr(problem, why) != NULL);
}

static int plays(int version, const char *why)
{
    char path[128];
    char problem[256];
    char found[256];
    int ok;

    snprintf(path, sizeof(path), "%s/proto/game", root);
    ok = proto_disc_game_image(path, version, found, sizeof(found), problem, sizeof(problem));
    assert(strstr(found, "KAIN2.img") != NULL);

    return ok ? (why == NULL) : ((why != NULL) && (strstr(problem, why) != NULL));
}

/* the disc that each version of the game needs, and what is said of the others */
static void game_discs(void)
{
    static const char *const programs[] = { "SLUS_007.08;1", "SLES_020.25;1" };
    static const struct
    {
        int program, year, month, day, sectors;
        const char *retail, *july;
    } cases[] =
    {
        { 0, 1999, 7, 28, 96, NULL, "from July 28, 1999" },
        { 0, 1999, 7, 14, 96, "July 14, 1999", NULL },
        { 0, 1999, 1, 24, 96, "prototype from January 24, 1999", "from January 24, 1999" },
        { 1, 1999, 7, 6, 96, "another region", "from July 6, 1999" },
        { 0, 1999, 7, 28, 60, "incomplete", "from July 28, 1999" },
    };
    char path[128];
    size_t i;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
    {
        disc_new();
        disc_set_date(cases[i].year, cases[i].month, cases[i].day);
        disc_set_program(programs[cases[i].program]);
        save("game");
        snprintf(path, sizeof(path), "%s/proto/game/KAIN2.img", root);

        /* only the data of each sector: no disc to play, whichever it is */
        assert(!proto_disc_is_game(path, GAME_RETAIL, NULL, 0));

        disc_write(path, WHOLE_SECTOR, cases[i].sectors);
        assert(plays(GAME_RETAIL, cases[i].retail) && plays(GAME_JULY14, cases[i].july));
        drop("game");
    }

    disc_new();
    memset(disc_image + 17 * SECTOR, 0, SECTOR);     /* no BIGFILE.DAT */
    save("game");
    assert(plays(GAME_RETAIL, "not a disc of Soul Reaver"));
    drop("game");
}

static void write_text(const char *path, const char *text)
{
    FILE *f = fopen(path, "w");

    assert((f != NULL) && (fputs(text, f) >= 0) && (fclose(f) == 0));
}

/* rewraithed.ini, with the player's own folder for the prototypes */
static void choose_folder(const char *folder)
{
    char path[128];
    char text[256];

    snprintf(path, sizeof(path), "%s/rewraithed.ini", root);
    snprintf(text, sizeof(text), "[Folders]\nProto=%s\n", folder);
    write_text(path, text);
}

/* each disc, whatever the player calls the folder and the image */
static void forms_of_a_disc(void)
{
    static const struct
    {
        const char *name, *cue;
        int sectorSize;
    } forms[] =
    {
        { "KAIN2.img", NULL, SECTOR },
        { "KAIN2.IMG", NULL, WHOLE_SECTOR },
        { "a.bin", NULL, SECTOR },
        { "a.bin", NULL, WHOLE_SECTOR },
        { "a (Track 1).bin", "a.cue", WHOLE_SECTOR },
        { "a (Track 1).bin", "a.cue", SECTOR },
        { "track1.dat", "a.cue", WHOLE_SECTOR },     /* only the .cue names it */
        { "Legacy Of Kain - Soul Reaver (USA) (Beta 1999-05-21).img", NULL, WHOLE_SECTOR },
    };
    static const char *const folders[] = { "qwe 12 (x)", "." };     /* "." is the proto folder itself */
    int disc, i, other;

    for (disc = 0; disc < PROTO_DISC_COUNT; disc++)
    {
        for (i = 0; i < 2 * COUNT(forms); i++)
        {
            const char *name = forms[i / 2].name, *cueName = forms[i / 2].cue;
            char folder[128], path[256], cue[256], text[256], found[256] = "";

            snprintf(folder, sizeof(folder), "%s/proto/%s", root, folders[i % 2]);
            mkdir(folder, 0700);
            snprintf(path, sizeof(path), "%s/%s", folder, name);
            snprintf(cue, sizeof(cue), "%s/%s", folder, (cueName != NULL) ? cueName : "none");
            disc_prototype(disc);
            disc_write(path, forms[i / 2].sectorSize, IMAGE_SECTORS);

            if (cueName != NULL)
            {
                snprintf(text, sizeof(text), "FILE \"%s\" BINARY\n  TRACK 01 MODE2/2352\n", name);
                write_text(cue, text);
            }

            for (other = 0; other < PROTO_DISC_COUNT; other++)
            {
                assert(proto_disc_locate(other, found, sizeof(found), NULL, 0) == (other == disc));
            }

            assert(strstr(found, name) != NULL);
            unlink(path);
            unlink(cue);
            rmdir(folder);      /* "." stays */
        }
    }
}

/* some discs next to the game, the others in the folder that the player chose */
static void two_folders(void)
{
    char chosen[128], path[160];
    int disc;

    snprintf(chosen, sizeof(chosen), "%s/mine", root);
    mkdir(chosen, 0700);

    for (disc = 0; disc < PROTO_DISC_COUNT; disc++)
    {
        disc_prototype(disc);
        snprintf(path, sizeof(path), "%s/%s/%d.img", root, (disc % 2) ? "mine" : "proto", disc);
        disc_write(path, SECTOR, IMAGE_SECTORS);
    }

    missing(PROTO_DISC_MAY, "May 12, 1999");
    choose_folder(chosen);

    for (disc = 0; disc < PROTO_DISC_COUNT; disc++)
    {
        assert(proto_disc_locate(disc, NULL, 0, NULL, 0));
    }

    snprintf(path, sizeof(path), "rm -r %s/mine %s/proto/*.img %s/rewraithed.ini", root, root, root);
    assert(system(path) == 0);
}

/* no disc for -uncut: the retail game's, a cut one, and a folder without an image */
static void no_disc(void)
{
    char path[128];
    int disc;

    snprintf(path, sizeof(path), "%s/proto/x/KAIN2.img", root);

    for (disc = 0; disc < PROTO_DISC_COUNT; disc++)
    {
        disc_retail();
        save("x");
        missing(disc, "is the ");
        disc_prototype(disc);
        disc_write(path, SECTOR, 17);       /* it ends before its files */
        missing(disc, "is the ");
        unlink(path);
        missing(disc, "No disc image");
        drop("x");
    }
}

int main(void)
{
    char exe[256];
    char path[128];
    ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);

    /* the proto folder is the one next to the AppImage */
    assert(n > 0);
    exe[n] = '\0';
    *strrchr(exe, '/') = '\0';
    strcpy(root, "/tmp/proto_disc.XXXXXX");
    assert(mkdtemp(root) != NULL);
    snprintf(path, sizeof(path), "%s/Rewraithed", root);
    setenv("APPDIR", exe, 1);
    setenv("APPIMAGE", path, 1);
    snprintf(path, sizeof(path), "%s/proto", root);
    mkdir(path, 0700);

    missing(PROTO_DISC_FEBRUARY, "No disc image");
    missing(PROTO_DISC_APRIL, "No disc image");

    /* July has April's files with other costs, January has rooms of other sizes */
    save_later("july", 1);
    save_early("january", 24332, 25220);
    missing(PROTO_DISC_FEBRUARY, "February 4, 1999");
    missing(PROTO_DISC_APRIL, "April 14, 1999");
    save_early("january", 24328, 25224);
    missing(PROTO_DISC_FEBRUARY, "February 4, 1999");

    /* one disc does not stand in for the other */
    save_later("spring", 0);
    assert(is_in(PROTO_DISC_APRIL, "spring"));
    missing(PROTO_DISC_FEBRUARY, "February 4, 1999");
    drop("spring");
    save_early("winter", 24332, 25224);
    assert(is_in(PROTO_DISC_FEBRUARY, "winter"));
    missing(PROTO_DISC_APRIL, "April 14, 1999");
    save_later("spring", 0);
    assert(is_in(PROTO_DISC_FEBRUARY, "winter") && is_in(PROTO_DISC_APRIL, "spring"));
    missing(PROTO_DISC_FEBRUARY_16, "February 16, 1999");

    /* the two of February differ in the caves, which are smaller in the first */
    save_caves("caves", 71310, 80562);
    missing(PROTO_DISC_FEBRUARY_16, "February 16, 1999");
    save_caves("caves", 77382, 78130);
    missing(PROTO_DISC_FEBRUARY_16, "February 16, 1999");
    save_caves("caves", 77382, 80562);
    assert(is_in(PROTO_DISC_FEBRUARY_16, "caves") && is_in(PROTO_DISC_FEBRUARY, "winter"));

    /* May's is known by its day alone */
    missing(PROTO_DISC_MAY, "May 12, 1999");
    save_later("blossom", 1);
    disc_set_date(1999, 5, 11);
    save("blossom");
    missing(PROTO_DISC_MAY, "May 12, 1999");
    disc_set_date(1999, 5, 12);
    save("blossom");
    assert(is_in(PROTO_DISC_MAY, "blossom") && is_in(PROTO_DISC_APRIL, "spring"));
    drop("blossom");

    drop("january");
    drop("july");
    drop("spring");
    drop("winter");
    drop("caves");

    forms_of_a_disc();
    two_folders();
    no_disc();
    game_discs();
    maps_of_each_disc();
    snprintf(path, sizeof(path), "rm -rf %s", root);
    assert(system(path) == 0);
    puts("proto_disc: ok");

    return 0;
}
