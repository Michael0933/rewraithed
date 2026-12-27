"""The scenes of Soul Reaver's upgrades: the first time Raziel comes near one for energy, or
for health, he goes up to it, camera paths show it and he speaks about it. A flag of the
save remembers each. Copied from units of the user's disc, with their places turned and moved.

The game shows the small energy pickups only to a Raziel with a glyph, which he gets
in another place of the game. Here the scene of the energy gives him the first one.
"""

import math
import struct

INTRO = 0x4C            # the size of an Intro
EVENT = 0x1C            # and of an Event
INSTANCE = 1            # EventBasicObject.id
OTHER_EVENT = 3
# a script's words. The scenes start so: a variable of the event that is object 0 is 1
SEEN = (8, 5, 1, 0, 2, 3), (12, 1, 3)
ENERGY = 1              # the variable of the energy's; the health's is 0
# the player, attribute 111 (an ability), the number 18, set: the Force glyph
GIVE_GLYPH = (5, 29, 2, 111, 12, 18, 3)

# The game threw the pickups of the loaded rooms away, for good. Once the scene was seen
# and variable k of this event (object `own`) is 0: it is 1, and after 30 frames object
# `pickup` comes in. The game does not try this with a room that is not loaded, which
# shows its pickups when it is.
def seen(own, k):
    return 6, 5, 1, 0, 2, 3, 1, 12, 1, 4, 5, 1, own, 2, 3, k, 12, 0, 4, 5, 7


def bring_in(own, k, pickup):
    return 8, 5, 1, own, 2, 3, k, 12, 1, 3, 5, 28, 2, 49, 30, 5, 1, pickup, 2, 62, 5, 9


class Turn:
    """From around one place to around another. `angle`: 4096 is a whole turn."""

    def __init__(self, origin, place, angle):
        self.origin, self.place, self.angle = origin, place, angle
        turn = angle * math.tau / 4096
        self.cos, self.sin = math.cos(turn), math.sin(turn)

    def step(self, x, y, z):
        return round(x * self.cos - y * self.sin), round(x * self.sin + y * self.cos), z

    def point(self, *p):
        moved = self.step(*(a - b for a, b in zip(p, self.origin)))
        return tuple(a + b for a, b in zip(moved, self.place))


def append(d, data):
    d.body += b"\0" * (-len(d.body) % 4)
    at = len(d.body)
    d.body += data
    return at


def point_to(d, at, target):
    d.pack("I", at, target)
    if at not in d.reloc:
        d.reloc.add(at)
        d.reloc_order.append(at)


def copy_path(d, source, multi, turn):
    """A copy of an intro's MultiSpline, which only has a path of positions."""
    if any(multi + k in source.reloc for k in (4, 8, 12)):
        raise ValueError("a camera path of the scene also turns or scales")
    spline = source.ptr(multi)
    count, kind = source.unpack("hH", spline + 4)
    keys = append(d, bytes(source.body[source.ptr(spline):source.ptr(spline) + count * 0x20]))
    for key in range(keys, keys + count * 0x20, 0x20):
        d.pack("3h", key + 2, *turn.point(*d.unpack("3h", key + 2)))
        for tangent in (key + 0x08, key + 0x14):
            d.pack("3i", tangent, *turn.step(*d.unpack("3i", tangent)))
    new_spline = append(d, struct.pack("<IhH", 0, count, kind))
    point_to(d, new_spline, keys)
    new_multi = append(d, bytes(source.body[multi:multi + 0x50]))
    point_to(d, new_multi, new_spline)
    return new_multi


def upgrade_event(source, upgrade):
    """The event of the unit with this instance, and its list of objects."""
    events = source.ptr(0xDC)
    for k in range(source.s32(events)):
        event = source.ptr(events + 4 + 4 * k)
        objects = [source.ptr(source.ptr(event + 0x10) + 4 * n) for n in range(source.s16(event + 2))]
        if any(source.s16(o) == INSTANCE and source.s32(o + 8) == upgrade for o in objects):
            return event, objects
    raise ValueError("no event has the upgrade")


def add_code(d, words, bits=0):
    text = append(d, struct.pack("<%dh" % len(words), *words))
    code = append(d, struct.pack("<HHI", len(words), bits, 0))
    point_to(d, code + 4, text)
    return code


def add_upgrade_scene(d, source, source_level, level, name, floor, angle, numbers, height, pickups=()):
    """Adds the scene of `source`'s upgrade `name` to `level` (whose Drm is `d`), which has
    the upgrade and no event. `floor`: the height under it here. `angle`: how far the scene
    turns. `numbers`: UniqueIDs for its markers and camera paths. `height`: the upgrade's,
    over the floor. `pickups`, with the energy's: up to five of the energy pickups in this
    room and the ones beside it, as (unit number, UniqueID)."""
    if d.ptr(0xDC) is not None and d.s32(d.ptr(0xDC)):
        raise ValueError("the level already has events")
    theirs = {it.UniqueID: it for it in source_level.terrain.intros}
    old = next(it for it in theirs.values() if it.name.lower() == name)
    own = next(it for it in level.terrain.intros if it.name.lower() == name)
    event, objects = upgrade_event(source, old.UniqueID)
    unit, old_unit = d.s32(0xF8), source.s32(0xF8)
    guests = [theirs[source.s32(o + 8)] for o in objects if source.s16(o) == INSTANCE and source.s32(o + 8) != old.UniqueID]
    their_floor = next(it.position[2] for it in guests if it.name.lower() == "marker")
    place = own.position[0], own.position[1], floor
    turn = Turn((old.position[0], old.position[1], their_floor), place, angle)
    # the cameras follow the upgrade, which may hang lower here
    camera_turn = Turn(old.position, (place[0], place[1], floor + height), angle)
    d.pack("3h", own.offset + 0x20, place[0], place[1], floor + height)

    # the intros, in a new list with room for them
    terrain = d.ptr(0)
    numbers = dict(zip((it.UniqueID for it in guests), numbers, strict=True))
    first, count = level.terrain.ptrs["introList"], level.terrain.numIntros
    intros = append(d, bytes(d.body[first:first + count * INTRO]) + b"".join(
        bytes(source.body[it.offset:it.offset + INTRO]) for it in guests))
    for at in sorted(r for r in d.reloc if first <= r < first + count * INTRO):
        point_to(d, intros + at - first, d.ptr(at))
    for k, it in enumerate(guests):
        at = intros + (count + k) * INTRO
        paths = [r for r in range(it.offset, it.offset + INTRO, 4) if r in source.reloc]
        if any(r != it.offset + 0x38 for r in paths):
            raise ValueError("%s has more than a path" % it.name)
        d.pack("i", at + 0x14, numbers[it.UniqueID])
        d.pack("3h", at + 0x20, *(camera_turn if paths else turn).point(*it.position))
        d.pack("h", at + 0x1C, (it.rotation[2] + angle) % 4096)
        d.pack("3h", at + 0x44, 0, 0, 0)        # how far it moves in the spectral realm
        if paths:
            point_to(d, at + 0x38, copy_path(d, source, source.ptr(paths[0]), camera_turn))
    for owner, field in ((0, "numIntros"), (terrain, "numIntros")):
        list_at = next(r for r in sorted(d.reloc) if owner <= r < owner + 0x100 and d.ptr(r) == first)
        if d.s32(list_at - 4) != count:
            raise ValueError("%s is not before its list" % field)
        d.pack("i", list_at - 4, count + len(guests))
        d.pack("I", list_at, intros)

    # the event: 1, as the units have it
    new_event = append(d, bytes(source.body[event:event + EVENT]))
    d.pack("h", new_event, 1)
    new_objects = []
    for o in objects:
        kind = source.s16(o)
        if kind == INSTANCE:
            at = append(d, bytes(source.body[o:o + 0x14]))
            number = source.s32(o + 8)
            d.pack("ii", at + 4, unit, own.UniqueID if number == old.UniqueID else numbers[number])
        elif kind == OTHER_EVENT and source.s32(o + 4) != old_unit:
            at = append(d, bytes(source.body[o:o + 0x0C]))
        else:
            raise ValueError("the scene has an object of type %d" % kind)
        new_objects.append(at)
    own_event = len(new_objects)
    new_objects.append(append(d, struct.pack("<hhihh", OTHER_EVENT, 1, unit, -1, 0)))
    for number, unique in pickups:
        new_objects.append(append(d, struct.pack("<hhii", INSTANCE, 0, number, unique) + bytes(8)))
    d.pack("h", new_event + 2, len(new_objects))
    d.pack("B", new_event + 4, source.body[event + 4] + len(pickups))
    for field, items in ((0x10, new_objects), (0x14, None), (0x18, None)):
        if items is None:
            items = []
            listed = source.ptr(event + field)
            for k in range(source.body[event + 4]):
                code = source.ptr(listed + 4 * k)
                size, bits = source.unpack("HH", code)
                words = source.unpack("%dh" % size, source.ptr(code + 4))
                if field == 0x18:
                    # right after it marks itself as seen: the player can skip the rest
                    if (words[:6], words[7:10]) != SEEN:
                        raise ValueError("the scene does not start as expected")
                    if words[6] == ENERGY:
                        words = words[:10] + GIVE_GLYPH + words[10:]
                items.append(add_code(d, words, bits))
            for k in range(len(pickups)):
                items.append(add_code(d, seen(own_event, k) if field == 0x14 else bring_in(own_event, k, own_event + 1 + k)))
        listed = append(d, bytes(4 * len(items)))
        for k, item in enumerate(items):
            point_to(d, listed + 4 * k, item)
        point_to(d, new_event + field, listed)
    events = append(d, struct.pack("<iI", 1, 0))
    point_to(d, events + 4, new_event)
    point_to(d, 0xDC, events)
