package org.rewraithed;

import android.animation.ValueAnimator;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.RectF;
import android.view.animation.DecelerateInterpolator;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;

/** Icons, masks and costs use GLYPH.c IDs. Only positions follow menu order. */
final class GlyphWheel extends CompanionPage {
    static final String[] NAMES = {"Force", "Stone", "Sound", "Water", "Fire", "Sunlight", "Shift", "Spirit"};
    private final float[] x = new float[8], y = new float[8];
    private final int[] costs = new int[8];
    private int owned, usable, energy, selected, focused = 6;

    private static native boolean readIcons(int[] pixels);
    private final int[] pixels = new int[9 * 48 * 48];
    private final Bitmap[] icons = new Bitmap[8];
    private final RectF bounds = new RectF();
    private final float[] radius = new float[8];
    private final ValueAnimator swing = new ValueAnimator();
    private float rotation = 6;
    private int slots = 7;

    private final int[] glyphAt = {0, 1, 2, 3, 4, 5, 6, 7};
    private final int[] ringIndex = {0, 1, 2, 3, 4, 5, 6, 7};

    int glyphAt(int position) { return glyphAt[position]; }

    private void updateOrder(int[] state) {
        int start = RoomMap.GLYPH_ORDER;
        if (state[start] == 0) return; // No menu published yet.
        int count = state[start + 7] == 0 ? 7 : 8;
        boolean changed = count != slots;
        for (int i = 0; i < count; ++i) {
            int glyph = state[start + i] - 1;
            changed |= glyphAt[i] != glyph;
            glyphAt[i] = glyph;
            ringIndex[glyph] = i;
        }
        if (!changed) return;
        swing.cancel();
        slots = count;
        if (focused >= slots) focused = 6;
        rotation = ringIndex[focused];
        invalidate();
    }

    int collectibleCount() { return slots - 1; }

    private final SoulStatus status;
    GlyphWheel(Context context, SoulStatus status) {
        super(context, 210, 210);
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
        float delta = ringIndex[slot] - rotation;
        while (delta > slots / 2f) delta -= slots;
        while (delta < -slots / 2f) delta += slots;
        // Preserve the swipe direction even if the nearest owned slot is over half a turn away.
        if (direction > 0 && delta > 0) delta -= slots;
        if (direction < 0 && delta < 0) delta += slots;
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
            for (int i = 0; i < icons.length; ++i)
                icons[i] = Bitmap.createBitmap(pixels, (i == 7 ? 8 : i) * 48 * 48, 48, 48, 48, Bitmap.Config.ARGB_8888);
            status.setManaIcon(Bitmap.createBitmap(pixels, 7 * 48 * 48, 48, 48, 48, Bitmap.Config.ARGB_8888));
            invalidate();
        }
        updateOrder(state);
        int mask = state[0] == 0 ? 0 : (state[8] >>> 18) & ((1 << slots) - 1);
        if (selected == state[11] && energy == state[3] && owned == mask && usable == state[12]) {
            int i = 0;
            while (i < costs.length && costs[i] == state[13 + i]) ++i;
            if (i == costs.length) return;
        }
        if (mask != owned && (mask & (1 << focused)) == 0) {
            swing.cancel();
            focused = (mask & 64) != 0 || mask == 0 ? 6 : Integer.numberOfTrailingZeros(mask);
            rotation = ringIndex[focused];
        }
        if (state[11] != 0 && selected != state[11] && (mask & (1 << (state[11] - 1))) != 0)
            focus(state[11] - 1);
        selected = state[11];
        energy = state[3];
        owned = mask;
        usable = state[12];
        System.arraycopy(state, 13, costs, 0, costs.length);
        invalidate();
    }

    private boolean unlocked(int i) { return (owned & (1 << i)) != 0; }

    private void choose(int slot, int direction) {
        focus(slot, direction);
        if (selected != 0 && unlocked(slot)) ThorPanel.selectGlyph(slot + 1);
    }

    @Override void swipe(int direction) {
        if (Integer.bitCount(owned) < 2) return;
        for (int step = 1; step < slots; ++step) {
            int slot = glyphAt((ringIndex[focused] - step * direction + slots) % slots);
            if (unlocked(slot)) {
                choose(slot, direction);
                return;
            }
        }
    }

    void shift() {
        if ((usable & 64) != 0) cast(6);
        else status.showBlockedShift();
    }

    @Override void tap(float px, float py) {
        int nearest = -1;
        double best = 30;
        for (int i = 0; i < slots; i++) {
            double distance = Math.hypot(x[i] - px, y[i] - py);
            if (distance < best) {
                best = distance;
                nearest = i;
            }
        }
        if (nearest < 0 && Math.hypot(px - 105, py - 90) < 33) nearest = focused;
        if (nearest < 0 || !unlocked(nearest)) return;
        // Only a wheel tap changes focus. The health spiral casts Shift in place.
        focus(nearest);
        cast(nearest);
    }

    private void cast(int nearest) {
        if (!unlocked(nearest) || energy < costs[nearest]) return;
        if ((usable & (1 << nearest)) != 0) ThorPanel.selectGlyph(-nearest - 1);
    }

    void drawCollected(Canvas c, int slot, float x, float y) {
        if (!unlocked(slot) || icons[slot] == null) {
            shiningDot(c, x, y, 11);
            return;
        }
        float r = 19;
        bounds.set(x - r, y - r, x + r, y + r);
        c.drawBitmap(icons[slot], null, bounds, ink);
    }

    @Override void drawPage(Canvas c) {
        ink.setStyle(Paint.Style.STROKE);
        ink.setStrokeWidth(1);
        ink.setColor(LINE);
        c.drawOval(30, 31, 180, 149, ink);
        c.drawOval(35, 35, 175, 145, ink);
        for (int i = 0; i < slots; i++) {
            double angle = (ringIndex[i] - rotation) * 2 * Math.PI / slots;
            float depth = (float)Math.cos(angle);
            // As in GlyphDrawMenu, the next slot is to the left.
            x[i] = 105 - (float)Math.sin(angle) * 75;
            y[i] = 90 + depth * 59;
            radius[i] = 21 + 5 * depth;
        }
        for (int i = 0; i < slots; i++) {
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
        text(c, NAMES[focused], 105, 85, 16, PAPER, TITLE);
        text(c, price, 105, 103, 11, LILAC, Typeface.DEFAULT);
    }
}
