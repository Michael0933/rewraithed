#!/usr/bin/env python3
"""Import a map of Counter-Strike 1.6 or Half-Life as rooms of the game: de_dust2 or crossfire.

    python tools/cs_import.py --disc <game .cue/.bin> --half-life <Half-Life folder> --out <game folder>/mods [--map crossfire]

Reads the map and its textures from the player's own copy (nothing of it is in
this repository) and writes a mod folder with the map's name to turn on in the
launcher's Mods window; its rooms, dust1 to dust8 or cross1 to cross9, are then
in the Area list. What is particular to a map, its rooms and who is in them, is in
tools/goldsrc/maps.

What becomes what (tools/goldsrc has the parts):
* the map is cut into rooms where it narrows (ROOMS), with a portal wherever
  two of them are open to each other;
* polygons become triangles, cut where the texture repeats, since terrain
  textures cannot, and where the baked light changes, which becomes vertex
  colours;
* the textures go, as they are, on one sheet all rooms share, a picture that
  the port draws from (tools/goldsrc/atlas.py): video memory is too small;
* the sky still stops Raziel; its picture is the port's to draw (port/src/skybox.c),
  with mist in the distance (port/src/mist.c);
* lamps and rubble the player walks through stay so.
Each room is a unit of the disc (CONTAINER) emptied, as newunit.py in
editor/leveldump does it, whose modules this uses.
"""
import argparse
import importlib
import math
import os
import struct
import sys
import tempfile
import time
from concurrent.futures import ProcessPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [os.path.join(HERE, "goldsrc"), os.path.join(HERE, "goldsrc", "maps"), os.path.join(HERE, "..", "editor", "leveldump")]

import atlas  # noqa: E402
import bsp30  # noqa: E402
import bspbuild  # noqa: E402
import brushes  # noqa: E402
import disc  # noqa: E402
import edit as level_edit  # noqa: E402
import geometry  # noqa: E402
import intros  # noqa: E402
import newunit  # noqa: E402
import polygons  # noqa: E402
import scene  # noqa: E402
import portals  # noqa: E402
import sight  # noqa: E402
import sounds  # noqa: E402
import spectral  # noqa: E402
import units  # noqa: E402
import vrambudget  # noqa: E402
from drm import Drm  # noqa: E402
from level import parse_level  # noqa: E402

SCALE = 7               # game units in a map unit: Raziel is 510 tall, a player 72
FAR = 1.0e5
M = None                # the map's own module (tools/goldsrc/maps): use_map

# The object: a unit of the disc to copy one from, what it loads with it, and for the
# creatures their orders (MONLIB.c's MON_ProcessIntro): 6 their age, 1 what they do at
# first (2: wander), 2 once they notice someone, 4 how far they wander, 9 seconds until
# another comes. Without 9 the dead stay dead.
OBJECTS = {
    "ronin": ("pillars5", (), [(6, 1), (1, 2), (2, 11), (4, 2000)]),
    "skinner": ("stone1", (), [(6, 1), (1, 2), (2, 11), (4, 1920)]),
    "hunter": ("cathy28", ("human", "xbow", "fthrow"), [(6, 1), (1, 2), (2, 7), (4, 1500)]),
    "sluagh": ("city9", (), [(9, 180)]),
    "eaggot": ("city9", (), None),
    "eaggots": ("city9", (), None),
    "eaggotu": ("city4", (), None),
    "healthu": ("mrlock8", (), None),
    "soul": ("city8", (), [(9, 15)]),
    "portal": ("city9", (), None),
}

UPGRADE_HEIGHT = 284    # over the floor, in the game's units
FLOATS = {"soul": 40}   # over the floor, in map units

CONTAINER = "city9"     # its lights, sounds and fog; its files on the disc stay as they are
NOT_DRAWN = {"sky", "aaatrigger", "clip", "null", "origin", "hint", "skip"}
WALK_THROUGH = {"func_illusionary"}
NO_MODEL = {"func_buyzone", "func_bomb_target", "func_ladder", "func_tankcontrols"}     # and the triggers

TREE_SOLID, TREE_GHOST, TREE_SKY = 0, 1, 2      # which of the container's trees has what
TREE_FLAGS = {TREE_SOLID: 0, TREE_GHOST: 2, TREE_SKY: 1}     # 1: not drawn, 2: nothing collides
SECOND_OF_QUAD = 0x2
VERTEX_CODE = 0x34      # POLY_GT3
TEXTURE_ATTR = 0x8000
MOST_ENTRIES = 32767 // 12      # TFace.textoff is signed where the terrain is drawn
TEXTURE_HAS_HOLES = 0x1

FOG_NEAR, FOG_FAR = 6500, 12000       # the game draws nothing past 12288
LIGHT_STEPS, SMALLEST = (30, 40, 55, 75, 100, 115, 130, 160, 255), 32      # polygons.split_by_light: the first that fits


def use_map(name):
    """Every process that builds a room does this first."""
    global M
    M = importlib.import_module(name)


def to_game(p):
    return tuple(int(round((p[k] - M.CENTRE[k]) * SCALE)) for k in range(3))


def to_map(p):
    return tuple(p[k] / SCALE + M.CENTRE[k] for k in range(3))


def shade(light):
    """Vertex colours for baked light; 128 leaves a texel as it is."""
    r, g, b = (min(248, int(168 * (c / 255.0) ** 0.7) + 8) for c in light)
    grey = (r * 3 + g * 5 + b) // 9
    return (r, g, b), (grey * 5 // 12, grey * 11 // 12, grey * 10 // 12)


class Room:
    def __init__(self, name, title, boxes):
        self.name, self.title, self.boxes = name, title, boxes
        self.pieces = []        # (tree, points, patch, column, row)
        self.sky = []
        self.doors = []         # (own number, other room, its number, corners, side)
        self.openings = []      # (other room, (axis, plane, u0, z0, u1, z1)) of each
        self.sights = []        # as doors, for the rooms seen through another one


OVERLAP = 2     # rooms reach this far past their doorways: each is placed on its own, and a
                # shared edge could show a line of sky

DOOR_EDGE = 6


def in_box(points, box):
    for normal, dist in (((1, 0, 0), box[0] - OVERLAP), ((-1, 0, 0), -box[2] - OVERLAP),
                         ((0, 1, 0), box[1] - OVERLAP), ((0, -1, 0), -box[3] - OVERLAP)):
        if points and dist > -FAR:
            points = polygons.clip(points, normal, dist)
    low, high = heights(box)
    if points and low > -FAR:
        points = polygons.clip(points, (0, 0, 1), low)
    if points and high < FAR:
        points = polygons.clip(points, (0, 0, -1), -high)
    return points


def heights(box):
    """(lowest, highest) of a room's box, which may have them after its sides."""
    return tuple(box[4:6]) or (-FAR, FAR)


def openings(level, room_a, room_b, low, high, step=8):
    """[(axis, plane, side, u0, z0, u1, z1)]: where two rooms are open to each other;
    `side` is +1 if room_b is on the greater side."""
    out = []
    for a in room_a.boxes:
        for b in room_b.boxes:
            for axis in (0, 1):
                for side, plane, other in ((1, a[2 + axis], b[axis]), (-1, a[axis], b[2 + axis])):
                    if plane != other or abs(plane) >= FAR:
                        continue
                    u = 1 - axis
                    u0 = max(a[u], b[u], low[u])
                    u1 = min(a[2 + u], b[2 + u], high[u])
                    top = min(high[2], heights(a)[1], heights(b)[1])
                    if top <= max(heights(a)[0], heights(b)[0]):
                        continue
                    cells = set()
                    for i in range(int((u1 - u0) // step)):
                        for j in range(int((top - low[2]) // step)):
                            p = [0, 0, low[2] + (j + 0.5) * step]
                            p[axis], p[u] = plane + 0.03, u0 + (i + 0.5) * step
                            q = list(p)
                            q[axis] = plane - 0.03      # a wall may be right there
                            if level.is_open(p) and (level.is_open(q) or not M.WALLS_ON_CUTS):
                                cells.add((i, j))
                    while cells:
                        todo, group = [cells.pop()], []
                        while todo:
                            i, j = todo.pop()
                            group.append((i, j))
                            for n in ((i + 1, j), (i - 1, j), (i, j + 1), (i, j - 1)):
                                if n in cells:
                                    cells.remove(n)
                                    todo.append(n)
                        if len(group) * step * step >= 1024:
                            i0, i1 = min(c[0] for c in group), max(c[0] for c in group) + 1
                            j0, j1 = min(c[1] for c in group), max(c[1] for c in group) + 1
                            out.append((axis, plane, side, u0 + i0 * step, low[2] + j0 * step,
                                        u0 + i1 * step, low[2] + j1 * step))
    return out


def connect(level, rooms):
    lows = [min(p[k] for f in level.faces for p in f.points) for k in range(3)]
    highs = [max(p[k] for f in level.faces for p in f.points) for k in range(3)]
    if hasattr(M, "FAR_LAND"):          # nobody gets to the land around
        near = M.FAR_LAND[0]
        lows[:2], highs = near[:2], [near[2], near[3], M.CEILING]
    for i, a in enumerate(rooms):
        for b in rooms[i + 1:]:
            for axis, plane, side, u0, z0, u1, z1 in openings(level, a, b, lows, highs):
                na, nb = len(a.doors) + 1, len(b.doors) + 1
                for room, other in ((a, b), (b, a)):
                    room.openings.append((other, (axis, plane, u0, z0, u1, z1)))
                corners = []
                # a little into the walls and floor around, which hide the edge of the sky drawn in it
                u0, z0, u1, z1 = u0 - DOOR_EDGE, z0 - DOOR_EDGE, u1 + DOOR_EDGE, z1 + DOOR_EDGE
                for u, z in ((u0, z0), (u1, z0), (u1, z1), (u0, z1)):
                    p = [0, 0, z]
                    p[axis], p[1 - axis] = plane, u
                    corners.append(to_game(p))
                a.doors.append((na, b, nb, corners, (axis, -side)))
                b.doors.append((nb, a, na, corners, (axis, side)))
                print("  %s <-> %s: %s = %g, %g..%g, height %g..%g" % (a.name, b.name, "xy"[axis], plane, u0, u1, z0, z1))


def look_through(level, rooms):
    """Portals to look through, between rooms seen through another one (sight.py)."""
    places = {}
    for room in rooms:
        places[room.name] = []
        for tree, points, patch, _, _ in room.pieces:
            if tree == TREE_SOLID and patch.face.normal[2] > 0.7:
                x, y, z = (sum(p[k] for p in points) / len(points) for k in range(3))
                places[room.name] += [p for p in ((x, y, z + up) for up in sight.EYES) if level.is_open(p)]
    seen = sight.through(level, places, {r.name: [(o.name, door) for o, door in r.openings] for r in rooms}, FOG_FAR / SCALE)
    for i, a in enumerate(rooms):
        for b in rooms[i + 1:]:
            # by the doorways of one of the two, which every line between them goes through
            ways = [(len(seen[x.name, y.name]), sorted(seen[x.name, y.name].items()), y, x)
                    for x, y in ((a, b), (b, a)) if (x.name, y.name) in seen]
            if not ways:
                continue
            _, found, inside, outside = min(ways, key=lambda w: w[0])
            beside = any(o is outside for o, _ in inside.openings)
            for n, share in found:
                if beside and share < M.LEAST_SEEN_BESIDE:
                    continue
                corners, (axis, side) = inside.doors[n][3:5]
                ni, no = (100 + len(r.sights) for r in (inside, outside))
                inside.sights.append((ni, outside, no, corners, (axis, side)))
                outside.sights.append((no, inside, ni, corners, (axis, -side)))
                print("  %s sees %s through its doorway to %s (%.2f%% of the lines)" % (
                    outside.name, inside.name, inside.doors[n][1].name, share * 100))


def facing(corners, axis, side):
    """The two triangles of a doorway, their front towards `side` of the axis."""
    a, b, c, d = corners
    e1, e2 = [b[k] - a[k] for k in range(3)], [c[k] - a[k] for k in range(3)]
    n = (e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2])
    return ([a, b, c], [a, c, d]) if n[axis] * side > 0 else ([a, d, c], [a, c, b])


def empty_container(bigfile, room):
    data = bigfile.read_level(CONTAINER)
    for dest in sorted({p.dest_unit for p in parse_level(data).terrain.portals}):
        data, _ = units.disable(data, dest)
    d = Drm(newunit.strip(data))
    # its texture list, but for one entry
    terrain = d.ptr(0)
    first, end = d.ptr(terrain + 0x34), d.ptr(terrain + 0x38)
    d.replace(first + 12, end, b"")
    # nothing of the place it was: what starts with the unit, markers, the time of day
    for at in (0xBC, 0xC0):
        d.reloc.discard(at)
        d.reloc_order = [r for r in d.reloc_order if r != at]
        d.pack("I", at, 0)
    for at in (0xE0, 0xE8, 0xCC):
        d.pack("i", at, 0)
    d.pack("BBB", 0x3C, *M.HAZE)
    d.pack("BBB", 0x40, M.HAZE[0] * 3 // 12, M.HAZE[1] * 6 // 12, M.HAZE[2] * 7 // 12)
    for at in (0x44, 0x48, 0x4C, 0xA4):
        d.pack("HH", at, FOG_FAR, FOG_NEAR)
    # nor the objects it loads
    names = d.ptr(0x8C)
    end = names
    while d.body[end] != 0xFF:
        end += 16
    d.replace(names, end, b"")
    d.pack("I", 0x8C, names)
    trees = d.ptr(d.ptr(0) + 0x48)
    for index, flags in TREE_FLAGS.items():
        d.pack("h", trees + 0x24 * index + 0x12, flags)
    data = d.to_bytes()
    for own, other, number, corners, side in room.doors:
        data, _ = portals.add(data, other.name, number, *facing(corners, *side), own_num=own)
    for own, other, number, corners, side in room.sights:
        data = sight.add(data, other.name, number, *facing(corners, *side), own_num=own)
    return data


def corner_uv(placed, texture, patch, p, column, row):
    s, t = patch.face.texel(p)
    u = (s / texture.width - column) * placed.w
    v = (t / texture.height - row) * placed.h
    return (placed.x + min(max(int(u + 0.5), 0), placed.w - 1), placed.y + min(max(int(v + 0.5), 0), placed.h - 1))


def entry_of(uvs, spot):
    (u0, v0), (u1, v1), (u2, v2) = uvs
    return u0, v0, spot.clut, u1, v1, spot.tpage, u2, v2, TEXTURE_ATTR | (TEXTURE_HAS_HOLES if spot.has_holes else 0)


def outlines(room, light_step):
    """[(tree, corners in the map, corners in the game, patch, column, row)]: the
    room's pieces, cut for the light."""
    out = []
    for tree, piece, patch, column, row in room.pieces:
        for points in polygons.split_by_light(patch, piece, light_step, SMALLEST):
            points = polygons.without_midpoints(points)
            if points:
                # from the same corner of the texture every time: more triangles share an entry
                k = min(range(len(points)), key=lambda i: tuple(round(c) for c in patch.face.texel(points[i])))
                points = points[k:] + points[:k]
                out.append((tree, points, [to_game(p) for p in points], patch, column, row))
    return out


def textured(pieces, placed, corners):
    """[(tree, game corners, colours, uvs, spot)]: triangles that share the
    corners of the pieces they touch."""
    out = []
    for tree, points, places, patch, column, row in pieces:
        texture = patch.face.texture
        spot = placed[texture.name]
        ring = []               # (game corner, map point)
        for i, p in enumerate(points):
            q, a, b = points[(i + 1) % len(points)], places[i], places[(i + 1) % len(points)]
            if tree != TREE_GHOST:
                a, b = corners.add(a), corners.add(b)
            if a == b:
                continue
            ring.append((a, p))
            if tree != TREE_GHOST:
                ring += [(c, tuple(p[k] + (q[k] - p[k]) * t for k in range(3))) for t, c in corners.on_edge(a, b)]
        seen = set()
        ring = [r for r in ring if not (r[0] in seen or seen.add(r[0]))]
        if len(ring) < 3:
            continue
        full = [(c, shade(patch.light_at(p)), corner_uv(spot, texture, patch, p, column, row)) for c, p in ring]
        for tri in polygons.triangles([c for c, _ in ring]):
            tri = [full[i] for i in tri]
            if flat([c[0] for c in tri]):
                continue
            k = min(range(3), key=lambda i: tri[i][2])
            tri = tri[k:] + tri[:k]
            out.append((tree,) + tuple(zip(*tri)) + (spot,))
    return out


def fit_room(room, placed):
    """The room with its triangles, with the finest light that leaves few enough texture entries."""
    for light_step in LIGHT_STEPS:
        pieces = outlines(room, light_step)
        corners = polygons.Corners()
        for piece in pieces:
            if piece[0] != TREE_GHOST:
                for p in piece[2]:
                    corners.add(p)
        room.faces = textured(pieces, placed, corners)
        room.light_step = light_step
        room.entries = len({entry_of(uvs, spot) for _, _, _, uvs, spot in room.faces}) + 2
        if room.entries <= MOST_ENTRIES and len(room.faces) <= M.MOST_FACES:
            return
    raise SystemExit("%s: %d texture entries and %d triangles; %d and %d fit" % (
        room.name, room.entries, len(room.faces), MOST_ENTRIES, M.MOST_FACES))


def bend(data, shape):
    """Gives the room its shape in the spectral realm."""
    # a list to add to, which can't be an empty one: a corner that does not move, and its end
    d = Drm(data)
    corner = d.unpack("3h", d.ptr(d.ptr(0) + 0x1C))
    moves = scene.append(d, struct.pack("<7h", 0, 0, 0, 0, *corner) + struct.pack("<7h", 0, 0, 0, -1, 0, 0, 0))
    scene.point_to(d, d.ptr(0) + 0x3C, moves)
    edit = level_edit.LevelEditor(d.to_bytes())
    used = {v for f in edit.level.terrain.faces for v in (f.v0, f.v1, f.v2)}
    places = {}
    for v in sorted(used):
        p = edit.material[v]
        if p not in places:
            places[p] = to_game(shape.moved(to_map(p)))
        if places[p] != p:
            edit.move_vertex(v, spectral=places[p])
    return edit.build()


def build_room(bigfile, room, placed, start, shape):
    edit = geometry.TopologyEdit(empty_container(bigfile, room)).from_level()
    first = edit.t.numVertices
    index = {}
    counts = {}

    def vertex(tree, p, colours):
        key = (tree, p, colours)
        if key not in index:
            index[key] = first + len(edit.new_verts)
            edit.new_verts.append((tree, p, tuple(c / 255.0 for c in colours[0])))
            edit.new_vert_extra[index[key]] = (colours[1], VERTEX_CODE)
        return index[key]

    def add(tree, points, colours, uvs, spot):
        ids = tuple(vertex(tree, p, c) for p, c in zip(points, colours))
        edit.tree_faces[tree].append((ids, None, None, (0, entry_of(uvs, spot))))
        counts[tree] = counts.get(tree, 0) + 1

    for face in room.faces:
        add(*face)
    spot = next(iter(placed.values()))
    dark = ((8, 8, 8), (8, 8, 8))
    for points in room.sky:
        points = polygons.without_midpoints(points)
        for tri in polygons.triangles([to_game(p) for p in points]):
            tri = [to_game(points[i]) for i in tri]
            if not flat(tri):
                add(TREE_SKY, tri, [dark] * 3, [(spot.x, spot.y)] * 3, spot)
    data, _ = edit.build()
    data = bend(data, shape)
    data, _ = units.rename(data, CONTAINER, room.name)
    lines = intros.arrow_obj("intro_new_raziel", start[0], start[1], 0.01, 1)
    templates = [parse_level(bigfile.read_level(CONTAINER))]
    for n, (kind, place) in enumerate(room.objects):
        unit, brings, _ = OBJECTS[kind]
        for other in (kind,) + brings:
            data, _ = intros.add_object_type(data, other)
        lines += intros.arrow_obj("intro_new_%s.%03d" % (kind, n), place, n * 1100 % 4096, 0.01, 6 + 5 * n)
        # first in the list: its own unit's
        templates.insert(0, parse_level(bigfile.read_level(unit)))
    handle, arrow = tempfile.mkstemp(".obj")
    with os.fdopen(handle, "w", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    try:
        data, _, _ = intros.apply_intros(data, arrow, 0.01, templates)
    finally:
        os.remove(arrow)
    data = give_orders(data)
    level = parse_level(data)
    d = Drm(data)
    placed_intros = [it for it in level.terrain.intros if it.name.lower() not in intros.SPECIAL_TYPES]
    for it, number in zip(placed_intros, object_ids(room.name), strict=True):
        d.pack("i", it.offset + 0x14, number)
    data = d.to_bytes()
    for kind, (numbers, angle) in M.SCENES.items():
        if any(it.name.lower() == kind for it in placed_intros):
            d, source = Drm(data), bigfile.read_level(OBJECTS[kind][0])
            floor = next(place[2] for other, place in room.objects if other == kind)
            scene.add_upgrade_scene(d, Drm(source), parse_level(source), parse_level(data), kind, floor, angle, numbers,
                                    UPGRADE_HEIGHT, energy_near(room) if kind == "eaggotu" else ())
            data = d.to_bytes()
            level = parse_level(data)
    missing = {it.name.lower() for it in level.terrain.intros} - set(vrambudget.object_names(level)) - intros.SPECIAL_TYPES
    if missing:
        raise SystemExit("%s: the game would not load %s" % (room.name, ", ".join(sorted(missing))))
    return data, ("%s (%s): %d drawn, %d walked through, %d of sky; %d vertices, %d texture entries (light step %d), %d doorways, %d objects, %d KB" % (
        room.name, room.title, counts.get(TREE_SOLID, 0), counts.get(TREE_GHOST, 0), counts.get(TREE_SKY, 0),
        len(edit.new_verts), room.entries, room.light_step, len(room.doors), len(room.objects), len(data) // 1024))


def object_ids(name):
    """The UniqueIDs of the room's objects, in the order of M.PLACED."""
    first = sum(len(M.PLACED[other]) for other in M.PLACED if other < name)
    return M.OBJECT_IDS[first:first + len(M.PLACED[name])]


def energy_near(room):
    """[(unit number, UniqueID)]: the energy to restore in this room and the ones beside it."""
    return [(disc.hash_unit(name), number)
            for name in [room.name] + sorted({door[1].name for door in room.doors})
            for number, (kind, *_) in zip(object_ids(name), M.PLACED[name]) if kind in ("eaggot", "eaggots")]


def give_orders(data):
    """The creatures' own command lists, in place of the ones copied."""
    d = Drm(data)
    for it in parse_level(data).terrain.intros:
        orders = OBJECTS.get(it.name.lower(), (None, None, None))[2]
        if orders is None:
            continue
        d.body += b"\0" * (-len(d.body) % 4)
        scene.point_to(d, it.offset + 0x30, len(d.body))
        for command, value in orders:
            d.body += struct.pack("<hhi", command, 1, value)
        d.body += struct.pack("<hh", 0, 0)
    return d.to_bytes()


def write_room(job):
    """One room, start to finish (several run at once): its files, and what to say about it."""
    map_name, disc_path, room, placed, start, shape, root, check = job
    use_map(map_name)
    bigfile = disc.BigFile(disc_path)
    fit_room(room, placed)
    data, said = build_room(bigfile, room, placed, start, shape)
    if check:
        _, bad, misses = bspbuild.check(data, check, room.name)
        if bad or misses:
            raise SystemExit("%s failed its checks" % room.name)
    header = bigfile.read_file(disc.level_path(CONTAINER).replace(".drm", ".crm"), CONTAINER)[:36]
    path = units.unit_path(room.name, "drm", root)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)
    with open(units.unit_path(room.name, "crm", root), "wb") as f:
        f.write(atlas.crm(header))
    # the upgrades hum and chime with sounds of the units they are from
    upgrades = {kind: OBJECTS[kind][0] for kind, _ in room.objects if kind in M.SCENES}
    for end, made in zip(("snf", "smf"), sounds.with_objects(bigfile, CONTAINER, upgrades)):
        with open(units.unit_path(room.name, end, root), "wb") as f:
            f.write(made)
    return said


def flat(points):
    u = [points[1][k] - points[0][k] for k in range(3)]
    v = [points[2][k] - points[0][k] for k in range(3)]
    return not any((u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]))


START_TURN = 2048


def solid_boxes(level):
    """What is in the way and is not part of the world: (x0, y0, z0, x1, y1, z1)."""
    out = []
    for e in level.entities:
        if e["classname"] in M.SOLID and e.get("targetname") not in M.LEFT_OUT:
            step = M.MOVED.get(e.get("targetname"), (0, 0, 0))
            out.append(tuple(c + step[k % 3] for k, c in enumerate(level.models[int(e["model"][1:])][:6])))
    return out


def clear_spot(level, boxes, x, y, height, room):
    """The spot nearest (x, y), on the floor nearest `height`, where a creature has
    room: level ground and nothing within 40 units, up to 90 high."""
    def clear(p):
        return level.is_open(p) and not any(all(b[k] <= p[k] <= b[3 + k] for k in range(3)) for b in boxes)

    for ring in range(0, 30):
        for i in range(max(1, 8 * ring)):
            turn = 2 * math.pi * i / max(1, 8 * ring)
            px, py = x + 12 * ring * math.cos(turn), y + 12 * ring * math.sin(turn)
            if not any(b[0] + 60 < px < b[2] - 60 and b[1] + 60 < py < b[3] - 60 for b in room.boxes):
                continue        # in a doorway, or past it
            z = ground(level, px, py, room, height, False)
            if z is not None and abs(z - height) < 120 and all(
                    clear((px + dx, py + dy, z + dz)) for dx in (-40, 0, 40) for dy in (-40, 0, 40) for dz in (18, 50, 90)):
                return px, py, z
    raise SystemExit("%s: no clear spot near %g, %g" % (room.name, x, y))


def ground(level, x, y, room, height=None, required=True):
    """The highest floor at (x, y), or the one nearest `height`."""
    best = None
    for tree, pts, patch, _, _ in room.pieces:
        n = patch.face.normal
        if tree != TREE_SOLID or n[2] < 0.7:
            continue
        inside = all((b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0]) >= -0.01
                     for a, b in zip(pts, pts[1:] + pts[:1]))
        if inside:
            z = (polygons.dot(n, pts[0]) - n[0] * x - n[1] * y) / n[2]
            if level.is_open((x, y, z + 8)) and level.is_open((x, y, z + 80)) and (
                    best is None or (z > best if height is None else abs(z - height) < abs(best - height))):
                best = z
    if best is None and required:
        raise SystemExit("%s: no floor at %g, %g" % (room.name, x, y))
    return best


def sky_picture(level, folders, path):
    """The six sides of the map's sky, one above the other, as port/src/skybox.c has them."""
    name = level.entities[0].get("skyname") or "desert"      # the engine's own
    sides = []
    for side in ("rt", "lf", "bk", "ft", "up", "dn"):
        found = [os.path.join(folder, "gfx", "env", name + side + ".tga") for folder in folders]
        found = [p for p in found if os.path.exists(p)]
        if not found:
            print("sky: %s%s.tga was not found, the fog's colour is there" % (name, side))
            return False
        with open(found[0], "rb") as f:
            tga = f.read()
        kind, width, height, bits, flags = tga[2], *struct.unpack_from("<HHBB", tga, 12)
        if (kind, width, height) != (2, 256, 256) or bits not in (24, 32):
            print("sky: %s is not a plain 256x256 picture, the fog's colour is there" % found[0])
            return False
        size, first = bits // 8, 18 + tga[0]
        rows = [tga[first + y * width * size: first + (y + 1) * width * size] for y in range(height)]
        if not flags & 0x20:
            rows.reverse()
        sides += [b"".join(row[x: x + 3] for x in range(0, len(row), size)) for row in rows]
    with open(path, "wb") as f:
        f.write(struct.pack("<BBB9xHHBB", 0, 0, 2, 256, len(sides), 24, 0x20) + b"".join(sides))
    return True


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--disc", required=True, help="the game's disc image (.bin)")
    ap.add_argument("--half-life", required=True, help='the Half-Life folder ("...\\steamapps\\common\\Half-Life")')
    ap.add_argument("--out", required=True, help='the "mods" folder next to the game')
    ap.add_argument("--check", type=int, default=0, metavar="N", help="test each room's collision with N random moves")
    ap.add_argument("--map", default="de_dust2", choices=sorted(
        f[:-3] for f in os.listdir(os.path.join(HERE, "goldsrc", "maps")) if f.endswith(".py")))
    args = ap.parse_args(argv)
    use_map(args.map)
    began = time.time()

    folders = [os.path.join(args.half_life, f) for f in M.FOLDERS]
    level = bsp30.Map(os.path.join(args.half_life, *M.FILE.split("/")))
    lost = level.load_wads(folders)
    bigfile = disc.BigFile(args.disc)
    rooms = [Room(*r) for r in M.ROOMS]
    for room in rooms:
        units.check_new_name(bigfile, room.name)

    kinds = {int(e["model"][1:]): e["classname"] for e in level.entities if e.get("model", "").startswith("*")}
    drawn, sky = [], []
    left_out = brushes.arrange(level, M)      # first: the others go by the faces' numbers
    hidden = sight.sealed(level)
    print("%d faces of sealed pockets left out" % len(hidden))
    for number, f in enumerate(level.faces):
        if number in hidden or f.model in left_out:
            continue
        name, kind = f.texture.name.lower(), kinds.get(f.model, "worldspawn")
        if name == "sky" and f.model == 0:
            sky.append(polygons.Patch(f.points, [f]))
        elif name not in NOT_DRAWN and kind not in NO_MODEL and not kind.startswith("trigger_"):
            drawn.append(polygons.Patch(f.points, [f]))
    if M.SHEET_TEXELS:
        made = atlas.repeat([p.face for p in drawn], M.SHEET_TEXELS)
        level.textures = [made.get(t.name, t) for t in level.textures]
        print("%d textures several times in one" % len(made))
    drawn, sky = polygons.join(drawn), polygons.join(sky, True)
    if hasattr(M, "WALLS"):
        sky = brushes.walls(M)

    used = set()
    for patch in drawn:
        tree = TREE_GHOST if kinds.get(patch.face.model) in WALK_THROUGH else TREE_SOLID
        for room in rooms:
            for box in room.boxes:
                points = in_box(patch.points, box)
                if not points:
                    continue
                for piece, column, row in polygons.tiles(polygons.Patch(points, patch.faces)):
                    used.add(patch.face.texture.name)
                    room.pieces.append((tree, piece, patch, column, row))
    for patch in sky:
        for room in rooms:
            for box in room.boxes:
                points = in_box(patch.points, box)
                if points:
                    room.sky.append(points)

    textures = {t.name: t for t in level.textures if t.name in used}
    if set(lost) & set(textures):
        raise SystemExit("no .wad has these textures: %s" % ", ".join(sorted(set(lost) & set(textures))))
    sheet, placed = atlas.build(textures)
    print("textures: " + ", ".join("%s %dx%d%s" % (n, p.w, p.h, "" if (p.w, p.h) == (textures[n].width, textures[n].height)
                                   else " (of %dx%d)" % (textures[n].width, textures[n].height))
                                   for n, p in sorted(placed.items())))
    print("doorways:")
    connect(level, rooms)
    look_through(level, rooms)

    root = os.path.join(args.out, args.map)
    shape = spectral.Shape(level, NOT_DRAWN, M.STAND_HIGH, [[to_map(p) for p in door[3]] for room in rooms for door in room.doors])
    jobs = []
    boxes = solid_boxes(level)
    for room in rooms:
        room.objects = []
        for kind, x, y, height in M.PLACED[room.name]:
            if kind in M.SCENES:      # these are exactly there
                px, py, z = x, y, ground(level, x, y, room, height)
            else:
                px, py, z = clear_spot(level, boxes, x, y, height, room)
            room.objects.append((kind, to_game((px, py, z + 2 + FLOATS.get(kind, 0)))))
        x, y, *height = M.STARTS[room.name]
        start = to_game((x, y, ground(level, x, y, room, *height) + 2)), START_TURN
        jobs.append((args.map, args.disc, room, placed, start, shape, root, args.check))
    with ProcessPoolExecutor(min(4, os.cpu_count() or 1)) as pool:
        for said in pool.map(write_room, jobs):
            print(said)
    with open(os.path.join(root, "textures.tga"), "wb") as f:
        f.write(sheet)
    has_sky = sky_picture(level, folders, os.path.join(root, "sky.tga"))
    with open(os.path.join(root, "units.txt"), "w", newline="\n") as f:
        f.writelines("%s = %s\n" % (room.name, CONTAINER) for room in rooms)
    with open(os.path.join(root, "mod.ini"), "w", newline="\n") as f:
        f.write("name=%s\nauthor=%s, imported from your own copy\n"
                "description=%s, in the launcher's Area list.\n" % (M.TITLE, M.CREDIT, M.WHAT))
        units_name = M.ROOMS[0][0].rstrip("0123456789")
        if has_sky:
            f.write("sky=%s, sky.tga\n" % units_name)
        f.write("mist=%s\n" % units_name)
        f.write("textures=%s, textures.tga\n" % units_name)
        # polygons this large do not sort well
        f.write("depth=%s\n" % units_name)
        # the usual start first
        for room in sorted(rooms, key=lambda r: r.name != M.START):
            f.write("area=%s, %s: %s\n" % (room.name, args.map, room.title))
    vrambudget.check_files(args.disc, root, [r.name for r in rooms], None, args.map)
    print("wrote %s in %.0f s" % (root, time.time() - began))
    return 0


if __name__ == "__main__":
    sys.exit(main())
