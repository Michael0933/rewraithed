"""The shape of a map in Soul Reaver's spectral realm, which a GoldSrc map does not have:
its walls, arches and roofs lean and twist, about as far as in the game's own towns.

How far a point moves depends on the place alone, so what touches, in one room or two,
still does. Nothing moves at the floors one can stand on nor at the doorways between
rooms, and little near them: Raziel, the objects and the ways through stay as they are.
"""

import math

import polygons

LEAN, RISE = 46.0, 18.0     # the most it moves sideways and up or down, in map units
GROWS = 170.0               # how far from the floor it moves that much
DOOR_GROWS = 110.0          # and from a doorway
STAND_WIDTH = 48            # floors: this wide


def _distance(p, points, normal):
    """From a point to a convex polygon."""
    off = polygons.dot(normal, p) - polygons.dot(normal, points[0])
    foot = [p[k] - normal[k] * off for k in range(3)]
    inside, best = True, 1.0e9
    for a, b in zip(points, points[1:] + points[:1]):
        e = [b[k] - a[k] for k in range(3)]
        to = [foot[k] - a[k] for k in range(3)]
        cross = (e[1] * to[2] - e[2] * to[1], e[2] * to[0] - e[0] * to[2], e[0] * to[1] - e[1] * to[0])
        if polygons.dot(cross, normal) < 0:
            inside = False
        t = min(max(polygons.dot(to, e) / max(polygons.dot(e, e), 1.0e-9), 0.0), 1.0)
        best = min(best, math.dist(p, [a[k] + e[k] * t for k in range(3)]))
    return abs(off) if inside else best


class Fixed:
    """Polygons that stay in place, and how near one is."""

    def __init__(self, polys, reach):
        self.reach = reach
        self.polys = [(pts, n, [min(p[k] for p in pts) - reach for k in range(3)],
                       [max(p[k] for p in pts) + reach for k in range(3)]) for pts, n in polys]

    def share(self, p):
        """0 on one of them, 1 out of reach, smooth between."""
        near = self.reach
        for points, normal, low, high in self.polys:
            if all(low[k] < p[k] < high[k] for k in range(3)):
                near = min(near, _distance(p, points, normal))
        t = near / self.reach
        return t * t * (3 - 2 * t)


class Shape:
    def __init__(self, level, not_drawn, stand_high, doorways):
        """`stand_high`: higher ones are roofs. `doorways`: their four corners, in the map."""
        floors = []
        for f in level.faces:
            if f.normal[2] < 0.7 or f.texture.name.lower() in not_drawn:
                continue
            if max(p[2] for p in f.points) > stand_high or min(
                    max(p[k] for p in f.points) - min(p[k] for p in f.points) for k in (0, 1)) < STAND_WIDTH:
                continue
            floors.append((f.points, f.normal))
        self.floors = Fixed(floors, GROWS)
        quads = []
        for points in doorways:
            axis = 0 if points[0][0] == points[2][0] else 1
            normal = [0.0, 0.0, 0.0]
            normal[axis] = 1.0
            if polygons.dot(polygons.normal_of(points), normal) < 0:
                points = points[::-1]
            quads.append((points, normal))
        self.doors = Fixed(quads, DOOR_GROWS)

    def moved(self, p):
        """Where a point of the map is in the spectral realm."""
        share = self.floors.share(p)
        if share:
            share *= self.doors.share(p)
        if not share:
            return tuple(p)
        x, y, z = p
        dx = math.sin(y / 97.0 + z / 140.0) * 0.6 + math.sin(x / 211.0 - y / 173.0 + 1.3) * 0.4
        dy = math.sin(x / 103.0 - z / 150.0 + 2.1) * 0.6 + math.sin(y / 197.0 + x / 181.0) * 0.4
        dz = math.sin(x / 83.0 + y / 91.0)
        return x + LEAN * share * dx, y + LEAN * share * dy, z + RISE * share * dz
