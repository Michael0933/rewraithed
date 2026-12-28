package org.rewraithed;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Typeface;

/** A schematic route, with actual room transitions in the order they were observed. */
final class Atlas extends CompanionPage {
    private static final String[] POWERS = {"Phase", "Climb", "Force", "Reaver", "Swim", "Constrict"};
    private final Journey journey;
    private int back;
    private boolean showGates;

    Atlas(Context context, Journey journey) {
        super(context, 170);
        this.journey = journey;
    }

    @Override void tap(float x, float y) {
        if (journey.route.isEmpty()) return;
        if (showGates || (y < 38 && x > 385)) showGates = !showGates;
        else if (y < 38) back = 0;
        else if (y < 93) {
            int steps = Math.round((250 - x) / 96);
            back = Math.max(0, Math.min(journey.route.size() - 1, back + steps));
        }
        invalidate();
    }

    private void drawGates(Canvas c) {
        text(c, "Warp gates", 250, 16, 15, PAPER, TITLE);
        text(c, "VISITED THIS SESSION", 250, 30, 10, MINT, Typeface.DEFAULT_BOLD);
        int index = 0;
        for (Journey.Room room : journey.rooms.values()) {
            if (room.gate == 0) continue;
            int x = index < 7 ? 129 : 371;
            text(c, room.name + (room.gate == 2 ? "   ·   Active" : "   ·   Seen"),
                    x, 47 + 16 * (index % 7), 12, room.gate == 2 ? GOLD : MUTED, Typeface.MONOSPACE);
            index++;
        }
        if (index == 0) text(c, "No warp rooms visited yet", 250, 92, 15, MUTED, Typeface.DEFAULT);
        text(c, "Tap to return to the route", 250, 165, 11, MINT, Typeface.DEFAULT);
    }

    private static String count(int n, String noun) {
        return n + " " + noun + (n == 1 ? "" : "s");
    }

    @Override void drawPage(Canvas c) {
        line(c, 8, 1, 492, 1, LINE);
        if (journey.route.isEmpty()) {
            text(c, "Waiting for a room", 250, 90, 16, MUTED, TITLE);
            return;
        }
        if (showGates) {
            drawGates(c);
            return;
        }
        int last = journey.route.size() - 1;
        back = Math.min(back, last);
        int focus = last - back;
        Journey.Room room = journey.route.get(focus);
        int gates = 0, finds = 0;
        for (Journey.Room r : journey.rooms.values()) {
            if (r.gate != 0) gates++;
            if (r.region.equals(room.region)) finds += r.fragments + Integer.bitCount(r.glyphs);
        }
        text(c, room.region, 250, 22, 18, PAPER, TITLE);
        text(c, back == 0 ? "CURRENT ROOM" : "TAP TO RETURN", 250, 36, 10, MINT, Typeface.DEFAULT_BOLD);
        text(c, count(journey.rooms.size(), "room"), 57, 27, 13, MUTED, Typeface.DEFAULT);
        text(c, count(gates, "gate") + "  ›", 443, 27, 14, GOLD, Typeface.DEFAULT_BOLD);
        for (int i = -2; i <= 2; i++) {
            int index = focus + i;
            float x = 250 + i * 96;
            if (index < 0 || index > last) {
                text(c, "·", x, 64, 23, LINE, TITLE);
                continue;
            }
            Journey.Room r = journey.route.get(index);
            if (i < 2 && index < last) line(c, x + 13, 58, x + 83, 58, LINE);
            int tone = index == last ? MINT : r.gate != 0 ? GOLD : MUTED;
            ink.setColor(tone);
            c.save();
            c.rotate(45, x, 58);
            c.drawRect(x - 6, 52, x + 6, 64, ink);
            c.restore();
            if (i == 0) {
                ink.setStyle(android.graphics.Paint.Style.STROKE);
                ink.setStrokeWidth(1);
                c.drawCircle(x, 58, 13, ink);
            }
            text(c, r.name, x, 85, r.name.length() > 10 ? 10 : 13, tone, Typeface.MONOSPACE);
        }
        String gate = room.gate == 2 ? "Active gate" : room.gate == 1 ? "Warp gate" : "Session";
        text(c, gate + "    ·    " + count(finds, "regional pickup") + "    ·    "
                + count(room.fragments, "fragment") + " here", 250, 106, 12, PAPER, Typeface.DEFAULT);
        line(c, 12, 117, 488, 117, LINE);
        text(c, "ABILITIES    " + Integer.bitCount(journey.abilities & 63) + " / 6",
                250, 133, 11, GOLD, Typeface.DEFAULT_BOLD);
        for (int i = 0; i < POWERS.length; ++i) {
            int x = 45 + i * 82;
            boolean unlocked = (journey.abilities & (1 << i)) != 0;
            text(c, POWERS[i], x, 154, 12, unlocked ? MINT : MUTED, Typeface.DEFAULT_BOLD);
            line(c, x - 27, 163, x + 27, 163, unlocked ? MINT : LINE);
        }
    }
}
