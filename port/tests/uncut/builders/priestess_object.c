/* uncut_priestess_object.c: the Priestess' walk, her steps and her bank of sounds. The two objects and the banks are
 * small ones of the test's own. The result goes through the game's loader (RESOLVE.c), and the game's code reads the
 * lists of events (ANIMG2.c, INSTANCE.c, HUMAN.c). The voices are a stub (voice_sound.c has them). */
#include "uncut_priestess.h"
#include "uncut_priestess_object.h"
#include "uncut_voice_sound.h"
#include "../common/level_image.h"
#include "../common/object_files.h"
#include "Game/INSTANCE.h"
#include "Game/LOAD3D.h"
#include "Game/G2/ANIMG2.h"

enum { HUMAN_CLIPS = 25, HUMAN_RUN = 24, HER_CLIPS = 8, HER_RUN = 7, ROWS = 3, ROLES = 48, KEYS = 20, UNIT = 100, LATER = 4 };
enum { PRIESTESS_KIND = 0x12008, WORSHIPPER = 4 };          /* whatAmI, and the kind in the volume of a sound */
enum { PRIESTS, HUMAN, KAIN_SNF, KAIN_SMF, FORGE_SNF, FORGE_SMF, FILES };

static const char *const name[FILES] =
{
    "priests.drm", "human.drm", "kain.snf", "kain.smf", "aluka47.snf", "aluka47.smf"
};

typedef struct { short tick, sfx, kind, volume, pitch; } Step;

/* the steps of more than one kind of human */
static const Step walk[] = { { 1, 60, 1, 50, 7 }, { 2, 61, WORSHIPPER, 51, -8 }, { 2, 62, 2, 52, 0 }, { 9, 63, WORSHIPPER, 53, 9 } };
static const Step running[] = { { 0, 64, WORSHIPPER, 54, 10 }, { 3, 65, 3, 55, 11 }, { 6, 66, WORSHIPPER, 56, 12 } };

static SoundFile banks[FILES];
static int missing;             /* a file, or FILES */
static int voices;              /* the disc has them */
static Object *built;
static int addedFiles;

/* a clip with the steps, or with none for 0 */
static long add_clip(Drm *d, int sections, int mark, const Step *step, int steps)
{
    long list = (steps > 0) ? append(d, steps * 12 + 4) : 0;        /* in front of the clip, as on the disc */
    long clip = append(d, sizeof(G2AnimKeylist) + sections * 8), i;

    d->body[clip] = (unsigned char)sections;
    d->body[clip + offsetof(G2AnimKeylist, s0TailTime)] = UNIT;
    p16(d, clip + offsetof(G2AnimKeylist, keyCount), KEYS);

    for (i = 0; i < sections; i++)
    {
        const long data = clip + sizeof(G2AnimKeylist) + sections * 4 + i * 4;

        point_at(d, clip + sizeof(G2AnimKeylist) + i * 4, data);
        d->body[data] = (unsigned char)(mark + i);
    }

    if (steps > 0)
    {
        point_at(d, clip + offsetof(G2AnimKeylist, fxList), list);

        for (i = 0; i < steps; i++, list += 12)
        {
            d->body[list] = 0x30;
            p16(d, list + 2, step[i].tick);
            p16(d, list + 4, step[i].sfx);
            p16(d, list + 6, step[i].kind * 1000 + step[i].volume);
            p16(d, list + 8, step[i].pitch);
            p16(d, list + 10, 900);
        }

        p16(d, list, 0xFF00);
    }

    return clip;
}

static void make_human(int steps)
{
    Drm d = { 0 };
    long list, i;

    append(&d, sizeof(Object));
    list = append(&d, HUMAN_CLIPS * 4);
    point_at(&d, offsetof(Object, animList), list);
    p16(&d, offsetof(Object, numAnims), HUMAN_CLIPS);

    for (i = 0; i < HUMAN_CLIPS; i++)
    {
        const int moves = (i == 0) ? COUNT(walk) : (i == HUMAN_RUN) ? COUNT(running) : 0;

        point_at(&d, list + i * 4, add_clip(&d, 3, 40 + i, (i == 0) ? walk : running, steps ? moves : 0));
    }

    save_object(&d, HUMAN);
}

/* `standRow`: the row of her walk, which is the first one in the Lost Levels */
static void make_priestess(int standRow)
{
    Drm d = { 0 };
    long list, attributes, subs, sub, roles, rows, i;

    append(&d, sizeof(Object));
    list = append(&d, HER_CLIPS * 4);
    point_at(&d, offsetof(Object, animList), list);
    p16(&d, offsetof(Object, numAnims), HER_CLIPS);

    for (i = 0; i < HER_CLIPS; i++)
    {
        point_at(&d, list + i * 4, add_clip(&d, 1, 10 + i, NULL, 0));
    }

    attributes = append(&d, sizeof(MonsterAttributes));
    point_at(&d, offsetof(Object, data), attributes);
    d.body[attributes + offsetof(MonsterAttributes, numAnims)] = ROWS;
    subs = append(&d, 4);
    sub = append(&d, sizeof(MonsterSubAttributes));
    roles = append(&d, ROLES);
    rows = append(&d, ROWS * sizeof(MonsterAnim));
    point_at(&d, attributes + offsetof(MonsterAttributes, subAttributesList), subs);
    point_at(&d, subs, sub);
    point_at(&d, sub + offsetof(MonsterSubAttributes, animList), roles);
    point_at(&d, attributes + offsetof(MonsterAttributes, animList), rows);
    d.body[roles + MONSTER_ANIM_WALK] = (unsigned char)standRow;

    for (i = 0; i < ROWS; i++)
    {
        d.body[rows + i * sizeof(MonsterAnim) + offsetof(MonsterAnim, index)] = (unsigned char)(i + 1);
    }

    save_object(&d, PRIESTS);
}

static void make_banks(int kainsTeleport, int forgesSign)
{
    memset(banks, 0, sizeof(banks));
    snf(&banks[KAIN_SNF], 900, 901, 0);
    smf(&banks[KAIN_SMF], PRIESTESS_HUM_SFX, 8, 0x11);
    smf(&banks[KAIN_SMF], PRIESTESS_APPEAR_SFX, 8, 0x22);
    smf(&banks[KAIN_SMF], kainsTeleport ? PRIESTESS_VANISH_SFX : 900, 8, 0x33);
    snf(&banks[FORGE_SNF], 902, 903, 0);
    smf(&banks[FORGE_SMF], forgesSign ? PRIESTESS_SIGN_SFX : 900, 8, 0x44);
}

static unsigned char *read_file(void *ctx, const char *path, long *length)
{
    int i;

    (void)ctx;

    for (i = 0; (i < FILES) && (strstr(path, name[i]) == NULL); i++)
    {
    }

    CHECK(i < FILES);

    if (i == missing)
    {
        return NULL;
    }

    return (i <= HUMAN) ? copy_of(file[i], size[i], length) : copy_of(banks[i].data, banks[i].size, length);
}

static void add_file(void *ctx, const char *path, const unsigned char *data, long length)
{
    static long builtSize;

    (void)ctx;
    addedFiles++;

    if (strcmp(path, UNCUT_PRIESTS_DRM) == 0)
    {
        free(built);
        built = (Object *)copy_of(data, length, &builtSize);
        LOAD_RelocBinaryData((intptr_t *)built, builtSize);
    }
    else
    {
        CHECK((strcmp(path, UNCUT_PRIESTS_SNF) == 0) || (strcmp(path, UNCUT_PRIESTS_SMF) == 0));
    }
}

int voice_sounds(Bank *to, const VoiceCut *cut, int cuts)
{
    CHECK(bank_has(to, PRIESTESS_HUM_SFX) && bank_has(to, PRIESTESS_SIGN_SFX) && (cuts > 0) && (cut->to > cut->from));

    return voices;
}

static void good_files(void)
{
    make_human(1);
    make_priestess(0);
    make_banks(1, 1);
    missing = FILES;
    voices = 1;
    addedFiles = 0;
}

/* --- the game around the reader of the events --- */

static Step heard[8];
static int heardCount, now;

unsigned long SOUND_Play3dSound(Position *position, int sfxToneID, int pitch, int maxVolume, int minVolDist)
{
    (void)position;
    CHECK((minVolDist == 900) && (heardCount < COUNT(heard)));
    heard[heardCount++] = (Step){ (short)now, (short)sfxToneID, WORSHIPPER, (short)maxVolume, (short)pitch };

    return 1;
}

static uintptr_t what_am_i(Instance *instance, unsigned long query)
{
    (void)instance;
    CHECK(query == queryWhatAmI);

    return PRIESTESS_KIND;
}

/* the clip plays from its start to its end: she makes the worshipper's steps, and no other kind's */
static void check_steps(int clip, const Step *step, int steps, int later)
{
    static MonsterVars vars;
    static Instance her;
    G2AnimSection *section = &her.anim.section[0];
    int i, k = 0;

    her.queryFunc = (void *)what_am_i;
    her.extraData = &vars;
    section->keylist = built->animList[clip];
    section->callback = (void *)INSTANCE_DefaultAnimCallback;
    section->callbackData = &her;
    heardCount = 0;

    for (now = 0; now < KEYS; now++)
    {
        _G2AnimSection_TriggerEffects(section, (short)((now == 0) ? 0 : (now - 1) * UNIT), (short)(now * UNIT));
    }

    for (i = 0; i < steps; i++)
    {
        if (step[i].kind == WORSHIPPER)
        {
            CHECK((k < heardCount) && (heard[k].tick == step[i].tick + later) && (heard[k].sfx == step[i].sfx));
            CHECK((heard[k].volume == step[i].volume) && (heard[k].pitch == step[i].pitch));
            k++;
        }
    }

    CHECK(k == heardCount);
}

static void test_walk(void)
{
    MonsterAttributes *attributes;
    G2AnimKeylist *clip;
    char report[200];
    int row, i;

    scenario = "she walks as the human";
    good_files();
    CHECK(uncut_priestess_object(read_file, add_file, NULL, report, sizeof(report)) && (addedFiles == 3));
    CHECK(strcmp(report, "the Priestess walks and has sounds") == 0);
    attributes = (MonsterAttributes *)built->data;
    row = attributes->subAttributesList[0]->animList[MONSTER_ANIM_WALK];
    CHECK((row == ROWS) && (attributes->numAnims == ROWS + 1) && (attributes->animList[row].index[0] == HER_CLIPS));
    CHECK((built->numAnims == HER_CLIPS + 1) && (built->oflags2 & 0x800000));
    clip = built->animList[HER_CLIPS];
    CHECK((clip->sectionCount == 3) && (*(unsigned char *)clip->sectionData[0] == 40) && (*(unsigned char *)clip->sectionData[2] == 42));

    scenario = "the rest of her object stays";

    for (i = 0; i < HER_CLIPS; i++)
    {
        CHECK(*(unsigned char *)built->animList[i]->sectionData[0] == 10 + i);
        CHECK((built->animList[i]->fxList != NULL) == (i == HER_RUN));
    }

    scenario = "one hears the worshipper's steps in her walk";
    check_steps(HER_CLIPS, walk, COUNT(walk), 0);
    scenario = "one hears them later in her run";
    check_steps(HER_RUN, running, COUNT(running), LATER);
}

/* nothing is served, and the report names the file */
static void test_refusals(void)
{
    enum { NO_FILE, NO_STEPS, FEW_CLIPS, SHORT_LIST, OTHER_ROW, NO_TELEPORT, NO_SIGN, NO_VOICES };
    static const struct { const char *scenario; int fault, file; const char *named; } row[] =
    {
        { "no object", NO_FILE, PRIESTS, "priests.drm" }, { "no human", NO_FILE, HUMAN, "human.drm" },
        { "no list of Kain's sounds", NO_FILE, KAIN_SNF, "kain.snf" }, { "no sounds of Kain", NO_FILE, KAIN_SMF, "kain.smf" },
        { "no list of the forge's sounds", NO_FILE, FORGE_SNF, "aluka47.snf" }, { "no sounds of the forge", NO_FILE, FORGE_SMF, "aluka47.smf" },
        { "a human without steps", NO_STEPS, FILES, "human.drm" }, { "she has no run", FEW_CLIPS, FILES, "priests.drm" },
        { "a list of Kain's sounds that is cut short", SHORT_LIST, FILES, "kain.snf" }, { "she has a walk", OTHER_ROW, FILES, "priests.drm" },
        { "Kain has no teleport", NO_TELEPORT, FILES, "kain.smf" }, { "the forge has no sound for her sign", NO_SIGN, FILES, "aluka47.smf" },
        { "no voices", NO_VOICES, FILES, "one of the voices" }
    };
    char report[200];
    int i;

    for (i = 0; i < COUNT(row); i++)
    {
        scenario = row[i].scenario;
        good_files();
        missing = row[i].file;
        voices = row[i].fault != NO_VOICES;

        if (row[i].fault == NO_STEPS)
        {
            make_human(0);
        }
        else if (row[i].fault == FEW_CLIPS)
        {
            Drm d = { 0 };

            CHECK(drm_load(&d, file[PRIESTS], size[PRIESTS]));
            p32(&d, offsetof(Object, animList), ptr(&d, offsetof(Object, animList)) + 4);       /* the last one is out of the list */
            save_object(&d, PRIESTS);
        }
        else if (row[i].fault == SHORT_LIST)
        {
            banks[KAIN_SNF].size = 8;
        }
        else if (row[i].fault == OTHER_ROW)
        {
            make_priestess(1);
        }
        else if ((row[i].fault == NO_TELEPORT) || (row[i].fault == NO_SIGN))
        {
            make_banks(row[i].fault != NO_TELEPORT, row[i].fault != NO_SIGN);
        }

        CHECK(!uncut_priestess_object(read_file, add_file, NULL, report, sizeof(report)) && (addedFiles == 0));
        CHECK(strstr(report, row[i].named) != NULL);
    }
}

int main(void)
{
    test_walk();
    test_refusals();
    free(built);
    free(file[PRIESTS]);
    free(file[HUMAN]);

    return 0;
}
