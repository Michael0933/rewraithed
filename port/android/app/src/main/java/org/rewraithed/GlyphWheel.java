package org.rewraithed;

import android.animation.ValueAnimator;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.RectF;
import android.view.animation.DecelerateInterpolator;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;

/** The seven slots follow GLYPH.c's numbering. Shift occupies the seventh slot. */
final class GlyphWheel extends CompanionPage {
    static final String[] NAMES = {"Force", "Stone", "Sound", "Water", "Fire", "Sunlight", "Shift"};
    private final float[] x = new float[7], y = new float[7];
    private final int[] costs = new int[7];
    private int owned, usable, energy, selected, focused = 6;

    private static native boolean readIcons(int[] pixels);
    private final int[] pixels = new int[8 * 48 * 48];
    private final Bitmap[] icons = new Bitmap[7];
    private final RectF bounds = new RectF();
    private final float[] radius = new float[7];
    private final ValueAnimator swing = new ValueAnimator();
    private float rotation = 6;

    private final SoulStatus status;
    GlyphWheel(Context context, SoulStatus status) {
        super(context, 210);
        this.status = status;
        ink.setFilterBitmap(true);
        swing.setInterpolator(new DecelerateInterpolator(1.5f));
        swing.addUpdateListener(animation -> {
            rotation = (float)animation.getAnimatedValue();
            invalidate();
        });
    }

    private void focus(int slot) {
        focus(slot, 0);
    }

    private void focus(int slot, int direction) {
        if (focused == slot) return;
        focused = slot;
        float delta = slot - rotation;
        while (delta > 3.5f) delta -= 7;
        while (delta < -3.5f) delta += 7;
        // Preserve the swipe direction even if the nearest owned slot is over half a turn away.
        if (direction > 0 && delta > 0) delta -= 7;
        if (direction < 0 && delta < 0) delta += 7;
        swing.cancel();
        swing.setFloatValues(rotation, rotation + delta);
        swing.setDuration(190 + (long)(Math.abs(delta) * 55));
        swing.start();
    }

    @Override protected void onDetachedFromWindow() {
        swing.cancel();
        super.onDetachedFromWindow();
    }

    void update(int[] state) {
        if (icons[0] == null && state[0] != 0 && readIcons(pixels)) {
            for (int i = 0; i < 7; ++i)
                icons[i] = Bitmap.createBitmap(pixels, i * 48 * 48, 48, 48, 48, Bitmap.Config.ARGB_8888);
            status.setManaIcon(Bitmap.createBitmap(pixels, 7 * 48 * 48, 48, 48, 48, Bitmap.Config.ARGB_8888));
            invalidate();
        }
        int mask = state[0] == 0 ? 0 : (state[8] >>> 18) & 127;
        if (selected == state[11] && energy == state[3] && owned == mask && usable == state[12]) {
            int i = 0;
            while (i < costs.length && costs[i] == state[13 + i]) ++i;
            if (i == costs.length) return;
        }
        if (mask != owned && (mask & (1 << focused)) == 0) {
            swing.cancel();
            focused = (mask & 64) != 0 || mask == 0 ? 6 : Integer.numberOfTrailingZeros(mask);
            rotation = focused;
        }
        if (state[11] != 0 && selected != state[11] && (mask & (1 << (state[11] - 1))) != 0)
            focus(state[11] - 1);
        selected = state[11];
        energy = state[3];
        owned = mask;
        usable = state[12];
        System.arraycopy(state, 13, costs, 0, 7);
        invalidate();
    }

    private boolean unlocked(int i) { return (owned & (1 << i)) != 0; }

    private void choose(int slot, int direction) {
        focus(slot, direction);
        if (selected != 0 && unlocked(slot)) ThorPanel.selectGlyph(slot + 1);
    }

    @Override void swipe(int direction) {
        if (Integer.bitCount(owned) < 2) return;
        for (int step = 1; step < 7; ++step) {
            int slot = (focused - step * direction + 7) % 7;
            if (unlocked(slot)) {
                choose(slot, direction);
                return;
            }
        }
    }

    @Override void tap(float px, float py) {
        if (Math.hypot(px - 76, py - 90) <= 57) {
            if ((usable & 64) != 0) cast(6);
            else status.showBlockedShift();
            return;
        }
        int nearest = -1;
        double best = 30;
        for (int i = 0; i < 7; i++) {
            double distance = Math.hypot(x[i] - px, y[i] - py);
            if (distance < best) {
                best = distance;
                nearest = i;
            }
        }
        if (nearest < 0 && Math.hypot(px - 250, py - 90) < 33) nearest = focused;
        if (nearest < 0) return;
        cast(nearest);
    }

    private void cast(int nearest) {
        if (!unlocked(nearest)) return;
        focus(nearest);
        if (energy < costs[nearest]) return;
        if ((usable & (1 << nearest)) != 0) ThorPanel.selectGlyph(-nearest - 1);
    }

    void drawCollected(Canvas c, int slot, float x, float y) {
        if (!unlocked(slot) || icons[slot] == null) {
            shiningDot(c, x, y, 13);
            return;
        }
        bounds.set(x - 18, y - 18, x + 18, y + 18);
        c.drawBitmap(icons[slot], null, bounds, ink);
    }

    @Override void drawPage(Canvas c) {
        ink.setStyle(Paint.Style.STROKE);
        ink.setStrokeWidth(1);
        ink.setColor(LINE);
        c.drawOval(175, 31, 325, 149, ink);
        c.drawOval(180, 35, 320, 145, ink);
        for (int i = 0; i < 7; i++) {
            double angle = (i - rotation) * 2 * Math.PI / 7;
            float depth = (float)Math.cos(angle);
            // As in GlyphDrawMenu, the next numbered glyph is to the left.
            x[i] = 250 - (float)Math.sin(angle) * 75;
            y[i] = 90 + depth * 59;
            radius[i] = 21 + 5 * depth;
        }
        for (int i = 0; i < 7; i++) {
            float r = radius[i];
            if (!unlocked(i)) {
                shiningDot(c, x[i], y[i], r * .67f);
                continue;
            }
            ink.setStyle(Paint.Style.FILL);
            ink.setColor(0xff120d09);
            c.drawCircle(x[i], y[i], r + 3, ink);
            ink.setStyle(Paint.Style.STROKE);
            ink.setStrokeWidth(1.6f);
            ink.setColor(i == focused ? GOLD : LINE);
            c.drawArc(x[i]-r-2, y[i]-r-2, x[i]+r+2, y[i]+r+2, 145, 190, false, ink);
            ink.setStyle(Paint.Style.FILL);
            ink.setColor(i == focused ? 0xff244039 : DARK);
            c.drawCircle(x[i], y[i], r, ink);
            ink.setStyle(Paint.Style.STROKE);
            ink.setColor(selected == i + 1 ? GOLD : focused == i ? PAPER : MINT);
            ink.setStrokeWidth(i == focused ? 1.6f : 1);
            c.drawCircle(x[i], y[i], r, ink);
            if (icons[i] != null) {
                r *= .88f;
                bounds.set(x[i] - r, y[i] - r, x[i] + r, y[i] + r);
                c.drawBitmap(icons[i], null, bounds, ink);
            } else {
                text(c, NAMES[i].substring(0, 1), x[i], y[i] + 5, 15, MUTED, TITLE);
            }
        }
        if (owned == 0) return;
        String price = costs[focused] == 0 ? "Free" : costs[focused] + " energy";
        text(c, NAMES[focused], 250, 85, 16, PAPER, TITLE);
        text(c, price, 250, 103, 11, LILAC, Typeface.DEFAULT);
        String hint = energy < costs[focused] ? "Need more energy"
                : (usable & (1 << focused)) == 0 ? "Unavailable here" : "Tap to cast";
        text(c, hint, 250, 196, 12, GOLD, Typeface.DEFAULT_BOLD);
    }
}
