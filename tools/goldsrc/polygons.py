"""Turns map polygons into Soul Reaver terrain triangles: joined where the map
compiler cut them, clipped to rooms, cut where their texture repeats (terrain
textures cannot repeat), and cut finer where the baked light changes."""
import math

EPS = 0.02


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def normal_of(points):
    """Of the first three corners, seen from the front; as long as they are far apart."""
    u, v = ([points[k][i] - points[0][i] for i in range(3)] for k in (1, 2))
    return u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]


def clip(points, normal, dist):
    """The part of a convex polygon where dot(normal, p) >= dist."""
    out = []
    ds = [dot(normal, p) - dist for p in points]
    for i, p in enumerate(points):
        q, dp, dq = points[(i + 1) % len(points)], ds[i], ds[(i + 1) % len(points)]
        if dp >= -EPS:
            out.append(p)
        if (dp > EPS and dq < -EPS) or (dp < -EPS and dq > EPS):
            t = dp / (dp - dq)
            out.append(tuple(p[k] + (q[k] - p[k]) * t for k in range(3)))
    return tidy(out)


def tidy(points):
    """Without repeated corners; [] if fewer than three are left."""
    out = []
    for p in points:
        if not out or max(abs(p[k] - out[-1][k]) for k in range(3)) > EPS:
            out.append(p)
    while len(out) > 1 and max(abs(out[0][k] - out[-1][k]) for k in range(3)) <= EPS:
        out.pop()
    return out if len(out) >= 3 else []


def without_midpoints(points):
    """Without the corners that lie on a straight edge."""
    out = []
    n = len(points)
    for i in range(n):
        a, b, c = points[i - 1], points[i], points[(i + 1) % n]
        u = [b[k] - a[k] for k in range(3)]
        v = [c[k] - b[k] for k in range(3)]
        x = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        if math.sqrt(dot(x, x)) > 0.004 * math.sqrt(dot(u, u) * dot(v, v)):
            out.append(b)
    return out if len(out) >= 3 else []


def area(points):
    a = points[0]
    s = [0.0, 0.0, 0.0]
    for i in range(1, len(points) - 1):
        u = [points[i][k] - a[k] for k in range(3)]
        v = [points[i + 1][k] - a[k] for k in range(3)]
        s[0] += u[1] * v[2] - u[2] * v[1]
        s[1] += u[2] * v[0] - u[0] * v[2]
        s[2] += u[0] * v[1] - u[1] * v[0]
    return math.sqrt(dot(s, s)) / 2


class Patch:
    """A convex polygon and the map faces it was joined from (for their light)."""

    def __init__(self, points, faces):
        self.points = points
        self.faces = faces

    @property
    def face(self):
        return self.faces[0]

    def light_at(self, p):
        if len(self.faces) == 1:
            return self.faces[0].light_at(p)
        best, away = self.faces[0], None
        for f in self.faces:
            pts = f.points
            d = 0.0             # how far outside the face the point is
            for i, a in enumerate(pts):
                b = pts[(i + 1) % len(pts)]
                e = [b[k] - a[k] for k in range(3)]
                n = f.normal
                side = (n[1] * e[2] - n[2] * e[1], n[2] * e[0] - n[0] * e[2], n[0] * e[1] - n[1] * e[0])
                size = math.sqrt(dot(side, side)) or 1.0
                d = max(d, -dot(side, [p[k] - a[k] for k in range(3)]) / size)
            if away is None or d < away:
                best, away = f, d
        return best.light_at(p)


def _join(a, b, normal):
    """The polygon of two that share an edge, if it is convex."""
    near = lambda p, q: max(abs(p[k] - q[k]) for k in range(3)) < EPS  # noqa: E731
    for i in range(len(a)):
        p, q = a[i], a[(i + 1) % len(a)]
        for j in range(len(b)):
            if near(b[j], q) and near(b[(j + 1) % len(b)], p):
                pts = [a[(i + 1 + k) % len(a)] for k in range(len(a))]
                pts += [b[(j + 2 + k) % len(b)] for k in range(len(b) - 2)]
                n = len(pts)
                for k in range(n):
                    o, m, r = pts[k - 1], pts[k], pts[(k + 1) % n]
                    u = [m[x] - o[x] for x in range(3)]
                    v = [r[x] - m[x] for x in range(3)]
                    turn = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
                    if dot(turn, normal) < -0.001 * math.sqrt(dot(u, u) * dot(v, v)):
                        return None
                return without_midpoints(pts)
    return None


def join(patches, ignore_texture=False):
    """Joins patches on one plane with the same texture, laid the same way."""
    groups = {}
    for p in patches:
        f = p.face
        key = (f.model, tuple(round(c, 3) for c in f.normal), round(dot(f.normal, p.points[0]), 1))
        if not ignore_texture:
            key += (f.texture.name, tuple(round(c, 3) for c in f.axes))
        groups.setdefault(key, []).append(p)
    out = []
    for group in groups.values():
        again = True
        while again:
            again = False
            for i in range(len(group)):
                j = i + 1
                while j < len(group):
                    pts = _join(group[i].points, group[j].points, group[i].face.normal)
                    if pts:
                        group[i] = Patch(pts, group[i].faces + group[j].faces)
                        del group[j]
                        again = True
                    else:
                        j += 1
        out += group
    return out


def tiles(patch):
    """[(points, column, row)]: the patch cut at every repeat of its texture."""
    f = patch.face
    a, w, h = f.axes, f.texture.width, f.texture.height
    parts = [(patch.points, None, None)]
    for axis, size, first in ((a[0:4], w, True), (a[4:8], h, False)):
        cut = []
        for pts, col, row in parts:
            st = [dot(axis, p) + axis[3] for p in pts]
            lo, hi = math.floor(min(st) / size + 0.004), math.ceil(max(st) / size - 0.004)
            for i in range(lo, max(hi, lo + 1)):
                q = pts
                if i > lo:
                    q = clip(q, axis[:3], i * size - axis[3]) if q else q
                if i < hi - 1:
                    q = clip(q, tuple(-c for c in axis[:3]), axis[3] - (i + 1) * size) if q else q
                if q:
                    cut.append((q, i if first else col, row if first else i))
        parts = cut
    return parts


def split_by_light(patch, points, limit, smallest):
    """Cuts a piece in half, across its longer side, while the light in it is
    far from what its corners alone would show (`limit`, of 255)."""
    f = patch.face
    st = [f.texel(p) for p in points]
    size = [max(c[k] for c in st) - min(c[k] for c in st) for k in (0, 1)]
    k = 0 if size[0] >= size[1] else 1
    if size[k] < 2 * smallest or f.light is None:
        return [points]
    corner = [sum(patch.light_at(p)) / 3 for p in points]
    worst = 0.0
    n = len(points)
    for i in range(n):
        for t in (0.25, 0.5, 0.75):
            for j in ((i + 1) % n, (i + n // 2) % n):
                p = tuple(points[i][x] + (points[j][x] - points[i][x]) * t for x in range(3))
                worst = max(worst, abs(sum(patch.light_at(p)) / 3 - corner[i] - (corner[j] - corner[i]) * t))
    if worst <= limit:
        return [points]
    axis = f.axes[4 * k: 4 * k + 4]
    middle = (max(c[k] for c in st) + min(c[k] for c in st)) / 2
    middle = round(middle / 16) * 16
    if not min(c[k] for c in st) + 1 < middle < max(c[k] for c in st) - 1:
        return [points]
    out = []
    for sign in (1, -1):
        q = clip(points, tuple(sign * c for c in axis[:3]), sign * (middle - axis[3]))
        if q:
            out += split_by_light(patch, q, limit, smallest)
    return out


def _twice_area(a, b, c):
    u = [b[k] - a[k] for k in range(3)]
    v = [c[k] - a[k] for k in range(3)]
    x = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
    return math.sqrt(dot(x, x))


def triangles(points):
    """[(i, j, k)]: a convex polygon as triangles, by corner number. Corners in
    the middle of an edge are kept, and each is a corner of some triangle."""
    n = len(points)
    if n == 4 and all(_twice_area(points[i - 1], points[i], points[(i + 1) % 4]) > 1 for i in range(4)):
        # alike quads the same way, so that they share texture entries
        return [(0, 1, 2), (0, 2, 3)]
    left = list(range(n))
    out = []
    while len(left) > 3:
        best, score = None, 0.0
        for i in range(len(left)):
            a, b, c = left[i - 1], left[i], left[(i + 1) % len(left)]
            size = _twice_area(points[a], points[b], points[c])
            if size <= 1:
                continue
            rest = left[:i] + left[i + 1:]
            if all(_twice_area(points[rest[0]], points[rest[k]], points[rest[k + 1]]) <= 1
                   for k in range(1, len(rest) - 1)):
                continue        # what is left would be a line
            longest = max(sum((points[p][k] - points[q][k]) ** 2 for k in range(3))
                          for p, q in ((a, b), (b, c), (c, a)))
            if size / longest > score:
                best, score = i, size / longest
        if best is None:
            return out
        out.append((left[best - 1], left[best], left[(best + 1) % len(left)]))
        del left[best]
    if len(left) == 3 and _twice_area(*(points[i] for i in left)) > 0:
        out.append(tuple(left))
    return out


CELL = 512


class Corners:
    """Every corner of the drawn pieces, in whole game units, so that pieces
    which touch can use the same ones: an edge that passes another piece's corner
    without having it leaves a hairline gap once corners are rounded."""

    def __init__(self, near=1.5):
        self.near = near
        self.cells = {}
        self.same = {}

    def add(self, p):
        """The corner to use for p: one already there, if it is as good as p."""
        if p in self.same:
            return self.same[p]
        cell = tuple(c // CELL for c in p)
        best = p
        for q in self._around(p, p, self.near):
            if sum((p[k] - q[k]) ** 2 for k in range(3)) <= self.near ** 2:
                best = q
                break
        else:
            self.cells.setdefault(cell, []).append(p)
        self.same[p] = best
        return best

    def _around(self, a, b, slack):
        lo = [int(math.floor((min(a[k], b[k]) - slack) / CELL)) for k in range(3)]
        hi = [int(math.floor((max(a[k], b[k]) + slack) / CELL)) for k in range(3)]
        for x in range(lo[0], hi[0] + 1):
            for y in range(lo[1], hi[1] + 1):
                for z in range(lo[2], hi[2] + 1):
                    yield from self.cells.get((x, y, z), ())

    def on_edge(self, a, b):
        """[(how far along, corner)]: the corners between a and b."""
        e = [b[k] - a[k] for k in range(3)]
        size = float(dot(e, e))
        out = []
        for p in self._around(a, b, self.near):
            if p == a or p == b:
                continue
            v = [p[k] - a[k] for k in range(3)]
            t = dot(v, e) / size
            if 0 < t < 1 and sum((v[k] - e[k] * t) ** 2 for k in range(3)) <= self.near ** 2:
                out.append((t, p))
        return sorted(out)
