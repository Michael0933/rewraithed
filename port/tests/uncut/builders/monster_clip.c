/* uncut_monster_clip.c: a clip of another build's object joins the disc's. The
 * two objects are small ones of the test's own. The result goes through the
 * game's loader (RESOLVE.c), and the game's code takes the clip from the role
 * (MONLIB.c, MON_GetAnim). */
#include "common.h"
#include "Game/INSTANCE.h"
#include "Game/LOAD3D.h"
#include "Game/MONSTER/MONLIB.h"

#include "uncut_monster_clip.h"
static const char *objectPath = UNCUT_MORLOCK_DRM;
#define OBJECT_PATH objectPath
#include "../common/object_files.h"

#include <stddef.h>

enum { SEGMENTS = 37, CLIPS = 4, ROWS = 5, EMPTY_ROW = 3, DATA = 40 };
enum { APRIL_CLIP = 2, APRIL_ROW = 1, SWITCH_ROW = 3 };      /* the clip for a shove, and the row for a switch */

/* April's MonsterAttributes have a number more in front of the lists. */
static void make_object(int april, int segments, int fx)
{
    Drm d = { 0 };
    long models, model, list, attributes, more = april ? 4 : 0, subs, sub, child, roles, rows, k, i;

    append(&d, sizeof(Object));
    models = append(&d, 4);
    model = append(&d, sizeof(Model));
    point_at(&d, offsetof(Object, modelList), models);
    point_at(&d, models, model);
    p16(&d, offsetof(Object, numModels), 1);
    p32(&d, model + offsetof(Model, numSegments), segments);
    list = append(&d, CLIPS * 4);
    point_at(&d, offsetof(Object, animList), list);
    p16(&d, offsetof(Object, numAnims), CLIPS);

    for (i = 0; i < CLIPS; i++)
    {
        long events = fx ? append(&d, 4) : 0, clip = append(&d, sizeof(G2AnimKeylist) + 2 * 4 + DATA);

        d.body[clip] = 2;
        p16(&d, clip + offsetof(G2AnimKeylist, keyCount), 5 + i);
        point_at(&d, clip + sizeof(G2AnimKeylist), clip + sizeof(G2AnimKeylist) + 8);
        point_at(&d, clip + sizeof(G2AnimKeylist) + 4, clip + sizeof(G2AnimKeylist) + 8 + DATA / 2);
        memset(d.body + clip + sizeof(G2AnimKeylist) + 8, (april ? 100 : 10) + i, DATA);
        point_at(&d, list + i * 4, clip);

        if (fx)
        {
            point_at(&d, clip + offsetof(G2AnimKeylist, fxList), events);
        }
    }

    attributes = append(&d, sizeof(MonsterAttributes) + more);
    point_at(&d, offsetof(Object, data), attributes);
    d.body[attributes + offsetof(MonsterAttributes, numAnims) + (april ? 3 : 0)] = ROWS;
    d.body[attributes + offsetof(MonsterAttributes, numSubAttributes) + (april ? 3 : 0)] = 2;
    subs = append(&d, 8);
    sub = append(&d, sizeof(MonsterSubAttributes));
    child = append(&d, sizeof(MonsterSubAttributes));
    roles = append(&d, 2 * 48);         /* the second list is a child's */
    rows = append(&d, ROWS * sizeof(MonsterAnim));
    point_at(&d, attributes + offsetof(MonsterAttributes, subAttributesList) + more, subs);
    point_at(&d, subs, sub);
    point_at(&d, sub, roles);
    point_at(&d, subs + 4, child);
    point_at(&d, child, roles + 48);
    point_at(&d, attributes + offsetof(MonsterAttributes, animList) + more, rows);
    memset(d.body + roles, -1, 2 * 48);
    d.body[roles + MONSTER_ANIM_SHOVE] = april ? APRIL_ROW : (unsigned char)-1;
    d.body[roles + MONSTER_ANIM_FLIPSWITCH] = april ? SWITCH_ROW : (unsigned char)-1;
    d.body[roles + MONSTER_ANIM_WALK] = 0;
    d.body[roles + 2 * 48 - sizeof(MonsterAnim) + offsetof(MonsterAnim, index)] = 1;        /* the row in front of the first looks like one */

    for (k = 0; k < ROWS; k++)
    {
        MonsterAnim *row = (MonsterAnim *)(d.body + rows) + k;

        row->playSpeed = 4096;
        row->interpFrames = (unsigned char)(april ? 6 : 3);
        row->index[0] = (char)((!april && (k == EMPTY_ROW)) ? -1 : (april && (k == APRIL_ROW)) ? APRIL_CLIP : k % CLIPS);
        row->index[1] = row->index[2] = -1;
    }

    save_object(&d, april);
}

static int build(void)
{
    char report[200] = "";
    int ok;

    free(served);
    served = NULL;
    ok = uncut_monster_clip(read_main, read_april, add_file, NULL, report, sizeof(report));
    CHECK(ok == (served != NULL));
    CHECK(strcmp(report, ok ? "a possessed Turelim's arms at a lever" : "the Turelim of the disc or of the April disc is not as expected") == 0);

    return ok;
}

static void test_clip(void)
{
    MonsterVars vars = { 0 };
    Instance monster = { 0 };
    MonsterAttributes *attributes;
    MonsterAnim *row;
    G2AnimKeylist *clip;
    Object *object;
    int i;

    scenario = "the clip joins the disc's object";
    make_object(0, SEGMENTS, 0);
    make_object(1, SEGMENTS, 0);
    CHECK(build());
    object = (Object *)served;
    LOAD_RelocBinaryData((intptr_t *)served, servedSize);
    CHECK(object->numAnims == CLIPS + 1);
    attributes = (MonsterAttributes *)object->data;
    monster.data = attributes;
    monster.extraData = &vars;
    monster.object = object;
    vars.subAttr = attributes->subAttributesList[0];
    row = MON_GetAnim(&monster, vars.subAttr->animList, MONSTER_ANIM_FLIPSWITCH);
    CHECK((row == &attributes->animList[EMPTY_ROW]) && (row->index[0] == CLIPS) && (row->index[1] == -1) && (row->interpFrames == 6) && (row->playSpeed == 4096));
    CHECK(MON_GetAnim(&monster, attributes->subAttributesList[1]->animList, MONSTER_ANIM_FLIPSWITCH) == row);
    clip = object->animList[CLIPS];
    CHECK((clip->sectionCount == 2) && (clip->keyCount == 5 + APRIL_CLIP) && (clip->fxList == NULL));
    CHECK((*(unsigned char *)clip->sectionData[0] == 100 + APRIL_CLIP) && (((unsigned char *)clip->sectionData[1])[DATA / 2 - 1] == 100 + APRIL_CLIP));

    scenario = "the rest of the object stays";
    CHECK(MON_GetAnim(&monster, vars.subAttr->animList, MONSTER_ANIM_SHOVE) == NULL);
    CHECK(MON_GetAnim(&monster, vars.subAttr->animList, MONSTER_ANIM_WALK) == &attributes->animList[0]);

    for (i = 0; i < CLIPS; i++)
    {
        CHECK((object->animList[i]->keyCount == 5 + i) && (*(unsigned char *)object->animList[i]->sectionData[0] == 10 + i));
    }
}

static long april_role(Drm *d, int role)
{
    long attributes = ptr(d, offsetof(Object, data));

    return ptr(d, ptr(d, ptr(d, attributes + offsetof(MonsterAttributes, subAttributesList) + 4))) + role;
}

/* April's worshipper has no clip for a shove, so the one for a switch counts. */
static void test_worshipper(void)
{
    char report[200] = "";
    Drm d = { 0 };
    G2AnimKeylist *clip;

    scenario = "April has only a clip for a switch";
    make_object(0, SEGMENTS, 0);
    make_object(1, SEGMENTS, 1);
    CHECK(drm_load(&d, file[1], size[1]));
    d.body[april_role(&d, MONSTER_ANIM_SHOVE)] = (unsigned char)-1;
    save_object(&d, APRIL);
    free(served);
    served = NULL;
    objectPath = UNCUT_WRSHP_DRM;
    CHECK(uncut_worshipper_clip(read_main, read_april, add_file, NULL, report, sizeof(report)) && (served != NULL));
    CHECK(strcmp(report, "a possessed worshipper's arms at a lever") == 0);
    LOAD_RelocBinaryData((intptr_t *)served, servedSize);
    clip = ((Object *)served)->animList[CLIPS];
    CHECK((clip->keyCount == 5 + SWITCH_ROW) && (clip->fxList == NULL));        /* its sounds stay behind */
    objectPath = UNCUT_MORLOCK_DRM;
}

/* a file that is not as expected: nothing is served */
static void test_refusals(void)
{
    Drm d = { 0 };
    long attributes, roles, rows;
    int i;

    scenario = "another skeleton";
    make_object(1, SEGMENTS - 1, 0);
    CHECK(!build());

    for (i = 0; i < 3; i++)
    {
        static const char *const what[] = { "the disc has a clip for a switch", "no empty row", "April has no clip" };

        scenario = what[i];
        make_object(0, SEGMENTS, 0);
        make_object(1, SEGMENTS, 0);
        CHECK(drm_load(&d, file[i == 2], size[i == 2]));
        attributes = ptr(&d, offsetof(Object, data));
        roles = ptr(&d, ptr(&d, ptr(&d, attributes + offsetof(MonsterAttributes, subAttributesList) + ((i == 2) ? 4 : 0))));
        rows = ptr(&d, attributes + offsetof(MonsterAttributes, animList) + ((i == 2) ? 4 : 0));

        if (i == 1)
        {
            d.body[rows + EMPTY_ROW * sizeof(MonsterAnim) + offsetof(MonsterAnim, index)] = 1;
        }
        else
        {
            d.body[roles + MONSTER_ANIM_SHOVE] = (unsigned char)-1;
            d.body[roles + MONSTER_ANIM_FLIPSWITCH] = (unsigned char)((i == 0) ? 1 : -1);
        }

        save_object(&d, i == 2);
        CHECK(!build());
    }

    scenario = "a count that is negative";
    make_object(0, SEGMENTS, 0);
    make_object(1, SEGMENTS, 0);
    CHECK(drm_load(&d, file[0], size[0]));
    p16(&d, offsetof(Object, numAnims), -32768);
    append(&d, 200000);
    save_object(&d, DISC);
    CHECK(!build());

    scenario = "a pointer's place outside the file";
    make_object(0, SEGMENTS, 0);
    ((unsigned long *)file[1])[1] = 0x80000000UL;
    CHECK(!build());

    scenario = "a count of pointers that overflows";
    make_object(1, SEGMENTS, 0);
    *(unsigned long *)file[1] = 0x40000000UL;
    CHECK(!build());

    for (i = 0; i < 2; i++)
    {
        scenario = "a file is cut short, or missing";
        make_object(0, SEGMENTS, 0);
        make_object(1, SEGMENTS, 0);
        size[i] -= 60;
        CHECK(!build());
        free(file[i]);
        file[i] = NULL;
        CHECK(!build());
    }
}

int main(void)
{
    test_clip();
    test_worshipper();
    test_refusals();
    free(served);
    free(file[0]);
    free(file[1]);
    puts("PASS monster clip");

    return 0;
}
