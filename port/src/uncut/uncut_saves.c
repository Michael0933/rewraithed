/*
 * -uncut: saves of its own. Its rooms, objects and events are not those of the
 * retail game, so neither shows the saves of the other.
 *
 *  - A save has another name on the card. The game's menu lists only the names
 *    that start with its own ID. Called from func_88002164 and func_880021D0 in
 *    mcardx.c (fixups).
 *  - The card in port 1 is memcard1-uncut.mcd, so both have room for three saves.
 *    Called from card_load in memcard.c.
 *  - Before, both used memcard1.mcd. The first start without the new card moves
 *    the saves of -uncut there. The old card stays as memcard1-before-uncut.mcd.
 *  - Such a save can have begun in retail, where aluka47 is the Fire Forge. Here that
 *    is huba12, and aluka47 is the Water Forge, which starts only when its event has 0.
 *    So the old forge's event moves to huba12. Called from SAVE_RestoreGame (fixup).
 */
#include "common.h"
#include "card_image.h"
#include "Game/SAVEINFO.h"
#include "daylight.h"
#include "uncut_saves.h"
#include "port_options.h"

#define ID_SIZE       12
#define SAVE_START    384      /* the save's header, with one icon */
#define SAVE_VERSION  21796    /* SAVE_UpdateGlobalSaveTracker */
#define WATER_FORGE   21429    /* aluka47 */
#define FIRE_FORGE    7008     /* huba12 */
#define FIRE_DONE     2        /* the Water Forge leaves 1 */

const char *port_save_id(const char *id)
{
    return port_has_flag("-uncut") ? "BASLUS-UNCUT" : id;
}

/* A save of -uncut has the time of day (port_daylight_save). In a save of the retail game,
 * SAVE_NOT_UNCUT is the sign bit of the flags. */
static int from_uncut(const unsigned char *card, int block)
{
    const char *name = (const char *)&card[block * FRAME_SIZE + 10];
    const GlobalSaveTracker *save = (const GlobalSaveTracker *)&card[block * BLOCK_SIZE + SAVE_START];

    return (strncmp(&name[ID_SIZE], "kain ", 5) == 0) && (save->saveVersion == SAVE_VERSION) &&
           ((save->flags >> SAVE_MINUTE_SHIFT) > 0);
}

/* The chain of a damaged card can lead into another file, which stays. */
static void free_file(unsigned char *card, int block)
{
    unsigned char *frame = &card[block * FRAME_SIZE];

    do
    {
        block = (frame[8] | (frame[9] << 8)) + 1;
        frame[0] = DIR_FREE | (frame[0] & 0xF);
        frame_checksum(frame);
        frame = &card[block * FRAME_SIZE];
    } while ((block <= CARD_BLOCKS) && ((frame[0] == DIR_MIDDLE) || (frame[0] == DIR_LAST)));
}

/* Leaves the saves of -uncut on the card, with their new name, or all other files.
 * Discs of two languages can each have a save A. Then the second one does not move. */
static int split(unsigned char *card, int uncut)
{
    int letters = 0;
    int moved = 0;
    int block;

    for (block = 1; block <= CARD_BLOCKS; block++)
    {
        unsigned char *frame = &card[block * FRAME_SIZE];
        int letter = 1 << (frame[10 + ID_SIZE + 5] & 31);
        int moves;

        if (frame[0] != DIR_FIRST)
        {
            continue;
        }

        moves = from_uncut(card, block) && !(letters & letter);

        if (moves)
        {
            letters |= letter;
            moved++;
        }

        if (moves != uncut)
        {
            free_file(card, block);
        }
        else if (uncut)
        {
            memcpy(&frame[10], port_save_id(NULL), ID_SIZE);
            frame_checksum(frame);
        }
    }

    return moved;
}

static int write_card(const char *path, const unsigned char *card)
{
    FILE *f = fopen(path, "wb");
    int done = (f != NULL) && (fwrite(card, 1, CARD_SIZE, f) == CARD_SIZE);

    if ((f != NULL) && (fclose(f) != 0))
    {
        done = 0;
    }

    if (!done)
    {
        fprintf(stderr, "[rewraithed] memcard: cannot write '%s'\n", path);
    }

    return done;
}

/* The new card comes first and the old one last, so each save is always in a file. */
static void move_saves(const char *old, const char *backup, const char *new)
{
    static unsigned char card[CARD_SIZE];
    static unsigned char saves[CARD_SIZE];
    FILE *f = fopen(old, "rb");
    int whole = (f != NULL) && (fread(card, 1, CARD_SIZE, f) == CARD_SIZE);
    int moved;

    if (f != NULL)
    {
        fclose(f);
    }

    if (!whole)
    {
        return;
    }

    memcpy(saves, card, CARD_SIZE);
    moved = split(saves, 1);

    if (moved == 0)
    {
        return;
    }

    if (!write_card(new, saves))
    {
        remove(new);
        return;
    }

    printf("[rewraithed] memcard: moved the saves of -uncut to '%s' (%d)\n", new, moved);

    if (write_card(backup, card))
    {
        split(card, 0);
        write_card(old, card);
    }
}

const char *port_uncut_card(const char *folder)
{
    char old[1100];
    char backup[1100];
    char new[1100];
    FILE *f;

    if (!port_has_flag("-uncut"))
    {
        return "";
    }

    snprintf(old, sizeof(old), "%s/memcard1.mcd", folder);
    snprintf(backup, sizeof(backup), "%s/memcard1-before-uncut.mcd", folder);
    snprintf(new, sizeof(new), "%s/memcard1-uncut.mcd", folder);

    f = fopen(new, "rb");

    if (f != NULL)
    {
        fclose(f);
    }
    else
    {
        move_saves(old, backup, new);
    }

    return "-uncut";
}

void port_uncut_restore_forge(void)
{
    SavedEventSmallVars *forge = (SavedEventSmallVars *)SAVE_GetSavedEvent(WATER_FORGE, 1);

    if (port_has_flag("-uncut") && (forge != NULL) && (forge->eventVariables[0] == FIRE_DONE))
    {
        SAVE_DeleteSavedEvent(FIRE_FORGE, 1);
        forge = (SavedEventSmallVars *)SAVE_GetSavedEvent(WATER_FORGE, 1);     /* it moved */
        forge->areaID = FIRE_FORGE;
    }
}
