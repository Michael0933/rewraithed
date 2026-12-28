"""de_dust2, of Counter-Strike 1.6."""

FILE = "cstrike/maps/de_dust2.bsp"
FOLDERS = ("cstrike", "valve")      # where its textures and sky are
TITLE = "Counter-Strike: de_dust2"
CREDIT = "Valve (map by Dave Johnston)"
WHAT = "The Counter-Strike 1.6 map as eight connected rooms"
CENTRE = (-384, 1136, 0)    # of the map: what goes to 0, 0, 0
HAZE = (200, 180, 140)      # fog and sky
STAND_HIGH = 230            # the roofs are over this
SOLID = {"func_breakable"}  # models that are in the way: crates
MOST_FACES = 4000           # triangles in a room: the rooms around it are loaded too
LEAST_SEEN_BESIDE = 0       # of the lines to a room beside one, around a third room
SHEET_TEXELS = 0            # no texture is on the sheet more than once
MOVED, LEFT_OUT = {}, ()
WALLS_ON_CUTS = False       # no wall is right where two rooms meet

FAR = 1.0e5

# The rooms: name, title, and the boxes (x0, y0, x1, y1), in map units, that are its own.
ROOMS = [
    ("dust1", "Bombsite B", [(-FAR, 1760, -1312, FAR)]),
    ("dust2", "Tunnels", [(-FAR, 830, -520, 1760)]),
    ("dust3", "Outside Tunnels", [(-FAR, -FAR, -912, 830)]),
    ("dust4", "T Start", [(-912, -FAR, FAR, 0)]),
    ("dust5", "CT Start", [(-1312, 1760, -520, FAR), (-520, 1690, 288, FAR)]),
    ("dust6", "Bombsite A", [(64, 1250, 514, 1690), (288, 1690, 514, FAR), (514, 1664, FAR, FAR)]),
    ("dust7", "Long A", [(514, 400, FAR, 1664)]),
    ("dust8", "Mid", [(-912, 0, 514, 830), (-520, 830, 64, 1690), (64, 830, 514, 1250), (514, 0, FAR, 400)]),
]
START = "dust4"

# Who and what is in each room, sparsely: (object, x, y, height), in map units; the
# floor nearest that height, at the nearest spot with room around it. The human
# hunters keep the Counter-Terrorists' side and the vampires the Terrorists', apart
# from the start. The sluagh are in the spectral realm. Vampires are only killed for
# good with the Soul Reaver (-reaver) or fire, light...: there are no weapons. The upgrades of health and energy, healthu and eaggotu, are
# on the red crosses of the bomb sites. eaggot (1) and eaggots (4) restore Eldritch Energy, up
# to the most Raziel can hold: none in a new game. The game hides them until Raziel has a
# glyph: the scene of eaggotu gives him one. The souls are in the spectral realm.
PLACED = {
    "dust1": [("ronin", -1600, 2850, 0), ("ronin", -1900, 2150, 0), ("sluagh", -1700, 2450, 0),
              ("eaggot", -1950, 3050, 0), ("eaggots", -1500, 2300, 0),
              ("portal", -1750, 2050, 0), ("healthu", -1609, 2679, 0), ("soul", -1900, 2700, 0), ("soul", -1500, 1950, 0)],
    "dust2": [("skinner", -1100, 1150, 0), ("sluagh", -1650, 1200, 0), ("eaggots", -950, 1430, -110),
              ("portal", -1450, 1150, 0), ("soul", -1250, 1200, 0), ("soul", -750, 1400, -110)],
    "dust3": [("skinner", -1750, 250, 0), ("skinner", -1950, -700, 100), ("sluagh", -1500, -200, 0),
              ("eaggot", -1450, 500, 0),
              ("portal", -1800, -150, 0), ("soul", -1700, 50, 0), ("soul", -1600, -650, 100)],
    "dust4": [("eaggots", 300, -650, 0),
              ("portal", 50, -750, 0), ("soul", -100, -650, 0), ("soul", 450, -800, 0)],
    "dust5": [("hunter", 150, 2300, -120), ("sluagh", 0, 2350, -120), ("eaggots", -300, 2350, -120),
              ("portal", -100, 2100, -120), ("soul", 100, 2000, -120), ("soul", -400, 2150, -120)],
    "dust6": [("hunter", 1400, 2750, 100), ("hunter", 700, 2700, 100), ("sluagh", 1450, 2250, 0),
              ("eaggot", 1500, 2850, 100), ("eaggots", 420, 1500, 0),
              ("portal", 1150, 2100, 0), ("eaggotu", 1153, 2408, 96), ("soul", 1300, 2100, 0), ("soul", 900, 2650, 100)],
    "dust7": [("hunter", 1500, 1300, 0), ("sluagh", 1100, 900, 0), ("eaggots", 850, 1000, 0),
              ("portal", 1250, 650, 0), ("soul", 1400, 850, 0), ("soul", 1200, 1450, 0)],
    "dust8": [("ronin", -420, 1050, 0), ("sluagh", -350, 700, 0), ("eaggots", 700, 250, 0),
              ("portal", -350, 100, 0), ("soul", -400, 400, 0), ("soul", 950, 250, 0)],
}
# The objects' UniqueIDs, in the order of PLACED: one that another loaded room has keeps an
# object out of the game, and saves remember the dead by it. No level of the disc has these.
OBJECT_IDS = [*range(1351, 1364), *range(2406, 2412), *range(2837, 2844), *range(3228, 3236), *range(4751, 4759),
              *range(1215, 1219), *range(2923, 2927), *range(2969, 2973), *range(3635, 3639)]
# free too: for the markers and camera paths of the upgrades' scenes, and how far each scene
# turns (4096: a whole turn) for Raziel and the camera to have room
SCENES = {"eaggotu": ([3026, 3027, 3028], 2048), "healthu": ([3029, 3030, 5463, 5464, 5465, 5466], 0)}
# Where Raziel starts in each room, if it is the first: a spot on the ground,
# facing +y, as the camera does at first.
STARTS = {
    "dust1": (-1600, 2300), "dust2": (-1700, 1200), "dust3": (-1500, -600), "dust4": (-440, -850),
    "dust5": (-300, 1900), "dust6": (1400, 1900), "dust7": (1500, 600), "dust8": (-440, 300),
}
