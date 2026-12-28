package org.rewraithed;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;

/** The seven slots follow GLYPH.c's numbering. Shift occupies the seventh slot. */
final class GlyphWheel extends CompanionPage {
    private static final String[] NAMES = {"Force", "Stone", "Sound", "Water", "Sunlight", "Fire", "Shift"};
    private final float[] x = new float[7], y = new float[7];
    private final int[] costs = new int[7];
    private int owned, usable, energy, selected, focused = 6;

    GlyphWheel(Context context) {
        super(context, 210);
        for (int i = 0; i < 7; ++i) {
            double angle = (i + 1) * 2 * Math.PI / 7;
            x[i] = 250 + (float)Math.sin(angle) * 74;
            y[i] = 92 - (float)Math.cos(angle) * 65;
        }
    }

    void update(int[] state) {
        int mask = (state[8] >>> 18) & 127;
        if (selected == state[11] && energy == state[3] && owned == mask && usable == state[12]) {
            int i = 0;
            while (i < costs.length && costs[i] == state[13 + i]) ++i;
            if (i == costs.length) return;
        }
        if (state[11] != 0 && selected != state[11]) focused = state[11] - 1;
        selected = state[11];
        energy = state[3];
        owned = mask;
        usable = state[12];
        System.arraycopy(state, 13, costs, 0, 7);
        invalidate();
    }

    private boolean unlocked(int i) { return (owned & (1 << i)) != 0; }

    @Override void tap(float px, float py) {
        for (int i = 0; i < 7; i++) {
            if (Math.hypot(x[i] - px, y[i] - py) <= 28) {
                focused = i;
                if (selected != 0 && unlocked(i)) ThorPanel.selectGlyph(i + 1);
                invalidate();
                return;
            }
        }
    }

    @Override void drawPage(Canvas c) {
        ink.setStyle(Paint.Style.STROKE);
        ink.setStrokeWidth(1);
        ink.setColor(LINE);
        c.drawOval(176, 27, 324, 157, ink);

        for (int i = 0; i < 7; i++) {
            int tone = !unlocked(i) ? MUTED : i == 6 ? MINT : LILAC;
            ink.setStyle(Paint.Style.FILL);
            ink.setColor(DARK);
            c.drawCircle(x[i], y[i], 24, ink);
            ink.setStyle(Paint.Style.STROKE);
            ink.setColor(selected == i + 1 ? GOLD : focused == i ? PAPER : unlocked(i) ? tone : LINE);
            ink.setStrokeWidth(selected == i + 1 ? 3 : 1);
            c.drawCircle(x[i], y[i], 24, ink);
            text(c, NAMES[i], x[i], y[i] + 4, 10, tone, Typeface.DEFAULT_BOLD);
        }
        boolean known = unlocked(focused);
        String price = !known ? "Locked" : costs[focused] == 0 ? "Free" : costs[focused] + " energy";
        text(c, NAMES[focused], 250, 88, 16, PAPER, TITLE);
        text(c, price, 250, 106, 11, known ? LILAC : MUTED, Typeface.DEFAULT);
        String hint = selected == 0 ? "Glyph wheel" : !known ? "Locked glyph"
                : (usable & (1 << focused)) == 0 ? "Unavailable here"
                : energy < costs[focused] ? "Need more energy" : "Confirm to cast";
        text(c, hint, 250, 196, 12, GOLD, Typeface.DEFAULT_BOLD);
    }
}
