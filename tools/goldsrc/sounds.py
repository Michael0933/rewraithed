"""A unit's own sounds: the .snf lists their numbers, and the .smf has for each its
attributes and its wave (AADLIB.c, aadLoadDynamicSfxReturn2). The others are always loaded.
An object of the disc finds its own in the files of each unit that has it."""

import struct

import disc
from drm import Drm

LIST, FIRST, ENTRY = 20, 16, 24     # the .snf's header, the .smf's, and a sound's before its wave
COUNT, MADE_COUNT = 10, 8           # where the number of sounds is in each
PERIODIC = 0


def read(bigfile, unit):
    """The .snf's header, the .smf's, and {number: attributes and wave}."""
    names, waves = (bigfile.read_file(disc.level_path(unit).replace(".drm", end), unit) for end in (".snf", ".smf"))
    sounds, at = {}, FIRST
    for _ in range(struct.unpack_from("<H", names, COUNT)[0]):
        number, size = struct.unpack_from("<H18xI", waves, at)
        sounds[number] = waves[at:at + ENTRY + size]
        at += ENTRY + size
    return names[:LIST], waves[:FIRST], sounds


def of_object(bigfile, name):
    """The numbers of the sounds an object makes by itself (SOUND_ProcessInstanceSounds)."""
    d = Drm(bigfile.read_file("\\kain2\\object\\%s\\%s.drm" % (name, name)))
    at, numbers = d.ptr(0x28), set()
    if at is None or bytes(d.body[at:at + 2]) != b"\xbe\xef":
        return numbers
    count, at = d.body[at + 2], at + 4
    for _ in range(count):
        kind, listed = d.body[at], d.body[at + 1]
        at += 18 if kind == PERIODIC else 14
        numbers.update(d.unpack("%dH" % listed, at))
        at += 2 * listed
    return numbers


def with_objects(bigfile, unit, objects):
    """The .snf and .smf of `unit` with the sounds of `objects` ({name: a unit that has it})."""
    names, waves, sounds = read(bigfile, unit)
    for name, home in sorted(objects.items()):
        theirs = read(bigfile, home)[2]
        for number in sorted(of_object(bigfile, name) & set(theirs)):
            sounds.setdefault(number, theirs[number])
    names, waves = bytearray(names), bytearray(waves)
    struct.pack_into("<H", names, COUNT, len(sounds))
    struct.pack_into("<H", waves, MADE_COUNT, len(sounds))
    listed = struct.pack("<%dH" % len(sounds), *sounds)
    return bytes(names) + listed + bytes(-len(listed) % 4), bytes(waves) + b"".join(sounds.values())
