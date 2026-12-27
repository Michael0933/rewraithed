"""The sheet with the textures of the whole map, for a mod's textures= (port/src/skybox.c):
tiles of 256 x 256, which no texture may cross, four in a row, in full colour. It is not in
the PSX's video memory, where they would not all fit at their own size."""
import struct

import newtex

TILE, COLUMNS, MOST_ROWS = 256, 4, 8
# of a texture page (port/include/port/textures.h)
OUTSIDE, SHEET, BITS_16 = 0x8000, 0x1000, 2 << 7
BLOCK = 512 * 256 * 2       # bytes: a room's own block of video memory


class Placed:
    def __init__(self, tile, x, y, w, h):
        self.tpage = OUTSIDE | SHEET | BITS_16 | tile
        self.clut = 0           # another would blend it
        self.tile, self.x, self.y, self.w, self.h = tile, x, y, w, h


def _pack(sizes):
    """{name: (tile, x, y)}, shelf by shelf, tallest first."""
    shelves, bottom, out = [], [], {}        # a shelf: [tile, y, height, next x]
    for name, (w, h) in sorted(sizes.items(), key=lambda s: (-s[1][1], -s[1][0], s[0])):
        shelf = next((s for s in shelves if h <= s[2] and s[3] + w <= TILE), None)
        if shelf is None:
            tile = next((k for k, used in enumerate(bottom) if used + h <= TILE), len(bottom))
            if tile == len(bottom):
                bottom.append(0)
            shelf = [tile, bottom[tile], h, 0]
            bottom[tile] += h
            shelves.append(shelf)
        out[name] = shelf[0], shelf[3], shelf[1]
        shelf[3] += w
    return out


def build(textures):
    """(the sheet as a .tga, {name: Placed})"""
    sizes = {n: (min(t.width, TILE), min(t.height, TILE)) for n, t in textures.items()}
    spots = _pack(sizes)
    rows = max(tile for tile, _, _ in spots.values()) // COLUMNS + 1
    if rows > MOST_ROWS:
        raise SystemExit("the textures need %d rows of tiles, %d fit" % (rows, MOST_ROWS))
    width = COLUMNS * TILE
    sheet = bytearray(width * rows * TILE * 3)
    placed = {}
    for name, (tile, x, y) in spots.items():
        t, (w, h) = textures[name], sizes[name]
        image = t.pixels() if (w, h) == (t.width, t.height) else newtex.resize(t.width, t.height, t.pixels(), w, h)
        for row in range(h):
            at = ((tile // COLUMNS * TILE + y + row) * width + tile % COLUMNS * TILE + x) * 3
            sheet[at:at + 3 * w] = b"".join(bytes((p[2], p[1], p[0])) for p in image[row * w:(row + 1) * w])
        placed[name] = Placed(tile, x, y, w, h)
    # from the top down
    return struct.pack("<BBB9xHHBB", 0, 0, 2, width, rows * TILE, 24, 0x20) + bytes(sheet), placed


def crm(header):
    """A room's .crm: the header of one from the disc, and nothing in its video memory."""
    return bytes(header) + bytes(BLOCK)
