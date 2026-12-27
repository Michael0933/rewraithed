"""Reads a GoldSrc map (.bsp version 30: Half-Life, Counter-Strike 1.6) and the
.wad files with the textures it does not carry itself."""
import os
import re
import struct

LUMPS = ("entities planes textures vertices visibility nodes texinfo faces lighting "
         "clipnodes leaves marksurfaces edges surfedges models").split()
LUXEL = 16      # map units per light sample


class Texture:
    def __init__(self, name, width, height, data=None):
        self.name = name
        self.width = width
        self.height = height
        self.data = data        # (palette indices, [(r, g, b)] * 256) or None

    def pixels(self):
        """[(r, g, b, a)], row by row. '{' textures have holes (index 255)."""
        indices, palette = self.data
        holes = self.name.startswith("{")
        return [(0, 0, 0, 0) if holes and i == 255 else palette[i] + (255,) for i in indices]


def _miptex(blob, at):
    name, w, h, *mips = struct.unpack_from("<16s6I", blob, at)
    tex = Texture(name.split(b"\0")[0].decode("latin-1"), w, h)
    if mips[0]:
        pixels = blob[at + mips[0]: at + mips[0] + w * h]
        # the palette follows the last of the four sizes, after its length
        pal = at + mips[3] + (w // 8) * (h // 8) + 2
        raw = blob[pal: pal + 768]
        tex.data = pixels, [tuple(raw[i: i + 3]) for i in range(0, 768, 3)]
    return tex


def read_wad(path):
    """{lower-case name: Texture} of a WAD3 file."""
    with open(path, "rb") as f:
        blob = f.read()
    magic, count, table = struct.unpack_from("<4sii", blob)
    if magic != b"WAD3":
        raise ValueError("%s is not a WAD3 file" % path)
    out = {}
    for i in range(count):
        at, _, _, kind, packed, _, name = struct.unpack_from("<iiibbh16s", blob, table + 32 * i)
        if kind == 0x43 and not packed:
            out[name.split(b"\0")[0].decode("latin-1").lower()] = _miptex(blob, at)
    return out


class Face:
    """One polygon: its corners (seen from the front, counterclockwise about
    `normal`), texture, and light samples."""

    def __init__(self, points, normal, texture, axes, light, model):
        self.points = points
        self.normal = normal
        self.texture = texture
        self.axes = axes            # (sx, sy, sz, s0, tx, ty, tz, t0), in texels
        self.light = light          # (s0, t0, width, height, rgb bytes) or None
        self.model = model

    def texel(self, p):
        a = self.axes
        return (p[0] * a[0] + p[1] * a[1] + p[2] * a[2] + a[3], p[0] * a[4] + p[1] * a[5] + p[2] * a[6] + a[7])

    def light_at(self, p):
        """The baked light at a point: (r, g, b), 0 to 255, between the samples."""
        if self.light is None:
            return (0.0, 0.0, 0.0)
        s0, t0, w, h, rgb = self.light
        s, t = self.texel(p)
        x = min(max(s / LUXEL - s0, 0.0), w - 1.0)
        y = min(max(t / LUXEL - t0, 0.0), h - 1.0)
        x0, y0 = min(int(x), max(w - 2, 0)), min(int(y), max(h - 2, 0))
        x1, y1 = min(x0 + 1, w - 1), min(y0 + 1, h - 1)
        fx, fy = x - x0, y - y0
        out = []
        for k in range(3):
            a, b = rgb[3 * (y0 * w + x0) + k], rgb[3 * (y0 * w + x1) + k]
            c, d = rgb[3 * (y1 * w + x0) + k], rgb[3 * (y1 * w + x1) + k]
            out.append((a + (b - a) * fx) * (1 - fy) + (c + (d - c) * fx) * fy)
        return tuple(out)


class Map:
    def __init__(self, path):
        with open(path, "rb") as f:
            blob = f.read()
        version, = struct.unpack_from("<i", blob)
        if version != 30:
            raise ValueError("%s is not a GoldSrc map (version %d, not 30)" % (path, version))
        lump = {}
        for i, name in enumerate(LUMPS):
            at, size = struct.unpack_from("<ii", blob, 4 + 8 * i)
            lump[name] = blob[at: at + size]
        self.entities = [dict(re.findall(r'"([^"]*)"\s+"([^"]*)"', e))
                         for e in re.findall(r"\{([^{}]*)\}", lump["entities"].decode("latin-1"))]
        self.textures = self._textures(lump["textures"])
        self.models = list(struct.iter_unpack("<9f4i3i", lump["models"]))
        self.faces = self._faces(lump)
        self.planes = list(struct.iter_unpack("<4fi", lump["planes"]))
        self.nodes = [n[:3] for n in struct.iter_unpack("<ihh6hHH", lump["nodes"])]
        self.leaf_contents = [leaf[0] for leaf in struct.iter_unpack("<ii6hHH4B", lump["leaves"])]

    def is_open(self, p):
        """1 where the world is neither solid nor sky."""
        n = 0
        while n >= 0:
            plane, front, back = self.nodes[n]
            a, b, c, d, _ = self.planes[plane]
            n = front if p[0] * a + p[1] * b + p[2] * c >= d else back
        return self.leaf_contents[-1 - n] not in (-2, -6)

    @staticmethod
    def _textures(blob):
        n, = struct.unpack_from("<i", blob)
        return [_miptex(blob, at) if at >= 0 else Texture("", 16, 16) for at in struct.unpack_from("<%di" % n, blob, 4)]

    def _faces(self, lump):
        vertices = list(struct.iter_unpack("<3f", lump["vertices"]))
        edges = list(struct.iter_unpack("<2H", lump["edges"]))
        surfedges = [e for e, in struct.iter_unpack("<i", lump["surfedges"])]
        planes = list(struct.iter_unpack("<4fi", lump["planes"]))
        texinfo = list(struct.iter_unpack("<8f2i", lump["texinfo"]))
        records = list(struct.iter_unpack("<HHiHH4Bi", lump["faces"]))
        origins = {}
        for e in self.entities:
            if e.get("model", "").startswith("*") and "origin" in e:
                origins[int(e["model"][1:])] = tuple(float(c) for c in e["origin"].split())
        out = []
        for m, model in enumerate(self.models):
            move = origins.get(m, (0.0, 0.0, 0.0))
            for plane, side, first, count, info, s0, s1, s2, s3, light in records[model[14]: model[14] + model[15]]:
                pts = [vertices[edges[e][0] if e >= 0 else edges[-e][1]] for e in surfedges[first: first + count]]
                n = planes[plane][:3]
                if side:
                    n = tuple(-c for c in n)
                axes = texinfo[info][:8]
                face = Face(pts, n, self.textures[texinfo[info][8]], axes, None, m)
                if light >= 0 and s0 != 255:
                    st = [face.texel(p) for p in pts]
                    lo = [int(min(c[k] for c in st) // LUXEL) for k in (0, 1)]
                    hi = [int(-(-max(c[k] for c in st) // LUXEL)) for k in (0, 1)]
                    w, h = hi[0] - lo[0] + 1, hi[1] - lo[1] + 1
                    face.light = lo[0], lo[1], w, h, lump["lighting"][light: light + 3 * w * h]
                if any(move):
                    face.points = [tuple(p[k] + move[k] for k in range(3)) for p in pts]
                    face.axes = tuple(axes[:3]) + (axes[3] - sum(axes[k] * move[k] for k in range(3)),) + \
                        tuple(axes[4:7]) + (axes[7] - sum(axes[4 + k] * move[k] for k in range(3)),)
                # clockwise from the front in the file
                face.points.reverse()
                out.append(face)
        return out

    def load_wads(self, folders):
        """Finds the textures the map lacks in the .wad files it names."""
        missing = [t for t in self.textures if t.data is None and t.name]
        names = [os.path.basename(p.replace("\\", "/")) for p in self.entities[0].get("wad", "").split(";") if p]
        for name in names:
            for folder in folders:
                path = os.path.join(folder, name)
                if os.path.exists(path):
                    wad = read_wad(path)
                    for t in missing:
                        found = wad.get(t.name.lower())
                        if t.data is None and found is not None:
                            t.data = found.data
        return [t.name for t in missing if t.data is None]
