/* Small disc images with invented files (C and C++). Each has only what tells its build: the table
 * format, the path hashes, the sizes and the date. The includer has proto_disc.h. */
#ifndef REWRAITHED_TEST_DISC_IMAGE_H
#define REWRAITHED_TEST_DISC_IMAGE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SECTOR          2048
#define WHOLE_SECTOR    2352
#define BIG_LBA         18
#define IMAGE_SECTORS   96
#define IMAGE_SIZE      (IMAGE_SECTORS * SECTOR)

/* the early builds' hashes of \kain2\area\city\bin\city12.drm and city16.drm,
 * and of mrlock\bin\mrlock7.drm and mrlock8.drm */
#define HASH_CITY12     0xDA952D30u
#define HASH_CITY16     0xDA972D30u
#define HASH_MRLOCK7    0xF2E705D8u
#define HASH_MRLOCK8    0xF2E785D8u

static unsigned char disc_image[IMAGE_SIZE];
static unsigned char *const disc_big = disc_image + BIG_LBA * SECTOR;

static void disc_put(unsigned char *p, unsigned v)
{
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
    p[2] = (unsigned char)(v >> 16);
    p[3] = (unsigned char)(v >> 24);
}

/* the volume and its root directory, with BIGFILE.DAT alone */
static void disc_new(void)
{
    unsigned char *volume = disc_image + 16 * SECTOR;
    unsigned char *dir = disc_image + 17 * SECTOR;

    memset(disc_image, 0, sizeof(disc_image));
    memcpy(volume + 1, "CD001", 5);
    disc_put(volume + 156 + 2, 17);
    disc_put(volume + 156 + 10, SECTOR);
    dir[0] = 46;
    disc_put(dir + 2, BIG_LBA);
    disc_put(dir + 10, IMAGE_SIZE - BIG_LBA * SECTOR);
    dir[32] = 11;
    memcpy(dir + 33, "BIGFILE.DAT", 11);
}

/* the day that the image has for its BIGFILE.DAT */
static void disc_set_date(int year, int month, int day)
{
    unsigned char *record = disc_image + 17 * SECTOR;

    record[18] = (unsigned char)(year - 1900);
    record[19] = (unsigned char)month;
    record[20] = (unsigned char)day;
}

/* the game's program, "SLUS_007.08;1" */
static void disc_set_program(const char *name)
{
    unsigned char *entry = disc_image + 17 * SECTOR + 46;

    entry[0] = 48;
    entry[32] = 13;
    memcpy(entry + 33, name, 13);
}

/* an early build: one flat table of 24-byte entries, here of two rooms */
static void disc_early(unsigned hash, unsigned size, unsigned otherHash, unsigned otherSize)
{
    disc_new();
    disc_put(disc_big, 2);
    disc_put(disc_big + 4, hash);
    disc_put(disc_big + 8, size);
    disc_put(disc_big + 16, SECTOR);
    disc_put(disc_big + 28, otherHash);
    disc_put(disc_big + 32, otherSize);
    disc_put(disc_big + 40, 16 * SECTOR);
}

/* a later build: one directory. The glyphs' costs are at 4 in the tune data. */
static void disc_later(int cost)
{
    unsigned char *drm = disc_big + 8 * SECTOR;

    disc_new();
    disc_put(disc_big, 1);
    disc_put(disc_big + 8, SECTOR);
    disc_put(disc_big + SECTOR, 2);
    disc_put(disc_big + SECTOR + 4, (unsigned)proto_hash_name("\\kain2\\object\\glphicon\\glphicon.crm"));
    disc_put(disc_big + SECTOR + 8, 8228);
    disc_put(disc_big + SECTOR + 12, 2 * SECTOR);
    disc_put(disc_big + SECTOR + 20, (unsigned)proto_hash_name("\\kain2\\object\\glphicon\\glphicon.drm"));
    disc_put(disc_big + SECTOR + 24, 2 * SECTOR);
    disc_put(disc_big + SECTOR + 28, 8 * SECTOR);
    disc_put(drm, 1);
    disc_put(drm + SECTOR + 0x1C, 0x40);
    drm[SECTOR + 0x40 + 5] = (unsigned char)cost;
}

/* the US release's disc, with whole sectors only (disc_write) */
static void disc_retail(void)
{
    disc_later(1);
    disc_set_date(1999, 7, 28);
    disc_set_program("SLUS_007.08;1");
}

/* the image of a disc that -uncut requires */
static void disc_prototype(int disc)
{
    switch (disc)
    {
    case PROTO_DISC_FEBRUARY:
        disc_early(HASH_CITY12, 24332, HASH_CITY16, 25224);
        break;
    case PROTO_DISC_FEBRUARY_16:
        disc_early(HASH_MRLOCK7, 77382, HASH_MRLOCK8, 80562);
        break;
    case PROTO_DISC_APRIL:
        disc_later(0);
        break;
    case PROTO_DISC_MAY:
        disc_later(1);
        disc_set_date(1999, 5, 12);
        break;
    default:
        fprintf(stderr, "disc_image.h has no image of the disc %d\n", disc);
        abort();
    }
}

/* the first sectors of the image, with 2048 or 2352 bytes each */
static void disc_write(const char *path, int sectorSize, int sectors)
{
    static unsigned char whole[IMAGE_SECTORS * WHOLE_SECTOR];
    const unsigned char *bytes = disc_image;
    FILE *f = fopen(path, "wb");
    int s;

    if (sectorSize == WHOLE_SECTOR)
    {
        memset(whole, 0, sizeof(whole));

        for (s = 0; s < IMAGE_SECTORS; s++)
        {
            memset(whole + s * WHOLE_SECTOR + 1, 0xFF, 10);
            whole[s * WHOLE_SECTOR + 15] = 2;
            memcpy(whole + s * WHOLE_SECTOR + 24, disc_image + s * SECTOR, SECTOR);
        }

        bytes = whole;
    }

    if ((f == NULL) || (fwrite(bytes, sectorSize, sectors, f) != (size_t)sectors) || (fclose(f) != 0))
    {
        perror(path);
        abort();
    }
}

#endif
