package org.rewraithed;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Bitmap;
import android.graphics.RectF;
import android.graphics.Paint;

/** The live map and the collection share the right side of the Thor. */
final class Atlas extends CompanionPage {
    // Indexed by the bit in Raziel.Abilities. Bit 6 is unused.
    private static final String[] POWERS = {"Phase", "Climb", "Force", "Reaver", "Swim", "Constrict",
            null, "Possession", "Force+", "Reaver+"};
    private final Journey journey;
    private static final int HEIGHT = 545;
    private final RoomMap map;
    private final ReaverView reaver;
    private final Runnable openMap, openLogs;
    private boolean showJournal;
    private final AbilityIcons icons = new AbilityIcons();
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

    Atlas(Context context, Journey journey, SoulStatus status, GlyphWheel wheel, RoomMap map,
          ReaverView reaver, Runnable openMap, Runnable openLogs) {
        super(context, HEIGHT);
        this.map = map;
        this.openMap = openMap;
        this.openLogs = openLogs;
        this.reaver = reaver;

        this.status = status;
        this.wheel = wheel;
        this.journey = journey;
    }

    @Override void tap(float x, float y) {
        if (showJournal) {
            showJournal = false;
        } else if (y >= 495) {
            if (x >= 250) {
                openLogs.run();
                return;
            }
            if (emblems[0] == null) loadEmblems();
            showJournal = true;
        } else {
            openMap.run();
            return;
        }
        invalidate();
    }

    private void drawJournal(Canvas c) {
        text(c, "Collectibles", 250, 31, 23, PAPER, TITLE);
        final float column = 500f / 3;
        text(c, "Health pieces", column / 2, 61, 16, GOLD, TITLE);
        text(c, "Glyphs", 250, 61, 16, GOLD, TITLE);
        text(c, "Eldritch", 250 + column, 61, 16, GOLD, TITLE);
        c.save();
        c.translate(column / 2 - 76, 115 - 156);
        status.drawFragments(c, journey.fragments);
        c.restore();

        int glyphs = wheel.collectibleCount();
        int glyphColumns = (glyphs + 1) / 2;
        for (int i = 0; i < glyphs; ++i) {
            int row = i / glyphColumns;
            int width = row == 0 ? glyphColumns : glyphs - glyphColumns;
            float x = 250 + (i % glyphColumns - (width - 1) / 2f) * 41;
            wheel.drawCollected(c, wheel.ringIndex(i), x, 94 + row * 42);
        }
        status.drawUpgrades(c, upgrades, 250 + column, 94);
        divider(c, 165);
        text(c, "Warp gates", 250, 195, 19, GOLD, TITLE);
        for (int i = 1; i < gateCount; ++i) {
            int columns = (i <= 8) ? Math.min(8, gateCount - 1) : gateCount - 9;
            float x = 250 + ((i - 1) % 8 - (columns - 1) / 2f) * 57;
            c.save();
            c.translate(x, i <= 8 ? 229 : 282);
            c.scale(1.45f, 1.45f);
            if ((activeGates & (1 << i)) != 0) drawGate(c, i, 0, 0);
            else shiningDot(c, 0, 0, 12);
            c.restore();
        }
        divider(c, 316);
        c.save();
        c.translate(0, 165);
        line(c, 244, 182, 244, 331, LINE);
        text(c, "Abilities", 370, 187, 18, GOLD, TITLE);
        drawAbilities(c, journey.abilities);
        text(c, "Unlocked Reavers", 120, 187, 18, GOLD, TITLE);
        reaver.drawUnlocked(c, journey.abilities);
        c.restore();
        text(c, "Tap to return", 250, 530, 16, GOLD, TITLE);
    }

    void drawAbilities(Canvas c, int abilities) {
        int remaining = abilities & Journey.POWER_MASK;
        int count = Integer.bitCount(remaining);
        if (count == 0) text(c, "None yet", 370, 262, 15, MUTED, TITLE);
        boolean compact = count > 6;
        for (int slot = 0; remaining != 0; ++slot, remaining &= remaining - 1) {
            int bit = Integer.numberOfTrailingZeros(remaining);
            int row = slot / 3;
            int columns = Math.min(3, count - row * 3);
            float x = 370 + (slot % 3 - (columns - 1) / 2f) * 83;
            float y = compact ? 208 + row * 48 : 224 + row * 72;
            icons.draw(c, bit, x, y, compact ? .78f : 1f);
            text(c, POWERS[bit], x, y + (compact ? 25 : 32), 14, MINT, TITLE);
        }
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

    private void button(Canvas c, float x, String title) {
        ink.setStyle(Paint.Style.FILL);
        ink.setColor(0xb5101717);
        c.drawRoundRect(x - 119, 501, x + 119, 544, 4, 4, ink);
        ink.setStyle(Paint.Style.STROKE);
        ink.setStrokeWidth(1);
        ink.setColor(LINE);
        c.drawRoundRect(x - 119, 501, x + 119, 544, 4, 4, ink);
        text(c, title, x, 529, 19, GOLD, TITLE);
    }

    @Override void drawPage(Canvas c) {
        divider(c, 2);
        if (showJournal) {
            drawJournal(c);
            return;
        }
        map.drawPreview(c, 5, 495);
        line(c, 5, 5, 495, 5, LINE);
        line(c, 5, 5, 5, 495, LINE);
        line(c, 495, 5, 495, 495, LINE);
        divider(c, 495);
        button(c, 125, "Collectibles");
        button(c, 375, "Logs");
    }
}
