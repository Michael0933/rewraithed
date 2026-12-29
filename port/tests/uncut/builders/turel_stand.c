/* uncut_turel_stand.c: the clip in which Turel stands and breathes. The test makes a small object
 * with a walk of its own (turel_walk.h). The built object goes through the game's loader, and the
 * game's animation code reads the poses of both clips. This includes ANIMG2.c for the values
 * that it reads. */
#include "uncut_turel_stand.h"
#include "../common/level_image.h"
#include "../../common/psycross.h"
#include "../common/turel_walk.h"
#include "Game/LOAD3D.h"

#include "Game/G2/ANIMG2.c"

enum { CLIPS = WALK_CLIP + 1, NEW_CLIP = CLIPS };

static Image object_image;
static G2Anim anim;

typedef struct { short turn[3], place[3]; } Pose[WALK_SEGMENTS];

static void make_object(int wrong, int clips, int rows)
{
    Image *im = &object_image;
    long list, data;

    memset(im, 0, sizeof(*im));
    reserve(im, sizeof(Object));
    list = reserve(im, CLIPS * 4L);
    pointer(im, offsetof(Object, animList), list);
    for (int i = 0; i < CLIPS; i++)
    {
        pointer(im, list + i * 4, reserve(im, sizeof(G2AnimKeylist)));
    }
    data = reserve(im, sizeof(MonsterAttributes));
    pointer(im, offsetof(Object, data), data);
    make_walk(im, wrong);
    put16(im->body + offsetof(Object, numAnims), (unsigned int)clips);
    im->body[data + offsetof(MonsterAttributes, numAnims)] = (unsigned char)rows;
}

/* 1, and the built object, or 0 for a refusal */
static int build(Object **object)
{
    Drm d;
    long size, at;
    unsigned char *file = file_of(&object_image, &size), *out = NULL;
    int ok;

    CHECK(drm_load(&d, file, size));
    ok = uncut_turel_stand(&d);
    if (ok)
    {
        out = drm_save(&d, &size);
        CHECK(out != NULL);
        at = LOAD_RelocBinaryData((intptr_t *)out, size);
        CHECK(at > 0);
        *object = (Object *)out;
    }
    drm_free(&d);
    free(file);
    return ok;
}

/* the pose of a clip at a time, as the game reads it */
static void read_pose(const Object *object, int clip, int time, Pose pose)
{
    G2AnimSection *section = &anim.section[0];

    _G2Anim_FreeChanStatusBlockList(section->chanStatusBlockList);
    memset(&anim, 0, sizeof(anim));
    anim.modelData = object->modelList[0];
    anim.sectionCount = 1;
    section->segCount = WALK_SEGMENTS;
    section->keylist = object->animList[clip];
    section->storedTime = -1000;
    section->elapsedTime = (short)time;
    section->flags = 0x2;       /* it repeats */
    _G2AnimSection_UpdateStoredFrameFromData(section, &anim);
    for (int i = 0; i < WALK_SEGMENTS; i++)
    {
        memcpy(pose[i].turn, &_segValues[i].rotQuat, 6);
        memcpy(pose[i].place, &_segValues[i].trans, 6);
    }
}

static void check_clip(void)
{
    static Pose walk[WALK_KEYS];
    int at[32], way = 0, keys, length;
    const MonsterAnim *row;
    G2AnimKeylist *clip;
    Object *object;
    Pose pose;

    make_object(GOOD_WALK, CLIPS, TUREL_ROWS);
    CHECK(build(&object));
    CHECK(object->numAnims == CLIPS + 1);
    clip = object->animList[NEW_CLIP];
    keys = clip->keyCount;
    CHECK(keys < 32 && clip->fxList == NULL && clip->sectionCount == 1);
    for (int i = 0; i < WALK_KEYS; i++)
    {
        read_pose(object, WALK_CLIP, i * object->animList[WALK_CLIP]->timePerKey, walk[i]);
    }

    for (int i = 0; i < keys; i++)
    {
        int k = 0;

        /* each key is one of the walk's */
        read_pose(object, NEW_CLIP, i * clip->timePerKey, pose);
        while (k < WALK_KEYS && memcmp(&pose[2], &walk[k][2], sizeof(pose[2])) != 0)
        {
            k++;
        }
        CHECK(k < WALK_KEYS);
        at[i] = k;
        CHECK(memcmp(pose[1].turn, walk[k][1].turn, 6) == 0 && pose[1].place[0] == walk[k][1].place[0] && pose[1].place[2] == walk[k][1].place[2]);

        /* the object stays, and the hips go where it went */
        way = 0;
        for (int j = at[0]; j < k; j++)
        {
            CHECK(walk[j][0].place[1] != 0);
            way += walk[j][0].place[1];
        }
        CHECK(memcmp(pose[0].turn, walk[k][0].turn, 6) == 0 && pose[0].place[0] == 10 && pose[0].place[1] == 20 && pose[0].place[2] == 30);
        CHECK(pose[1].place[1] == HIPS_AHEAD + way);
    }

    /* on to the middle and the same way back, with both feet on the floor (keys 26 to 36 of the disc's walk) */
    CHECK(keys >= 5 && (keys & 1) && at[0] >= 26 && at[keys / 2] <= 36);
    for (int i = 0; i < keys / 2; i++)
    {
        CHECK(at[i] < at[i + 1] && at[keys - 1 - i] == at[i]);
    }

    /* between two keys the pose is between them, also from the last one to the first */
    read_pose(object, NEW_CLIP, clip->timePerKey * 3 / 2, pose);
    CHECK(pose[2].turn[2] > walk[at[1]][2].turn[2] && pose[2].turn[2] < walk[at[2]][2].turn[2]);
    length = (keys - 1) * clip->timePerKey + clip->s0TailTime;
    CHECK(length > 2 * 3000 && length < 3 * 3000);

    row = &((MonsterAttributes *)object->data)->animList[UNCUT_TUREL_STAND];
    CHECK(row->index[0] == NEW_CLIP && row->playSpeed == 4096 && row->startFrame == 0 && row->interpFrames > 0 && row->interpOut > 0);
    for (int i = 0; i < TUREL_ROWS; i++)
    {
        row = &((MonsterAttributes *)object->data)->animList[i];
        CHECK(i == UNCUT_TUREL_STAND || (row->index[0] == OLD_CLIP && row->playSpeed == OLD_SPEED && row->startFrame == 3));
    }
    free(object);
}

static void check_refusals(void)
{
    static const struct { int wrong, clips, rows; } refusal[] =
    {
        { SHORT_WALK, CLIPS, TUREL_ROWS }, { TWO_SECTIONS, CLIPS, TUREL_ROWS }, { HIPS_GO_AHEAD, CLIPS, TUREL_ROWS }, { ROOT_STAYS, CLIPS, TUREL_ROWS },
        { PLAIN_CHANNEL, CLIPS, TUREL_ROWS }, { FAR_HIPS, CLIPS, TUREL_ROWS }, { NO_ROWS, CLIPS, TUREL_ROWS }, { MORE_SEGMENTS, CLIPS, TUREL_ROWS }, { HUGE_COUNT, CLIPS, TUREL_ROWS },
        { GOOD_WALK, WALK_CLIP, TUREL_ROWS },           /* no upright walk */
        { GOOD_WALK, CLIPS, UNCUT_TUREL_STAND },        /* no row for the clip */
    };
    Object *object;

    for (int i = 0; i < COUNT(refusal); i++)
    {
        make_object(refusal[i].wrong, refusal[i].clips, refusal[i].rows);
        CHECK(!build(&object));
    }
}

/* the animation code gets its blocks from here */
void *MEMPACK_Malloc(unsigned int allocSize, unsigned char memType)
{
    (void)memType;
    return calloc(1, allocSize);
}

int main(void)
{
    G2Anim_Install();
    check_clip();
    check_refusals();
    return 0;
}
