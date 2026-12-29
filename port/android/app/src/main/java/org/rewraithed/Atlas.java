package org.rewraithed;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Bitmap;
import android.graphics.RectF;
import android.graphics.Paint;
import android.view.View;
import android.graphics.Typeface;
import java.util.ArrayList;

/** A schematic route, with actual room transitions in the order they were observed. */
final class Atlas extends CompanionPage {
    private static final String[] POWERS = {"Phase", "Climb", "Force", "Reaver", "Swim", "Constrict"};
    private final Journey journey;
    static final int HEIGHT = 150;
    private final RoomMap map;
    private boolean routeVisible;
    private final Runnable openMap;
    private int back;
    private boolean showGates, showJournal;
    private final AbilityIcons icons = new AbilityIcons();
    private int page, pages;
    private static final int ROWS = 3;
    // Same order as port_warp_rooms, including the two optional Lost Levels.
    // Slot zero is the starting room. Skip it in the UI while retaining game indices.
    private static final String[] GATES = {"under3", "clfpil3", "huba8", "out10", "city6",
            "cathy58", "cathy62", "stone15", "add6", "aluka43", "fill3", "hubb4",
            "oracle1", "chrono17", "undrct23", "retreat9"};

    private final View gauges;
    private final SoulStatus status;

    private final GlyphWheel wheel;
    private int gateCount = 14, activeGates, upgrades;
    private static native boolean readEmblems(int[] pixels);
    private final Bitmap[] emblems = new Bitmap[14];
    private final RectF bounds = new RectF();

    private void loadEmblems() {
        int[] pixels = new int[emblems.length * 128 * 128];
        if (!readEmblems(pixels)) return;
        for (int i = 0; i < emblems.length; ++i)
            emblems[i] = Bitmap.createBitmap(pixels, i * 128 * 128, 128, 128, 128, Bitmap.Config.ARGB_8888);
    }

    void collectibles(int count, int mask, int energy) {
        if (count < 1 || (gateCount == count && activeGates == mask && upgrades == energy)) return;
        upgrades = energy;
        gateCount = count;
        activeGates = mask;
        invalidate();
    }

    private void drawGate(Canvas c, int gate, float x, float y) {
        if (gate < emblems.length && emblems[gate] != null) {
            bounds.set(x - 15, y - 15, x + 15, y + 15);
            ink.setFilterBitmap(true);
            c.drawBitmap(emblems[gate], null, bounds, ink);
            return;
        }
        // Fallback for non-retail gates and discs without the retail texture sheet.
        c.save();
        c.translate(x, y);
        ink.setStyle(Paint.Style.FILL);
        ink.setColor(0xff10403d);
        c.drawOval(-8, -11, 8, 11, ink);
        ink.setStyle(Paint.Style.STROKE);
        ink.setStrokeWidth(1.4f);
        ink.setColor(GOLD);
        c.drawArc(-10, -13, 10, 13, 135, 270, false, ink);
        c.drawLine(-10, 10, 10, 10, ink);
        c.drawLine(-12, 13, 12, 13, ink);
        ink.setColor(MINT);
        c.drawArc(-6, -9, 6, 8, 55, 294, false, ink);
        c.drawArc(-3, -6, 3, 5, 230, 290, false, ink);
        c.restore();
    }

    Atlas(Context context, Journey journey, View gauges, SoulStatus status, GlyphWheel wheel, RoomMap map, Runnable openMap) {
        super(context, HEIGHT);
        this.map = map;
        this.openMap = openMap;
        this.gauges = gauges;
        this.status = status;
        this.wheel = wheel;
        this.journey = journey;
    }

    @Override void tap(float x, float y) {
        if (journey.route.isEmpty()) return;
        if (showJournal) showJournal = false;
        else if (showGates) showGates = false;
        else if (!routeVisible && y >= 35) { openMap.run(); return; }
        else if (y < 35 && x > 375) showGates = true;
        else if (y < 35 && x >= 125) {
            routeVisible = !routeVisible;
            back = 0;
        } else if (routeVisible && y >= 35 && y < 97) {
            int steps = Math.round((250 - x) / 96);
            back = Math.max(0, Math.min(journey.route.size() - 1, back + steps));
        } else {
            if (emblems[0] == null) loadEmblems();
            showJournal = true;
            page = 0;
        }
        boolean expanded = showGates || showJournal;
        gauges.setVisibility(expanded ? GONE : VISIBLE);
        int height = expanded ? 326 : HEIGHT;
        ((android.widget.LinearLayout.LayoutParams)getLayoutParams()).weight = height;
        resizePage(height);
        invalidate();
    }

    @Override void swipe(int direction) {
        if (!showJournal) return;
        page = Math.max(0, Math.min(pages - 1, page + direction));
        invalidate();
    }

    private static String names(int bits, String[] labels) {
        StringBuilder found = new StringBuilder();
        for (int i = 0; i < labels.length; ++i) {
            if ((bits & (1 << i)) == 0) continue;
            if (found.length() != 0) found.append(", ");
            found.append(labels[i]);
        }
        return found.toString();
    }

    private void drawJournal(Canvas c) {
        text(c, "Collectibles", 250, 23, 17, PAPER, TITLE);
        ArrayList<String[]> rows = new ArrayList<>();
        for (Journey.Room room : journey.rooms.values()) {
            if (room.finds() == 0) continue;
            String place = room.region + "  \u00b7  " + room.name;
            if (room.fragments != 0) rows.add(new String[]{place, count(room.fragments, "health fragment")});
            if (room.glyphs != 0) rows.add(new String[]{place, "Glyph   " + names(room.glyphs, GlyphWheel.NAMES)});
            if (room.powers != 0) rows.add(new String[]{place, names(room.powers, POWERS)});
            if (room.energy != 0) rows.add(new String[]{place, count(room.energy, "energy upgrade")});
        }
        final float column = 500f / 3;
        text(c, "Health pieces", column / 2, 46, 13, GOLD, TITLE);
        text(c, "Glyphs", 250, 46, 13, GOLD, TITLE);
        text(c, "Energy upgrades", 250 + column, 46, 13, GOLD, TITLE);
        c.save();
        c.translate(column / 2, 76);
        c.translate(-76, -156);
        status.drawFragments(c, journey.fragments);
        c.restore();
        int glyphs = wheel.collectibleCount();
        for (int i = 0; i < glyphs; ++i)
            wheel.drawCollected(c, wheel.ringIndex(i), 250 + (i - (glyphs - 1) / 2f) * 150 / glyphs, 76);
        status.drawUpgrades(c, upgrades, 250 + column);

        divider(c, 107);
        text(c, "Warp gates", 250, 125, 14, GOLD, TITLE);
        for (int i = 1; i < gateCount; ++i) {
            float x = 20 + (i - .5f) * 460 / (gateCount - 1);
            if ((activeGates & (1 << i)) != 0) drawGate(c, i, x, 146);
            else shiningDot(c, x, 146, 12);
        }
        divider(c, 168);
        line(c, 244, 182, 244, 292, LINE);
        text(c, "Abilities", 370, 187, 14, GOLD, TITLE);
        for (int i = 0; i < POWERS.length; ++i) {
            int x = 287 + (i % 3) * 83, y = 211 + (i / 3) * 52;
            boolean unlocked = (journey.abilities & (1 << i)) != 0;
            icons.draw(c, i, x, y, unlocked);
            text(c, POWERS[i], x, y + 28, 12, unlocked ? MINT : MUTED, TITLE);
        }
        text(c, "Discoveries", 120, 187, 14, GOLD, TITLE);
        pages = Math.max(1, (rows.size() + ROWS - 1) / ROWS);
        page = Math.min(page, pages - 1);
        if (rows.isEmpty()) {
            text(c, "No finds recorded yet", 120, 232, 14, PAPER, TITLE);
            text(c, "Explore to reveal locations", 120, 254, 12, MUTED, Typeface.DEFAULT);
        }
        for (int i = 0; i < ROWS && page * ROWS + i < rows.size(); ++i) {
            String[] row = rows.get(page * ROWS + i);
            ink.setTextSize(12);
            ink.setTypeface(TITLE);
            float longest = Math.max(ink.measureText(row[0]), ink.measureText(row[1]));
            if (longest > 220) ink.setTextSize(12 * 220 / longest);
            ink.setColor(PAPER);
            c.drawText(row[0], 120, 206 + i * 36, ink);
            ink.setColor(MINT);
            c.drawText(row[1], 120, 220 + i * 36, ink);
        }
        String hint = pages > 1 ? "Swipe   " + (page + 1) + " / " + pages + "     \u00b7     " : "";
        text(c, hint + "Tap to return", 250, 316, 12, GOLD, TITLE);
    }

    private void drawGates(Canvas c) {
        text(c, "Warp gates", 250, 16, 15, PAPER, TITLE);
        text(c, "DISCOVERED GATES", 250, 30, 10, MINT, Typeface.DEFAULT_BOLD);
        int index = 0;
        for (int i = 1; i < gateCount; ++i) {
            boolean active = (activeGates & (1 << i)) != 0;
            boolean seen = false;
            for (Journey.Room room : journey.rooms.values())
                if (room.name.equalsIgnoreCase(GATES[i])) seen = true;
            if (!active && !seen) continue;
            int x = index < 8 ? 129 : 371;
            text(c, GATES[i] + (active ? "   \u00b7   Active" : "   \u00b7   Seen"),
                    x, 47 + 16 * (index % 8), 12, active ? GOLD : MUTED, Typeface.MONOSPACE);
            index++;
        }
        if (index == 0) text(c, "No warp rooms visited yet", 250, 92, 15, MUTED, Typeface.DEFAULT);
        text(c, "Tap to return", 250, 190, 11, MINT, Typeface.DEFAULT);
    }

    private static String count(int n, String noun) {
        return n + " " + noun + (n == 1 ? "" : "s");
    }

    private void divider(Canvas c, float y) {
        for (int side : new int[]{1, -1}) {
            c.save();
            c.scale(side, 1, 250, y);
            line(c, 3, y, 186, y, LINE);
            line(c, 167, y + 3, 208, y, GOLD);
            line(c, 208, y, 232, y, LINE);
            c.rotate(45, 196, y);
            ink.setColor(GOLD);
            c.drawRect(194, y - 2, 198, y + 2, ink);
            c.restore();
        }
    }

    @Override void drawPage(Canvas c) {
        divider(c, 2);
        if (journey.route.isEmpty()) {
            text(c, "Waiting for a room", 250, 90, 16, MUTED, TITLE);
            return;
        }
        if (showJournal) {
            drawJournal(c);
            return;
        }
        if (showGates) {
            c.save();
            c.translate(0, 68);
            drawGates(c);
            c.restore();
            return;
        }
        int last = journey.route.size() - 1;
        back = Math.min(back, last);
        int focus = last - back;
        Journey.Room room = journey.route.get(focus);
        int gates = Integer.bitCount(activeGates >>> 1), finds = 0;
        text(c, "Collectibles  \u203a", 68, 23, 14, GOLD, TITLE);
        text(c, count(gates, "gate") + "  \u203a", 440, 23, 14, GOLD, TITLE);
        if (!routeVisible) {
            text(c, room.region + "  \u203a", 250, 24, 17, PAPER, TITLE);
            map.drawPreview(c, 35, HEIGHT - 4);
            line(c, 5, 35, 495, 35, LINE);
            divider(c, HEIGHT - 4);
            return;
        }
        text(c, "\u2039  Live map", 250, 23, 14, MINT, TITLE);
        c.save();
        c.translate(0, 18);
        for (Journey.Room r : journey.rooms.values()) {
            if (r.region.equals(room.region)) finds += r.finds();
        }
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
            text(c, r.name, x, 82, r.name.length() > 10 ? 10 : 12, tone, TITLE);
        }
        text(c, count(journey.rooms.size(), "room"), 72, 101, 12, GOLD, TITLE);
        text(c, count(finds, "regional find"), 250, 101, 12, PAPER, Typeface.DEFAULT);
        text(c, room.finds() + " here", 436, 101, 12, MUTED, TITLE);
        c.restore();
        divider(c, HEIGHT - 4);

    }
}
