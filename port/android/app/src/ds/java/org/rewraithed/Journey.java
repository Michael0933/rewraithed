package org.rewraithed;

import android.content.Context;
import android.content.SharedPreferences;
import android.util.Log;
import org.json.JSONArray;
import org.json.JSONException;

import java.util.ArrayList;
import java.util.LinkedHashMap;

/** Live inventory comes from Raziel. The journal only supplies observed locations. */
final class Journey {
    // Raziel.Abilities bits 0–5, plus Uncut's possession and two amplifications.
    // Bit 6, elemental Reavers and glyphs are not individual powers here.
    static final int POWER_MASK = 0x3f | 0x80 | 0x100 | 0x200;
    static final class Room {
        final String name, region;
        int gate, fragments, glyphs, powers, energy;

        Room(String location) {
            int split = location.indexOf('\n');
            name = location.substring(0, split);
            region = location.substring(split + 1);
        }

        int finds() {
            return fragments + Integer.bitCount(glyphs) + Integer.bitCount(powers) + energy;
        }
    }

    final LinkedHashMap<String, Room> rooms = new LinkedHashMap<>();
    final ArrayList<Room> route = new ArrayList<>();
    int abilities, fragments, glyphs, capacity;
    private SharedPreferences store;
    private String key;
    private int loadGeneration = -1, saveGeneration;

    void attach(Context context) {
        store = context.getSharedPreferences("thor_journal_v1", Context.MODE_PRIVATE);
    }

    private void restore(String suffix) {
        if (key == null) return;
        try {
            JSONArray entries = new JSONArray(store.getString(key + suffix, "[]"));
            for (int i = 0; i < entries.length(); ++i) {
                JSONArray row = entries.getJSONArray(i);
                String location = row.getString(0);
                if (location.indexOf('\n') < 1) continue;
                Room r = rooms.computeIfAbsent(location, Room::new);
                r.gate = Math.max(r.gate, row.getInt(1));
                if (row.length() == 2) continue;
                r.fragments = row.getInt(2);
                r.glyphs = row.getInt(3);
                r.powers = row.getInt(4);
                r.energy = row.getInt(5);
            }
        } catch (JSONException e) {
            Log.w("ThorJournal", "Unreadable discovery journal", e);
        }
    }

    // Remember visits immediately. Only carry pickups and activated gates forward
    // with an actual save snapshot, so reloading cannot double-count them.
    private void persist(boolean snapshot) {
        if (key == null) return;
        JSONArray rows = new JSONArray();
        for (String location : rooms.keySet()) {
            Room r = rooms.get(location);
            if (snapshot) {
                rows.put(new JSONArray().put(location).put(r.gate).put(r.fragments)
                        .put(r.glyphs).put(r.powers).put(r.energy));
            } else {
                rows.put(new JSONArray().put(location).put(Math.min(1, r.gate)));
            }
        }
        store.edit().putString(snapshot ? key : key + ".visits", rows.toString()).apply();
    }

    boolean record(int[] s, String location) {
        boolean loading = loadGeneration != s[23];
        boolean saving = saveGeneration != s[24];
        if (loading || saving) {
            loadGeneration = s[23];
            saveGeneration = s[24];
            long id = ((long)s[22] << 32) | (s[21] & 0xffffffffL);
            key = id == 0 ? null : Long.toHexString(id);
            if (loading) {
                abilities = 0;
                rooms.clear();
                route.clear();
                restore("");
                restore(".visits");
            } else {
                persist(true);
            }
        }
        if (s[0] == 0 || s[9] == -1 || location.indexOf('\n') < 1) return loading;
        boolean discovered = !rooms.containsKey(location);
        Room room = rooms.computeIfAbsent(location, Room::new);
        boolean moved = route.isEmpty() || route.get(route.size() - 1) != room;
        if (!route.isEmpty()) {
            room.fragments += Math.max(0, s[5] - fragments);
            int learned = s[6] & ~glyphs;
            room.glyphs |= learned;
            room.powers |= s[8] & ~abilities & POWER_MASK;
            // Glyphs themselves add capacity. Only standalone increases are upgrades.
            if (learned == 0 && s[4] > capacity) room.energy++;
        }
        if (moved) {
            if (route.size() == 128) route.remove(0);
            route.add(room);
        }
        boolean newGate = room.gate < s[10];
        boolean changed = moved || newGate || abilities != s[8] || capacity != s[4]
                || fragments != s[5] || glyphs != s[6];
        fragments = s[5];
        glyphs = s[6];
        capacity = s[4];
        abilities = s[8];
        room.gate = Math.max(room.gate, s[10]);
        if (discovered || newGate) persist(false);
        return changed;
    }
}
