package org.rewraithed;

import java.util.ArrayList;
import java.util.LinkedHashMap;

/** Observations for this play session only. Loading another game starts a new route. */
final class Journey {
    static final class Room {
        final String name, region;
        int gate, fragments, glyphs;

        Room(String location) {
            int split = location.indexOf('\n');
            name = location.substring(0, split);
            region = location.substring(split + 1);
        }
    }

    final LinkedHashMap<String, Room> rooms = new LinkedHashMap<>();
    final ArrayList<Room> route = new ArrayList<>();
    int abilities;
    private int fragments, glyphs;

    boolean record(int[] s, String location) {
        if (s[0] == 0) {
            if (route.isEmpty()) return false;
            rooms.clear();
            route.clear();
            return true;
        }
        if (s[9] == -1 || location.indexOf('\n') < 1) return false;
        Room room = rooms.computeIfAbsent(location, Room::new);
        boolean moved = route.isEmpty() || route.get(route.size() - 1) != room;
        if (!route.isEmpty()) {
            room.fragments += Math.max(0, s[5] - fragments);
            room.glyphs |= s[6] & ~glyphs;
        }
        if (moved) {
            if (route.size() == 128) route.remove(0);
            route.add(room);
        }
        boolean changed = moved || room.gate < s[10] || abilities != s[8]
                || fragments != s[5] || glyphs != s[6];
        fragments = s[5];
        glyphs = s[6];
        abilities = s[8];
        room.gate = Math.max(room.gate, s[10]);
        return changed;
    }
}
