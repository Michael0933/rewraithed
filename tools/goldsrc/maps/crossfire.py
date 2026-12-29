"""crossfire, of Half-Life's multiplayer. The building has a tunnel level, a ground floor and
an upper floor, 160 map units apart, one above the other: its rooms are columns, each with
all three. Its lifts, which only go from the ground to the upper floor, stay halfway: a step
of 80 units, 560 of the game's, that Raziel can climb."""

FILE = "valve/maps/crossfire.bsp"
FOLDERS = ("valve",)        # where its textures and sky are
TITLE = "Half-Life: Crossfire"
CREDIT = "Valve"
WHAT = "The Half-Life multiplayer map as nine connected rooms"
CENTRE = (-64, -630, -1696)     # of the map: what goes to 0, 0, 0
HAZE = (125, 105, 95)       # fog and sky: the desert's horizon
STAND_HIGH = -1290          # higher floors are roofs
SOLID = {"func_wall", "func_door", "func_healthcharger", "func_recharge", "func_button"}    # models in the way
MOST_FACES = 3600           # triangles in a room: the rooms around it are loaded too
LEAST_SEEN_BESIDE = 0.003   # of the lines to a room beside one, around a third room
SHEET_TEXELS = 1700000      # its small textures are on the sheet several times over, up to this
WALLS_ON_CUTS = True        # some walls are right where two rooms meet

FAR = 1.0e5
LAND = -1475                # around the yard and over the bunker
ROOFS = -1350               # of the building: they belong to the yard, which they are seen from
CEILING = -1080             # no doorway is higher

# The rooms: name, title, and the boxes (x0, y0, x1, y1), in map units, that are its own; two
# more numbers are the lowest and highest of a box.
ROOMS = [
    ("cross1", "Bunker Gate", [(-FAR, -1800, FAR, -1480), (-FAR, -FAR, FAR, -1800, LAND, FAR)]),
    ("cross2", "Yard", [(-FAR, -1480, FAR, -64), (-FAR, -64, FAR, FAR, ROOFS, FAR)]),
    ("cross3", "South Halls", [(-FAR, -64, FAR, 128, -FAR, ROOFS)]),
    ("cross4", "West Wing", [(-FAR, 128, -640, FAR, -FAR, ROOFS)]),
    ("cross5", "Courtyard", [(-640, 128, 256, 1088, -FAR, ROOFS), (256, 576, FAR, 768, -FAR, ROOFS),
                             (-640, 1088, -448, FAR, -FAR, ROOFS), (64, 1088, 256, FAR, -FAR, ROOFS)]),
    ("cross6", "North Wing", [(-448, 1088, 64, FAR, -FAR, ROOFS)]),
    ("cross7", "East Wing", [(256, 768, FAR, FAR, -FAR, ROOFS)]),
    ("cross8", "Southeast Wing", [(256, 128, FAR, 576, -FAR, ROOFS)]),
    ("cross9", "Command Bunker", [(-FAR, -FAR, FAR, -1800, -FAR, LAND)]),
]
START = "cross2"

# What moves, by its name: how far from its place it stays, or that it is not there (the
# bunker's doors and hatches are open until its button is pressed)
MOVED = {"lift1": (0, 0, 80), "lift2": (0, 0, 80), "lift3": (0, 0, 80), "lift4": (0, 0, 80)}
LEFT_OUT = {"bunker_maindoor", "bunker_towerdoors", "secret_door"}

# The two towers have ladders, which Raziel cannot climb: crates in front of them, a corner
# and the one across, are steps (low corner, high corner, texture, light)
CRATES = [((x0 if side > 0 else -x0 - 56, -1532, -1632 + 80 * k), (x0 + 56 if side > 0 else -x0, -1484, -1552 + 80 * k),
           "xcrate10a", (150, 135, 110))
          for side in (1, -1) for x0, high in ((432, 3), (488, 2), (544, 1)) for k in range(high)]

# The land around, which is only seen from afar: outside this box, and from this height
# up, each repeat of its texture is this many times as large
FAR_LAND = ((-1024, -1776, 896, 1536), LAND, 16)

# Where the player cannot go, instead of the map's sky, which is far out over that land:
# (axis, side it faces, place, (low, high) of the other axes)
WALLS = [
    (0, 1, -1024, (-1776, 1536), (-1500, CEILING)), (0, -1, 896, (-1776, 1536), (-1500, CEILING)),
    (1, 1, -1776, (-1024, 896), (-1470, CEILING)), (1, -1, -64, (-1024, 896), (ROOFS, CEILING)),
    (1, -1, 1536, (-1024, 896), (-1500, ROOFS)),
    (2, -1, CEILING, (-1024, 896), (-1776, -64)), (2, -1, ROOFS - 2, (-1024, 896), (-64, 1536)),
]

# Who and what is in each room: (object, x, y, height), as in de_dust2. The human hunters hold
# the bunker and the yard, the vampires the building.
PLACED = {
    "cross1": [("hunter", -450, -1650, -1760), ("eaggot", 384, -1610, -1312), ("eaggot", -384, -1610, -1312),
               ("soul", 450, -1650, -1760)],
    "cross2": [("hunter", -600, -1000, -1696), ("hunter", 600, -700, -1696), ("sluagh", -300, -700, -1696),
               ("eaggotu", 0, -950, -1696), ("portal", 300, -1300, -1696), ("soul", -700, -1250, -1696),
               ("soul", 700, -1200, -1696)],
    "cross3": [("skinner", 0, 64, -1696), ("sluagh", -750, 64, -1536), ("eaggots", 650, 64, -1536),
               ("portal", 200, 64, -1696), ("soul", -600, 64, -1536)],
    "cross4": [("skinner", -900, 500, -1696), ("ronin", -900, 1050, -1536), ("sluagh", -900, 1080, -1696),
               ("eaggot", -760, 320, -1536), ("portal", -900, 650, -1536), ("soul", -800, 1000, -1536),
               ("soul", -900, 800, -1696)],
    "cross5": [("ronin", -550, 1250, -1696), ("sluagh", 0, 700, -1856), ("healthu", -200, 650, -1856),
               ("eaggots", -540, 1440, -1696), ("portal", 500, 680, -1856), ("soul", -550, 260, -1696),
               ("soul", -350, 420, -1856)],
    "cross6": [("ronin", -120, 1330, -1536), ("sluagh", -200, 1400, -1696), ("eaggots", -300, 1450, -1696),
               ("portal", -100, 1420, -1696), ("soul", -150, 1180, -1536)],
    "cross7": [("skinner", 520, 880, -1680), ("ronin", 750, 1200, -1536), ("sluagh", 480, 1250, -1856),
               ("eaggot", 380, 1300, -1536), ("portal", 350, 1080, -1680), ("soul", 550, 1430, -1856),
               ("soul", 780, 840, -1536)],
    "cross8": [("skinner", 700, 350, -1856), ("sluagh", 400, 450, -1856), ("eaggots", 540, 450, -1536),
               ("portal", 780, 220, -1856), ("soul", 800, 330, -1536)],
    "cross9": [("hunter", -480, -1880, -1760), ("sluagh", 0, -2350, -1850), ("eaggots", -540, -2600, -1800),
               ("eaggots", 540, -2600, -1800), ("portal", 540, -2250, -1824), ("soul", -560, -1950, -1760)],
}

# The objects' UniqueIDs, in the order of PLACED: free, as in de_dust2, and none of that one's
OBJECT_IDS = [*range(182, 190), *range(589, 599), *range(1845, 1862), *range(2119, 2130), *range(3571, 3582),
              *range(3811, 3822)]
# for the markers and camera paths of the upgrades' scenes, and how far each scene turns
SCENES = {"eaggotu": ([5501, 5502, 5503], 0), "healthu": ([5504, 5505, 5506, 5507, 5508, 5509], 0)}

# Where Raziel starts in each room, if it is the first: a spot on the ground, facing +y, as the
# camera does at first; the third number is about how high.
STARTS = {
    "cross1": (0, -1700, -1760), "cross2": (488, -1000, -1696), "cross3": (-200, 64, -1696), "cross4": (-940, 720, -1696),
    "cross5": (-550, 250, -1696), "cross6": (-200, 1330, -1696), "cross7": (450, 1150, -1680), "cross8": (700, 420, -1856),
    "cross9": (0, -2000, -1760),
}
