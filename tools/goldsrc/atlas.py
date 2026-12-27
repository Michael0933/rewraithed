"""The texture sheet every room of the map shares: 2048 x 256 texels of 4 bits
(a room's whole block of video memory), 8 pages of 256 x 256, which no texture
may cross, with a 16-colour table per texture."""
import math
import struct

import newtex

PAGES, PAGE = 8, 256
WIDTH = 512         # halfwords in a row: 4 texels each
AREA_X = 512        # where the block is in video memory
BLENDS = 0x8000     # of a colour: where the game adds a distant texture to its fog


class Placed:
    def __init__(self, page, x, y, w, h, clut):
        self.tpage = (AREA_X // 64) + page          # 4-bit, no blending
        self.clut = clut
        self.x, self.y, self.w, self.h = x, y, w, h


def _pack(sizes, free_rows):
    """{name: (page, x, y)} or None, shelf by shelf, tallest first."""
    shelves = []            # [page, y, height, next x]
    bottom = [0] * PAGES
    out = {}
    for name, (w, h) in sorted(sizes.items(), key=lambda s: (-s[1][1], -s[1][0], s[0])):
        for shelf in shelves:
            if h <= shelf[2] and shelf[3] + w <= PAGE:
                break
        else:
            for page in range(PAGES):
                if bottom[page] + h <= PAGE - free_rows:
                    shelf = [page, bottom[page], h, 0]
                    bottom[page] += h
                    shelves.append(shelf)
                    break
            else:
                return None
        out[name] = shelf[0], shelf[3], shelf[1]
        shelf[3] += w
    return out


def build(textures, uses):
    """(sheet as 256 rows of 512 halfwords, {name: Placed}). `uses`: how often each
    texture shows; the ones that show least shrink first when all do not fit."""
    free_rows = -(-len(textures) // 32)     # colour tables: 32 in a row of the block
    scale = {n: min(1.0, PAGE / max(t.width, t.height)) for n, t in textures.items()}

    def sizes():
        return {n: (max(8, int(t.width * scale[n] / 4 + 0.5) * 4), max(8, int(t.height * scale[n] / 4 + 0.5) * 4))
                for n, t in textures.items()}

    while True:
        size = sizes()
        spots = _pack(size, free_rows)
        if spots is not None:
            break
        worst = max(size, key=lambda n: size[n][0] * size[n][1] / math.sqrt(uses.get(n, 0) + 1.0))
        scale[worst] *= 0.9

    sheet = [0] * (WIDTH * PAGE)
    placed = {}
    for k, (name, (page, x, y)) in enumerate(sorted(spots.items())):
        t = textures[name]
        w, h = size[name]
        image = newtex.resize(t.width, t.height, t.pixels(), w, h)
        holes = any(p[3] < 128 for p in image)
        colours = newtex.median_cut([p[:3] for p in image if p[3] >= 128] or [(0, 0, 0)], 15 if holes else 16)
        table = ([0] if holes else []) + [newtex.to_15bit(*c) | BLENDS for c in colours]
        table += [table[-1]] * (16 - len(table))
        nearest = {}
        for row in range(h):
            for col in range(w):
                p = image[row * w + col]
                if p not in nearest:
                    nearest[p] = 0 if p[3] < 128 else holes + min(
                        range(len(colours)), key=lambda i: sum((colours[i][c] - p[c]) ** 2 for c in range(3)))
                sheet[(y + row) * WIDTH + page * 64 + (x + col) // 4] |= nearest[p] << (4 * ((x + col) % 4))
        cx, cy = (k % 32) * 16, PAGE - 1 - k // 32
        sheet[cy * WIDTH + cx: cy * WIDTH + cx + 16] = table
        placed[name] = Placed(page, x, y, w, h, ((AREA_X + cx) // 16) | (cy << 6))
    return sheet, placed


def crm(header, sheet):
    """A room's .crm: the header of one from the disc, and the sheet."""
    return bytes(header) + struct.pack("<%dH" % len(sheet), *sheet)
