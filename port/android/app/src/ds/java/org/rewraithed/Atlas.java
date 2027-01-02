package org.rewraithed;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.RectF;
import android.graphics.Paint;

/** The live map and the collection share the right side of the Thor. */
final class Atlas extends CompanionPage {
    // Indexed by the bit in Raziel.Abilities. Bit 6 is unused.
    private static final String[] POWERS = {"Phase", "Climb", "Force", "Reaver", "Swim", "Constrict",
            null, "Possession", "Force+", "Reaver+"};
    private final Journey journey;
    private static final int HEIGHT = 500;
    private final RoomMap map;
    private final ReaverView reaver;
    private final Runnable openMap;
    private boolean showJournal;
    private final AbilityIcons icons = new AbilityIcons();
    private final SoulStatus status;

    private final GlyphWheel wheel;
    private int gateCount = 14, activeGates, upgrades;
    private static native boolean readEmblems(int[] pixels);
    private final Bitmap[] emblems = new Bitmap[16];
    private final RectF bounds = new RectF();

    void ensureEmblems() {
        if (emblems[1] != null) return;
        int[] pixels = new int[emblems.length * 128 * 128];
        if (!readEmblems(pixels)) return;
        for (int i = 1; i < emblems.length; ++i) {
            int start = i * 128 * 128;
            for (int j = start; j < start + 128 * 128; ++j) {
                if (pixels[j] == 0) continue;
                emblems[i] = Bitmap.createBitmap(pixels, start, 128, 128, 128, Bitmap.Config.ARGB_8888);
                break;
            }
        }
    }

    void collectibles(int count, int mask, int energy) {
        if (count < 1 || (gateCount == count && activeGates == mask && upgrades == energy)) return;
        upgrades = energy;
        gateCount = count;
        activeGates = mask;
        invalidate();
    }

    void drawGate(Canvas c, int gate, float x, float y) {
        if (gate >= 0 && gate < emblems.length && emblems[gate] != null) {
            bounds.set(x - 15, y - 15, x + 15, y + 15);
            ink.setAlpha(255);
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
          ReaverView reaver, Runnable openMap) {
        super(context, HEIGHT);
        this.map = map;
        this.openMap = openMap;
        this.reaver = reaver;

        this.status = status;
        this.wheel = wheel;
        this.journey = journey;
        emblems[0] = BitmapFactory.decodeResource(context.getResources(), R.drawable.underworld_emblem);
    }

    void showJournal(boolean show) {
        if (show) ensureEmblems();
        showJournal = show;
        invalidate();
    }

    @Override void tap(float x, float y) {
        if (!showJournal) openMap.run();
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
            wheel.drawCollected(c, wheel.glyphAt(i), x, 94 + row * 42);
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
    }

    void drawAbilities(Canvas c, int abilities) {
        if ((abilities & Journey.POWER_MASK) == 0) text(c, "None yet", 370, 262, 15, MUTED, TITLE);
        for (int bit = 0; bit < POWERS.length; ++bit) {
            if (POWERS[bit] == null || (abilities & (1 << bit)) == 0) continue;
            // Skip the reserved bit even when all other powers are unlocked.
            int slot = bit < 6 ? bit : bit - 1;
            float x = 287 + (slot % 3) * 83, y = 208 + (slot / 3) * 48;
            icons.draw(c, bit, x, y, .78f);
            text(c, POWERS[bit], x, y + 25, 14, MINT, TITLE);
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
    }
}
