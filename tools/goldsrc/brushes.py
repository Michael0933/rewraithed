"""What a map's module (maps) changes in the map before it is cut into rooms: moving parts,
which stay where they are left, things added to it, and where the player cannot go."""
import math

import bsp30
import polygons

WALL_TILE = 512     # map units: collision has little precision left for larger triangles


def _moved(face, step):
    face.points = [tuple(p[k] + step[k] for k in range(3)) for p in face.points]
    a = face.axes
    face.axes = (*a[:3], a[3] - polygons.dot(a[:3], step), *a[4:7], a[7] - polygons.dot(a[4:7], step))


def _turned(face, origin, angle):
    """About a vertical line through `origin`; `angle` in degrees."""
    c, s = math.cos(math.radians(angle)), math.sin(math.radians(angle))
    turn = lambda v: (v[0] * c - v[1] * s, v[0] * s + v[1] * c, v[2])  # noqa: E731
    back = tuple(-v for v in origin)
    _moved(face, back)
    face.points = [turn(p) for p in face.points]
    face.normal = turn(face.normal)
    face.axes = (*turn(face.axes[:3]), face.axes[3], *turn(face.axes[4:7]), face.axes[7])
    _moved(face, origin)


class Plain(bsp30.Face):
    """A face without light samples of its own: one light all over."""

    def __init__(self, points, normal, texture, axes, level):
        super().__init__(points, normal, texture, axes, None, 0)
        self.level = level

    def light_at(self, p):
        return self.level


class Coarse(bsp30.Face):
    """Part of a face with its texture `times` as large, for the far land: a repeat of the
    texture is a triangle or two."""

    def __init__(self, face, points, times):
        super().__init__(points, face.normal, face.texture, tuple(c / times for c in face.axes), face.light, face.model)
        self.whole = face

    def light_at(self, p):
        return self.whole.light_at(p)


def box(low, high, texture, light):
    """The faces of a crate: each side has the whole texture, and none is underneath."""
    out = []
    size = [high[k] - low[k] for k in range(3)]
    for axis, side in ((0, 1), (0, -1), (1, 1), (1, -1), (2, 1)):
        u, v = ((1, 2), (0, 2), (0, 1))[axis]
        at = high[axis] if side > 0 else low[axis]
        points = []
        for a, b in ((0, 0), (1, 0), (1, 1), (0, 1)):
            p = [0.0, 0.0, 0.0]
            p[axis], p[u], p[v] = at, low[u] + a * size[u], low[v] + b * size[v]
            points.append(tuple(float(c) for c in p))
        normal = tuple(float(side) if k == axis else 0.0 for k in range(3))
        if polygons.dot(polygons.normal_of(points), normal) < 0:
            points.reverse()
        s, t = [0.0] * 4, [0.0] * 4
        s[u], s[3] = texture.width / size[u], -low[u] * texture.width / size[u]
        t[v], t[3] = -texture.height / size[v], high[v] * texture.height / size[v]
        # as the sun has them: the top the brightest
        share = 1.0 if axis == 2 else 0.8 if axis == 0 else 0.65
        out.append(Plain(points, normal, texture, tuple(s + t), tuple(c * share for c in light)))
    return out


def arrange(level, own):
    """Changes the map as its module says. Returns the numbers of the models to leave out."""
    left_out = set()
    for e in level.entities:
        if not e.get("model", "").startswith("*"):
            continue
        number, name = int(e["model"][1:]), e.get("targetname", "")
        if name in own.LEFT_OUT:
            left_out.add(number)
        step = own.MOVED.get(name)
        for f in level.faces:
            if f.model != number:
                continue
            if step:
                _moved(f, step)
            if e["classname"].startswith("func_tank") and "origin" in e:
                _turned(f, tuple(float(c) for c in e["origin"].split()), float(e.get("angle", 0)))
    textures = {t.name.lower(): t for t in level.textures}
    for low, high, name, light in getattr(own, "CRATES", ()):
        level.faces += box(low, high, textures[name], light)
    if hasattr(own, "FAR_LAND"):
        near, lowest, times = own.FAR_LAND
        level.faces[:] = [part for f in level.faces for part in (
            _by_distance(f, near, times) if min(p[2] for p in f.points) >= lowest else [f])]
    return left_out


def _by_distance(face, near, times):
    """The parts of a face outside the box `near` (x0, y0, x1, y1), with a coarse texture, and
    the one inside."""
    if face.model or face.texture.name.lower() == "sky":
        return [face]
    out, rest = [], face.points
    for normal, dist in (((1, 0, 0), near[0]), ((-1, 0, 0), -near[2]), ((0, 1, 0), near[1]), ((0, -1, 0), -near[3])):
        if not rest:
            break
        away = polygons.clip(rest, tuple(-c for c in normal), -dist)
        if away and polygons.area(away) > 1:
            out.append(Coarse(face, away, times))
            rest = polygons.clip(rest, normal, dist)
    if not out:
        return [face]
    if rest and polygons.area(rest) > 1:
        inside = bsp30.Face(rest, face.normal, face.texture, face.axes, face.light, face.model)
        out.append(inside)
    return out


def walls(own):
    """[Patch]: the module's WALLS, that nothing is drawn of: (axis, side it faces, place,
    (low, high) of each other axis)."""
    out = []
    for axis, side, place, *ranges in own.WALLS:
        u, v = ((1, 2), (0, 2), (0, 1))[axis]
        (u0, u1), (v0, v1) = ranges
        normal = tuple(float(side) if k == axis else 0.0 for k in range(3))
        for i in range(math.ceil((u1 - u0) / WALL_TILE)):
            for j in range(math.ceil((v1 - v0) / WALL_TILE)):
                a, b = u0 + i * WALL_TILE, v0 + j * WALL_TILE
                points = []
                for x, y in ((a, b), (min(a + WALL_TILE, u1), b), (min(a + WALL_TILE, u1), min(b + WALL_TILE, v1)),
                             (a, min(b + WALL_TILE, v1))):
                    p = [0.0, 0.0, 0.0]
                    p[axis], p[u], p[v] = float(place), float(x), float(y)
                    points.append(tuple(p))
                if polygons.dot(polygons.normal_of(points), normal) < 0:
                    points.reverse()
                out.append(polygons.Patch(points, []))
    return out
