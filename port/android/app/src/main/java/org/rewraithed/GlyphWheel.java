package org.rewraithed;

import android.animation.ValueAnimator;
import android.content.Context;
import android.os.SystemClock;
import android.view.KeyEvent;
import org.libsdl.app.SDLActivity;
import android.graphics.Bitmap;
import android.graphics.RectF;
import android.view.animation.DecelerateInterpolator;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;

/** The seven slots follow GLYPH.c's numbering. Shift occupies the seventh slot. */
final class GlyphWheel extends CompanionPage {
    private static final String[] NAMES = {"Force", "Stone", "Sound", "Water", "Sunlight", "Fire", "Shift"};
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
    private int pending;
    private int previousSlot;
    private boolean targetSelected;
    private long deadline;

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
        focused = slot;
        float delta = slot - rotation;
        while (delta > 3.5f) delta -= 7;
        while (delta < -3.5f) delta += 7;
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
        updateCast(state);
        int mask = state[0] == 0 ? 0 : (state[8] >>> 18) & 127;
        if (selected == state[11] && energy == state[3] && owned == mask && usable == state[12]) {
            int i = 0;
            while (i < costs.length && costs[i] == state[13 + i]) ++i;
            if (i == costs.length) return;
        }
        if (pending == 0 && state[11] != 0 && selected != state[11]) focus(state[11] - 1);
        selected = state[11];
        energy = state[3];
        owned = mask;
        usable = state[12];
        System.arraycopy(state, 13, costs, 0, 7);
        invalidate();
    }

    private boolean unlocked(int i) { return (owned & (1 << i)) != 0; }

    private void choose(int slot) {
        focus(slot);
        if (selected != 0 && unlocked(slot)) ThorPanel.selectGlyph(slot + 1);
    }

    void cancelCast() {
        pending = 0;
        previousSlot = 0;
        targetSelected = false;
        invalidate();
    }

    private void updateCast(int[] state) {
        if (pending == 0) return;
        int current = state[11];
        if (state[0] == 0 || SystemClock.uptimeMillis() > deadline ||
                (current == 0 && (previousSlot != 0 || targetSelected))) {
            cancelCast();
            return;
        }
        if (current == 0) return;
        if (current != pending) {
            // At 30 fps we may read the same frame again before the game handles selection.
            if (targetSelected || (previousSlot != 0 && current != previousSlot)) {
                cancelCast();
            } else if (previousSlot == 0) {
                previousSlot = current;
                ThorPanel.selectGlyph(pending);
            }
            return;
        }
        targetSelected = true;
        if (state[20] == 0) return;
        // Never send a generic confirm key. It could jump if the menu closed.
        if ((state[12] & (1 << (pending - 1))) != 0 && state[3] >= state[12 + pending])
            ThorPanel.selectGlyph(-pending);
        cancelCast();
    }

    @Override void swipe(int direction) {
        cancelCast();
        for (int step = 1; step <= 7; ++step) {
            int slot = (focused - step * direction + 7) % 7;
            if (selected == 0 || unlocked(slot)) {
                choose(slot);
                return;
            }
        }
    }

    @Override void tap(float px, float py) {
        if (Math.hypot(px - 76, py - 64) <= 57) {
            if (pending == 0 && (usable & 64) != 0) cast(6);
            else if (pending == 0) status.showBlockedShift();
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
        if (nearest < 0 || pending != 0) return;
        cast(nearest);
    }

    private void cast(int nearest) {
        focus(nearest);
        if (!unlocked(nearest) || energy < costs[nearest]) return;
        pending = nearest + 1;
        targetSelected = selected == pending;
        deadline = SystemClock.uptimeMillis() + 2000;
        if (selected == 0) {
            SDLActivity.onNativeKeyDown(KeyEvent.KEYCODE_TAB);
            postDelayed(() -> SDLActivity.onNativeKeyUp(KeyEvent.KEYCODE_TAB), 100);
        }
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
            boolean known = unlocked(i);
            float r = radius[i];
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
            ink.setColor(selected == i + 1 ? GOLD : focused == i ? PAPER : known ? MINT : LINE);
            ink.setStrokeWidth(i == focused ? 1.6f : 1);
            c.drawCircle(x[i], y[i], r, ink);
            if (icons[i] != null) {
                r *= .88f;
                bounds.set(x[i] - r, y[i] - r, x[i] + r, y[i] + r);
                ink.setAlpha(known ? 255 : i == focused ? 175 : 100);
                c.drawBitmap(icons[i], null, bounds, ink);
                ink.setAlpha(255);
            } else {
                text(c, NAMES[i].substring(0, 1), x[i], y[i] + 5, 15, MUTED, TITLE);
            }
        }
        boolean known = unlocked(focused);
        String price = !known ? "Locked" : costs[focused] == 0 ? "Free" : costs[focused] + " energy";
        text(c, NAMES[focused], 250, 85, 16, PAPER, TITLE);
        text(c, price, 250, 103, 11, known ? LILAC : MUTED, Typeface.DEFAULT);
        String hint = pending != 0 ? "Selecting..." : !known ? "Swipe to browse"
                : energy < costs[focused] ? "Need more energy"
                : (usable & (1 << focused)) == 0 ? "Unavailable here" : "Tap to cast";
        text(c, hint, 250, 196, 12, GOLD, Typeface.DEFAULT_BOLD);
    }
}
