"""Rooms that are seen through another one.

The game draws the room the camera is in and those it has a portal to, and loads
those of the room Raziel is in. Where two doorways are in line, the room past the
second needs a portal too: one to look through only, without the faces that take
Raziel to it. It is where that room's own doorway is."""
import random
import struct

import portals
import units
from drm import Drm

SEEN = 0.0004       # of the lines between two rooms: fewer is a glimpse past an edge
EYES = (40, 150)    # above the floor: Raziel's and the camera's, in map units


def clear(level, a, b):
    """Whether nothing of the world is between two places."""
    planes, nodes, contents = level.planes, level.nodes, level.leaf_contents
    todo = [(0, a, b)]
    while todo:
        n, p, q = todo.pop()
        while n >= 0:
            plane, front, back = nodes[n]
            x, y, z, d, _ = planes[plane]
            u = p[0] * x + p[1] * y + p[2] * z - d
            v = q[0] * x + q[1] * y + q[2] * z - d
            if u >= 0 and v >= 0:
                n = front
            elif u < 0 and v < 0:
                n = back
            else:
                t = u / (u - v)
                m = tuple(p[k] + (q[k] - p[k]) * t for k in range(3))
                todo.append((back if u >= 0 else front, m, q))
                n, q = (front if u >= 0 else back), m
        if contents[-1 - n] in (-2, -6):
            return False
    return True


STEP, LARGEST = 8, 60000     # map units, and steps of that size: any larger place is no pocket


def sealed(level):
    """The faces of the pockets that are closed all around, which Half-Life never draws. No
    light reaches them, so each is black; the game could sort one in front of the wall that
    hides it."""
    pockets, out = [], set()
    for number, f in enumerate(level.faces):
        if f.model or f.light is None:
            continue
        middle = [sum(p[k] for p in f.points) / len(f.points) for k in range(3)]
        if any(max(f.light_at(p)) > 0 for p in f.points + [middle]):
            continue
        start = tuple(round((middle[k] + 6 * f.normal[k]) / STEP) for k in range(3))
        pocket = next((p for p in pockets if start in p), None)
        if pocket is None:
            pocket, todo = {start}, [start]
            while todo and len(pocket) <= LARGEST:
                here = todo.pop()
                for k in range(3):
                    for step in (1, -1):
                        there = here[:k] + (here[k] + step,) + here[k + 1:]
                        if there not in pocket and level.is_open([c * STEP + 0.03 for c in there]):
                            pocket.add(there)
                            todo.append(there)
            pockets.append(pocket)
        if len(pocket) <= LARGEST:
            out.add(number)
    return out


def crossing(door, a, b):
    """How far along a line it goes through a doorway (axis, plane, u0, z0, u1, z1), or None."""
    axis, plane, u0, z0, u1, z1 = door
    if (a[axis] - plane) * (b[axis] - plane) >= 0:
        return None
    t = (plane - a[axis]) / (b[axis] - a[axis])
    u, z = (a[k] + (b[k] - a[k]) * t for k in (1 - axis, 2))
    return t if u0 <= u <= u1 and z0 <= z <= z1 else None


def through(level, places, doors, farthest, lines=15000):
    """{(room, seen room): {doorway of the seen room: share of the lines}}, for doorways
    that do not lead from one to the other. `places`: {room: [places in it]}, `doors`:
    {room: [(other room, doorway)]}."""
    chance = random.Random(1)
    out = {}
    names = sorted(places)
    for a in names:
        for c in names:
            if a == c or not places[a] or not places[c]:
                continue
            found = {}
            for _ in range(lines):
                p, q = chance.choice(places[a]), chance.choice(places[c])
                if sum((p[k] - q[k]) ** 2 for k in range(3)) > farthest ** 2:
                    continue
                last = None
                for n, (other, door) in enumerate(doors[c]):
                    t = crossing(door, p, q)
                    if t is not None and (last is None or t > last[0]):
                        last = t, n, other
                if last and last[2] != a and clear(level, p, q):
                    found[last[1]] = found.get(last[1], 0) + 1
            found = {n: k / lines for n, k in found.items() if k / lines >= SEEN}
            if found:
                out[a, c] = found
    return out


def add(data, dest, dest_num, t1, t2, own_num):
    """portals.add without its signal and trigger faces: the room loads and is drawn, and
    nobody goes there through it."""
    d = Drm(data)
    points = list(t1) + list(t2)
    record = bytearray(portals.SIZEOF_PORTAL)
    name = ("%s,%d" % (dest, dest_num)).encode("latin-1")
    record[:len(name)] = name
    struct.pack_into("<ii", record, 0x10, own_num, units.disc.hash_unit(dest))
    for at, pick in ((0x18, min), (0x20, max)):
        struct.pack_into("<3h", record, at, *(pick(p[k] for p in points) for k in range(3)))
    for at, triangle in ((0x2C, t1), (0x44, t2)):
        for k, p in enumerate(triangle):
            struct.pack_into("<3h", record, at + 8 * k, *p)
    base = d.ptr(d.ptr(0) + 0x30)
    count, = struct.unpack_from("<i", d.body, base)
    at = base + 4 + count * portals.SIZEOF_PORTAL
    d.insert(at, portals.SIZEOF_PORTAL)
    base = d.ptr(d.ptr(0) + 0x30)
    at = base + 4 + count * portals.SIZEOF_PORTAL
    d.body[at: at + portals.SIZEOF_PORTAL] = record
    d.pack("i", base, count + 1)
    return d.to_bytes()
