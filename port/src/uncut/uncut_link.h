/*
 * -uncut: helpers of the level builders, from four files. uncut_link.c makes a way between
 * two rooms that their data no longer has. uncut_place.c takes a whole room of a prototype.
 * uncut_textures.c moves the pictures in the texture blocks of rooms beside each other.
 * uncut_tiles.c repairs the pictures of tiles.
 */
#ifndef REWRAITHED_UNCUT_LINK_H
#define REWRAITHED_UNCUT_LINK_H

#include "uncut_image.h"

/* The first face of the trigger with signal number `num`, or 0. Its second
 * face is the next one. */
long signal_face(Drm *d, int num);

/* the portal to the unit `unit`, or 0 */
long portal_to(Drm *d, const char *unit);

/* A new MultiSignal at the end of the unit's signals, for scripts alone or
 * with an empty stream signal. Returns its offset, which the faces name. */
int add_signal(Drm *d, int num, int stream);

/* The doorway with trigger `num` leads to doorway `there` of the unit
 * `target`: 1, or 0 for no such trigger. A missing portal gets the shape of
 * the trigger's faces. Each side needs its own call. */
int link_doorway(Drm *d, int num, const char *target, int there);

/* A doorway with no shape and no trigger at the room's origin, to doorway `there` of the unit `target`. The game loads that
 * unit beside this one, and shows nothing through the doorway. The two origins are at one place. Each side needs its own call. */
void hide_doorway(Drm *d, int num, const char *target, int there);

/* Doorway `num` leads nowhere any more: it loses its portal, and its trigger
 * loses its signal. The hole in the wall stays. 1, or 0 for no such doorway. */
int close_doorway(Drm *d, int num);

/* A trigger without a signal gets a stream signal with the number `num`. Its
 * first face has the corner `corner`. 1, or 0 for no such trigger. */
int number_trigger(Drm *d, const short corner[3], int num);

/* A new trigger with a stream signal: `corner` goes round its rectangle, and
 * its front is where that is clockwise. 1, or 0. The faces of the unit's
 * signals must be the last ones, if it has some. */
int add_trigger(Drm *d, const short corner[4][3], int num);

/* The faces of the unit's signals go to the end of the list, for add_trigger in a room that a builder has given walls */
void end_signals(Drm *d);

/* The trigger `num` of another build of the room, `from`. `shift` is from its place to this one. Its signal is for
 * scripts alone, until link_doorway gives it a room. 1, or 0 as in add_trigger. */
int copy_trigger(Drm *d, Drm *from, int num, const int shift[3]);

/* The portal of doorway `num` faces the other way: 1, or 0 for no such portal.
 * The game draws the next room only through a portal that faces the camera
 * (STREAM_GetClipRect). */
int turn_portal(Drm *d, int num);

/* Raziel passes doorway `num` the other way: its trigger's faces turn, and its
 * portal. 1, or 0 for no such doorway. */
int turn_doorway(Drm *d, int num);

/* The face at `face` is seen from its other side. Its texture entry stays. */
void turn_face(Drm *d, long face);

/* Doorway `num` becomes doorway `to`, with the shape of the other side. That is
 * doorway `there` of the room `from`, which is at `shift` from it. 1, or 0. */
int fit_doorway(Drm *d, int num, int to, Drm *from, int there, const short shift[3]);

/* The upper edge of doorway `num`, of its trigger and its portal, goes to the height `top`. The walls
 * beside it stay. 1, or 0 for no such doorway. */
int raise_doorway(Drm *d, int num, int top);

/* The corners of the walls in the box go to the nearest ones of the room `from`, at most
 * `reach` away. That room is at `shift` from this one. 1, or 0 for no such corner. */
int fit_corners(Drm *d, const short low[3], const short high[3], Drm *from, const short shift[3], int reach);

/* The same for the corners around doorway `num`. Call it before fit_doorway. A second call after
 * it moves the corners that only the new shape has. */
int fit_rim(Drm *d, int num, Drm *from, const short shift[3], int reach);

/* The corners of a round thing go towards its axis, or away from it, to `percent` of their distance. They are those from
 * near[0] to far[0] away from it, at the heights near[1] to far[1]. Returns how many corners. */
int pull_ring(Drm *d, const short axis[2], const short near[2], const short far[2], int percent);

/* Two rims of a room that should meet: a corner goes along x to the one with the same y
 * and z. That one is at most `reach` further on. How many corners moved. */
int close_slit(Drm *d, int reach);

/* The corners in the box do not move in the spectral realm. */
void hold_corners(Drm *d, const int low[3], const int high[3]);

/* The corners up to `reach` from doorway `num` do not move in the spectral realm, as at
 * each doorway of the disc (RIM_SLACK). The next room's do not move with them. */
#define RIM_SLACK       2       /* a corner on the edge of a doorway is this near to its box */
void hold_rim(Drm *d, int num, int reach);

/* --- terrain --- */

/* room for this many more at the ends of the terrain's lists */
void grow_terrain(Drm *d, int vertices, int faces, int trees);

/* the place of corner `k` of the face at `face` */
void face_corner(Drm *d, long face, int k, int at[3]);

/* the first corner of the terrain's list at that place, or -1 */
long find_corner(Drm *d, const short place[3]);

/* The corner of the first `faces` faces, those that are drawn, that is nearest to `at`: its vertex, or -1. `far` gets its distance. */
long nearest_corner(Drm *d, long faces, const int at[3], double *far);

/* 1 for a face that shows a picture. A trigger's shows none. */
int is_drawn(Drm *d, long face);

/* its texture entry, and in `x` what that reads of the block. 0 for a face that shows none */
long drawn_entry(Drm *d, long face, Tex *x);

/* the direction of a face with these corners. Its length is twice the face's area */
void corners_normal(int at[3][3], double n[3]);

/* The normal `n`, of any length, as the lists have it: with x >= 0, and its main axis in the
 * top bits of x. -1 for one that is in the list in the other direction, or 1. A face has a
 * negative number for that one. */
int pack_normal(const double n[3], int c[3]);

/* Face `index` gets its normal from its corners, in both realms */
void set_normal(Drm *d, long index);

/* 1 if all corners of the face are in the box */
int face_in_box(Drm *d, long face, const short low[3], const short high[3]);

/* the terrain group `id`, or 0 */
long find_tree(Drm *d, int id);

/* The places of the terrain group's faces in the room's list. Returns how many, or 0 for no such group or
 * more than `most`. */
int list_group_faces(Drm *d, int id, long *face, int most);

#define GROUP_FACES     96      /* of a group of water or rock: at most */

/* The drawn faces of the terrain group `id` in the box (NULL: all) get the value `by` (TFace.sortPush), in steps of 16.
 * Below 0 the game sorts a face nearer than it is, and above 0 farther. A low value has a cost: the face covers things
 * that are nearer, and it vanishes close to the camera. Returns how many faces. */
int push_faces(Drm *d, int id, const short (*box)[3], int by);

/* No drawn face of the room sorts nearer than it is */
void sort_in_place(Drm *d);

/* In the material realm each corner of the terrain group `id` gets the light `to`, or for a `from` that is not 0 only
 * those that have `from` in all three colours. 1, or 0 for no such group. */
int light_group(Drm *d, int id, int from, const int to[3]);

/* All faces of the terrain group `id` are clear: they add their colour to what is behind them. 1, or 0 for no such
 * group and for a face with no picture. */
int clear_group(Drm *d, int id);

/* Face `i` leaves its leaf: it is not drawn, and nobody meets it. The leaf's last
 * face takes its place. */
void drop_face(Drm *d, long leaf, int i);

/* The faces of the first terrain group that are in the box leave it: how many */
int drop_faces(Drm *d, const short low[3], const short high[3]);

/* ... only those for which `goes` is not 0 */
int drop_some(Drm *d, const short low[3], const short high[3], int (*goes)(Drm *d, long face));

/* The same as drop_faces for the terrain group `id` */
int drop_group_faces(Drm *d, int id, const short low[3], const short high[3]);

/* The drawn faces of the first terrain group that are in the box, and for which `goes` is not 0 (NULL: all),
 * become the group at place `index` of the list, with that number too (COLLIDE_GetBSPTreeFlag). A
 * place at the end of the list is a new group. With `backs` each face is seen, and met, from its other side
 * too. How many faces, or 0 if the box has others. */
int faces_to_group(Drm *d, int index, const short low[3], const short high[3], int (*goes)(Drm *d, long face), int backs);

/* the height of a face's normal: 4096 for a floor, and 0 for a wall */
int normal_z(Drm *d, long face);

/* The corners of the drawn faces that are in the box, each one time: from the lowest
 * row up, and a row by y. How many, or 0 for more than `most`. */
int list_corners(Drm *d, const short low[3], const short high[3], short (*corner)[3], int most);

/* An earlier build of the room, `from`, gives its walls in the box: there the faces
 * of the first terrain group are those of `from`. `shift` is from its place to this
 * one. `from` is changed. What both have stays as it is. The new faces have the light of
 * the nearest old corners, and their pictures are at their places in the block of `d`.
 * 1, or 0 for a box with nothing new. */
int take_faces(Drm *d, Drm *from, const short low[3], const short high[3], const int shift[3]);

/* The same for the faces in the box for which `goes` is not 0 (NULL: all). It sees the faces of both builds, at their places in `d`.
 * A new corner that is on an old one is that same corner, so both move alike in the spectral realm. */
int take_some_faces(Drm *d, Drm *from, const short low[3], const short high[3], const int shift[3], int (*goes)(Drm *d, long face));

/* An earlier build's railing comes back. The upright faces in the box that only `from` has
 * join the first terrain group, with light as in take_faces. All faces of `d` stay.
 * A corner of the railing that is on one of `d` is that same corner. `from` is changed.
 * 1, or 0 for a box with nothing new. */
int add_rail(Drm *d, Drm *from, const short low[3], const short high[3], const int shift[3]);

/* The room turns by a quarter about its origin, (x, y) to (-y, x). Its objects, their
 * paths, its light and its sounds turn too. NULL, or what it has that cannot turn. */
const char *turn_room(Drm *d);

/* the leaf of the unit's signals, or 0 for a unit that has more than one */
long signal_leaf(Drm *d);

/* the leaf's box (low x, y, z, high x, y, z) and its sphere, in both realms */
void put_bounds(Drm *d, long leaf, const int box[6]);

/* Doorway `num` shows a part of the room `from` that is seen from this room or
 * from the rooms beside it. The part is what is in front of the plane at `at`
 * that looks to `look`, both in `from`. Its faces also go into this room, with
 * their light. The game puts both rooms' faces at the same place, so nobody sees
 * that there are two. But if only one of the rooms gets dark at night (daylight.c), the faces show
 * two lights. Then they must leave `from`. `there` is the doorway on the other side. 1, or 0 for no
 * such part. The images must be in the blocks, as move_images does it. Corners that
 * move in the spectral realm (MorphDiffList) would not move here.
 *
 * They join the room's first terrain group. A save has a record of fixed size
 * for the others (SAVE_UpdateLevelWithSave), so a room must not get a new one. */
int copy_part(Drm *d, int num, Drm *from, int there, const short at[3], const short look[3]);

/* The terrain group `id` of the room `from` also goes into the group of `d` with
 * that number, which is empty or has another part of it. It has its light and its
 * flags. `shift` is from its old place to the new one. Only the faces in front of
 * the plane come along, as in copy_part, or all for a `look` of 0. 1, or 0 for no
 * such part. */
int take_group(Drm *d, Drm *from, int id, const short at[3], const short look[3], const int shift[3]);

/* The same for the faces of the group `id` for which `goes` is not 0. They join the group `to` of `d`, which
 * keeps its flags. */
int take_some(Drm *d, int to, Drm *from, int id, const int shift[3], int (*goes)(Drm *from, long face));

/* The floor at `height` ends at an outline, which goes anticlockwise as seen from above and
 * has no corner that points in. Else the floor shows through what stands there, and a monster
 * walks on inside it. The game does not look for new ground while a monster is over the same
 * tile (PhysicsCheckGravity). The tiles that the outline cuts are in pieces after that. The
 * lists of `scratch`, a room that nobody needs any more, hold them on the way. 1, or 0 for a
 * floor that is not as expected. */
#define OUTLINE_CORNERS 16
int cut_floor(Drm *d, Drm *scratch, const short (*outline)[2], int corners, int height);

/* The outline of a thing that stands on the floor: its furthest corner from `axis` in each direction.
 * Its corners are at the height `z` and less than `far` away. The outline has them `times` as far. How many */
int find_outline(Drm *d, const short axis[2], int z, int far, double times, short outline[OUTLINE_CORNERS + 1][2]);

/* The part of the floor that is inside the outline joins the room a second time, at the height `to`. The rest is as in cut_floor */
int copy_floor(Drm *d, Drm *scratch, const short (*outline)[2], int corners, int height, int to);

/* The faces of the first terrain group in the box that cross the upright plane through the line from `a` to `b`
 * end there: each one is in two parts, with its picture and its light. The game sorts a face by its farthest
 * corner, so a long tile hides what stands on it. `scratch` is as in cut_floor. 1, or 0 for none. */
int cut_tiles(Drm *d, Drm *scratch, const short low[3], const short high[3], const short a[2], const short b[2]);

/* `n` groups with no faces, after the one at place `after` of the list */
void add_empty_groups(Drm *d, int after, int n);

/* tree `index` of the list gets one leaf with the faces from `face` on */
void put_tree(Drm *d, long index, long face, int faces, const int box[6], int flags, int id);

/* A new wall that is seen from +y, of whole tiles. It can have an opening in the
 * middle, from its lower edge up. */
typedef struct
{
    short at[3];                /* the corner with the lowest x and z */
    short columns, rows;
    short openColumns, openRows;
} Wall;

#define TILE            640

/* A new face with four corners, or with three when the last two are the same. They are
 * numbers of a list, anticlockwise as seen. The first two are the lower edge of the
 * picture, which is at (x, y) of the block. The room has it already. */
typedef struct
{
    unsigned char at[4];
    short x, y;
    short lines;                /* the picture's height. 0: 64 */
    short skip;                 /* so many lines at its top do not show */
    short flip;                 /* 1: upside down */
} Quad;

/* The quads join the first terrain group. A corner of the list that the room has already
 * is the same corner, so it also moves with it in the spectral realm. A new one gets the
 * light of the corner before it in the list. 1, or 0 for a picture that the room lacks. */
#define QUAD_CORNERS    101
int add_quads(Drm *d, const short (*corner)[3], int corners, const Quad *quad, int quads);

/* the same for the terrain group at place `group` of the list */
int add_group_quads(Drm *d, long group, const short (*corner)[3], int corners, const Quad *quad, int quads);

/* The walls that end in the air over the height `low` go on, up to `to`. Each tile at such an edge
 * comes again over itself, with its picture and the light of the edge. Where only a half of the
 * last tile is there, it gets the other one first. 1, or 0 for no such wall. */
int raise_walls(Drm *d, int low, int to);

/* The wall is a new terrain group `id`. The texture is that of the wall with a
 * corner at `like`, and the light is that of the nearest corners. 1, or 0. */
int add_wall(Drm *d, const Wall *wall, const short like[3], int id);

/* The room loads these objects and no others. A prototype's list has some that the disc lacks. */
void name_objects(Drm *d, const char *const *object, int objects);

/* --- a prototype's room in the place of the disc's --- */

/* An object of the disc's room that comes along. x and y are its place here,
 * or 0 for its old place. The floor there is `up` higher than the disc's. */
typedef struct
{
    const char *name;
    short num;
    short x, y;
    short up;
} Content;

typedef struct
{
    const Content *content;
    int contents;
    const char *const *object;  /* the object list */
    int objects;
    int shift[3];               /* from the disc's room to this one */
    long firstId;               /* new UniqueIDs: for the room's own objects, then for the markers */
    int ids;                    /* how many the room needs */
} Contents;

/* The prototype's room `d` takes the place of the disc's room `name`. It gets
 * that room's unit number, daylight and objects. The object list has `more`
 * empty places at its end for the caller. Returns the first of them, or 0 for a
 * room that is not as expected.
 *
 * A save has a room's objects and terrain groups by their places in its lists
 * (INSTANCE_IntroduceSavedInstanceWithIntro, SAVE_UpdateLevelWithSave). So
 * both lists keep the disc's order and length. A marker, which nothing shows,
 * is in the place of an object that does not come along. It has a UniqueID of
 * its own, so the game gives it no saved object (fixups.cmake). Empty groups
 * come after the group at place `after`. */
long take_place(Drm *d, Drm *disc, const char *name, const Contents *c, int after, int more);

/* The same for a room that keeps its own objects and scripts. The objects get the
 * UniqueIDs from `firstId` on, so a save gives them nothing of the disc's. But a
 * save has terrain groups by their places and event variables by the event's
 * number, so those can be the disc's. The room loads the `objects` names of the
 * list `object`. 1, or 0. */
int keep_place(Drm *d, Drm *disc, const char *name, long firstId, const char *const *object, int objects, int after);

/* The room `d` gets the light of the room `like` in the spectral realm, and with
 * `material` in both. That room is a later one of the same shape, at `shift` from
 * this one. A corner that only `d` has changes as the nearest one of the others does.
 * 1, or 0 for a room of another shape. */
int take_light(Drm *d, Drm *like, const int shift[3], int material);

/* The light of corner `v`: 0 to 2 are the material realm's, of 255, 3 to 5 the spectral
 * one's, of 31. put_light: a room without the second one is not as expected (`bad`). */
void get_light(Drm *d, long v, int light[6]);
void put_light(Drm *d, long v, const int light[6]);

/* The corners from number `first` on get the light of the nearest corner of the first `faces` faces */
void light_new(Drm *d, long first, long faces);

/* The corners round doorway `num` get the light of the room `from`, so no line
 * shows where the two rooms meet. `there` is the doorway on the other side. Each
 * corner takes the light of the nearest one there, at most `reach` away. 1, or 0
 * for no such corner. */
int join_light(Drm *d, int num, Drm *from, int there, int reach);

/* Corners that nobody lit in the spectral realm get the light of the room `like`. That is
 * an earlier one of the same shape, at `shift` from this one. The light is as much brighter
 * as `d` is where both have some. 1, or 0 for none. */
int light_unlit(Drm *d, Drm *like, const int shift[3]);

/* The drawn corners that are still unlit get the spectral light of the nearest one that
 * has some. 1, or 0 for none. */
int spread_light(Drm *d);

/* An end of a room without light of its own: a place in it, and the light there (get_light) */
typedef struct
{
    int at[3];
    double light[6];
} WayEnd;

/* The end at doorway `num` has the mean light round the doorway `there` of the room
 * beside it. A dead end is the corner that is farthest from `near`, with the mean light
 * of that whole room. 1, or 0 for no such doorway or no light. */
int way_end(Drm *d, int num, Drm *beside, int there, WayEnd *end);
int far_end(Drm *d, const WayEnd *near, Drm *beside, WayEnd *end);

/* The light goes from one end's to the other's, in both realms. A corner that is
 * brighter or darker than the room's mean stays so. 1, or 0 for a dark room. */
int light_way(Drm *d, const WayEnd end[2]);

/* The room's spectral light follows its material light. It does so in the same way as in
 * the `rooms` rooms beside it, `lit`. 1, or 0 for rooms that show no such rule. */
int light_like(Drm *d, Drm *const *lit, int rooms);

/* A doorway of a room that bends: the corners on its edge stay. So do those near it that
 * the room `beside` has at the same place, whose doorway is `there`. */
typedef struct
{
    int num;
    Drm *beside;
    int there;
} Held;

/* The corners of `d` that an earlier build of the room, `from`, moves in the spectral
 * realm move there too. `shift` is from its place to this one. Only the first `corners`
 * can move, or all for 0. The corners of floors stay without `floors`. A floor or a wall
 * that bends can shut Raziel in, so try each room in the game. The room keeps the bends that
 * it has. 1, or 0 for no such corner. */
int take_bends(Drm *d, Drm *from, const int shift[3], long corners, int floors, const Held *held, int doors);

/* The corners of terrain group `id` that are less than `reach` from `centre` move level in the
 * spectral realm: `percent` of the way to it. The number of them. */
int bend_ring(Drm *d, int id, const short centre[2], int reach, int percent);

/* A corner, and how far it goes */
typedef struct
{
    short at[3], by[3];
} CornerMove;

/* Corners of the terrain group `id` go to new places, or with `spectral` only in the spectral realm.
 * Another group's own corner at the same place stays. 1, or 0 for a corner that the group lacks. */
int move_corners(Drm *d, int id, const CornerMove *move, int moves, int spectral);

/* The colour behind the room's fog in the spectral realm is that of the room `from` */
void take_sky(Drm *d, Drm *from);

/* The room has the fog of the room `from`, and the colour behind it in the spectral realm.
 * Two rooms that show the same faces need the same one, or a line shows where the copy ends. */
void take_fog(Drm *d, Drm *from);

/* The fog of `d` starts and ends so far from the camera, in both realms and in the water. The game lets
 * it start at least 2000 before its end in a room beside Raziel's (STREAM_SetStreamFog). */
void set_fog(Drm *d, int start, int end);

/* The room is under water like the room `from`: its unit flags, its fog, and the
 * colour behind it, also for the times of day */
void take_water(Drm *d, Drm *from);

/* The words of action 0 of the event `number` are those of the disc's room. The
 * script has no objects. 1, or 0. */
int take_script(Drm *d, Drm *disc, int number);

/* --- textures ---
 *
 * A room's block needs all images of the rooms beside it, also those that no
 * doorway shows. The game cannot always wait for the block of the room that
 * Raziel enters (port_block_wait). Then it draws that room with the old one. */

/* An image of the texture block that moves, as 16 colours, to a place that is
 * free in each room that shows it */
typedef struct
{
    short x, y;                 /* in words and lines of the block */
    short w, h;                 /* in texels */
    short mode;                 /* 0: 16 colours, 1: 256, 2: the words are colours */
    short clutX, clutY;
    short toX, toY;
    short toClutX, toClutY;
    int rooms;                  /* bit k: room k. 0: the place has a picture that looks the same */
    int of;                     /* bit k: room k's entries move. 0: those of each room */
    short lines;                /* the height at the new place, one less than `h`: a line in the middle goes. 0: `h` */
} ImageMove;

typedef struct
{
    Drm *level;                 /* NULL: its texture entries stay */
    unsigned char *image;       /* the .crm */
    short object;               /* 1: `level` is an object's .drm */
    short some;                 /* 1: an image that `move` does not have stays */
    const unsigned char *base;  /* the .crm of the room whose block this one starts as, or NULL. Then `move` has each image */
} LinkRoom;

/* Moves the images of the rooms with a level. 1, or 0 for an image that `move` lacks.
 * Also 0 for a move without an image. */
int move_images(const LinkRoom *room, int rooms, const ImageMove *move, int moves);

/* Where the block of `room` has a picture of `from` too, the entries of `from` go to that place. A picture is 64 lines of 64
 * texels with 16 colours. The other entries stay, for move_images. Call it before the blocks change. */
void share_pictures(const LinkRoom *from, const LinkRoom *room);

/* The images also go to another place, in the blocks of `rooms`. `of` has the one room that gives each.
 * No texture entry follows, so the builder points faces to them. Call it after all others.
 * No new place is another one's old place. 1, or 0 for no memory. */
int add_images(const LinkRoom *room, int rooms, const ImageMove *image, int images);

/* The faces of `d` in the box get the pictures that an earlier build of the room,
 * `from`, has on the same corners: how many faces. `picture` has the pictures,
 * which are at their new places in the block of `d`. */
int take_pictures(Drm *d, Drm *from, const ImageMove *picture, int pictures, const short low[3], const short high[3]);

/* the part of a picture that a texture entry shows: the lowest u and v, then the highest */
void picture_box(const unsigned char *entry, int uv[4]);

/* Face `i` gets its own copy of its texture entry, which other faces can share. Returns the offset of the copy. */
long own_entry(Drm *d, long i);

/* The repair of tiles whose two halves do not go together (uncut_tiles.c). Their picture lies as in the room
 * `like`, an earlier build or NULL. Else it lies on a wall as in most tiles with that picture, and on a floor
 * it goes on from the tiles beside it. How many tiles, or 0 also for a room that is not as expected. */
int straighten_tiles(Drm *d, Drm *like);

#define CLIMB           0x200   /* TextureFT3.attr: a wall that Raziel can climb (PHYSICS_CheckFaceStick) */

/* He can climb the faces in the box, which keep their pictures. Returns how many. */
int let_climb(Drm *d, const short low[3], const short high[3]);

/* The texture entry `entry` shows the picture of 16 colours at (x, y) of the block. Corner `c` shows the texel
 * `texel[c]`, counted from the picture's top left. */
void point_entry(Drm *d, long entry, int x, int y, int clutX, int clutY, int texel[3][2]);

/* He can climb face `i`, and it shows `picture`, which is at its new place in the block. Corner `c`
 * shows the texel `texel[c]`, counted from the picture's top left. */
void climb_picture(Drm *d, long i, const ImageMove *picture, int texel[3][2]);

/* An image that stays at its place, which is free in the blocks of more rooms */
typedef struct
{
    short from;                 /* the room that has it */
    int rooms;                  /* bit k: room k */
    short x, y, w, h;           /* in words and lines of the block */
    short clutX, clutY, colours;
} SharedImage;

/* Call it after move_images. A copy can go over an image that still has to move,
 * and a block with a `base` starts again. */
void share_images(const LinkRoom *room, const SharedImage *image, int images);

/* Images of 16 colours that the blocks of `rooms` have no place for. Only the colour table goes there, with the
 * image's mean colour in each place. So its faces are plain there, and not noise. Call it after share_images. */
void flat_images(const LinkRoom *room, const SharedImage *image, int images);

/* A block of `rooms` has no place for a picture, and another one stands at the place that the picture has in the other
 * blocks. The picture's colour table is at (clutX, clutY). It gets the colours of the other one, which are at (fromX, fromY).
 * So its faces show that one, and not noise. */
typedef struct
{
    int rooms;                  /* bit k: room k */
    short clutX, clutY, fromX, fromY;
} ClutCopy;

/* Call it after share_images. */
void copy_tables(const LinkRoom *room, const ClutCopy *table, int tables);

/* `d`'s images join the .crm `to` at their places: 1, or 0 for an image that
 * is not in the block */
int copy_images(Drm *d, const unsigned char *from, unsigned char *to);

#endif
