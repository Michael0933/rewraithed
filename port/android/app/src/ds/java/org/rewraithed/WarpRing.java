package org.rewraithed;

import android.animation.ValueAnimator;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RadialGradient;
import android.graphics.Shader;
import android.os.SystemClock;
import java.util.function.IntConsumer;

/** Full-screen destination selector, visible only while Raziel operates a gate. */
final class WarpRing extends CompanionPage {
    interface Emblem { void draw(Canvas canvas, int gate, float x, float y); }
    private static final String[] NAMES = {
        "Underworld", "Lake of the Dead", "Raziel's Stronghold", "Necropolis",
        "Human Citadel", "Silenced Cathedral", "Cathedral Interior", "Nupraptor's Retreat",
        "Sarafan Tomb", "Drowned Abbey", "Lighthouse", "Ruined City",
        "Oracle's Cave", "Chronoplast", "Undercity", "The Retreat"
    };
    private static final int X = 250, Y = 156, R = 194;
    private final Emblem emblem;
    private final IntConsumer send;
    private final RadialGradient glow = new RadialGradient(X, Y, R,
            0xff174549, 0x00132023, Shader.TileMode.CLAMP);
    private final ValueAnimator turn = new ValueAnimator();
    private int home, slots, focus, mask, status;
    private static final int CANCEL = 17, OPENING = 0, LOCKED = 1, READY = 2;
    private float rotation;
    private long waitUntil;

    WarpRing(Context context, Emblem emblem, IntConsumer send) {
        super(context, 420);
        this.emblem = emblem;
        this.send = send;
        setVisibility(GONE);
        turn.setDuration(340);
        turn.addUpdateListener(a -> {
            rotation = (float)a.getAnimatedValue();
            invalidate();
        });
    }

    boolean update(int[] state) {
        int gate = state[RoomMap.WARP] - 1, origin = state[RoomMap.WARP + 1], count = state[33];
        if (gate < 0 || gate >= count || count < 2 || count > NAMES.length
                || origin < 0 || origin >= count) {
            turn.cancel();
            setVisibility(GONE);
            return false;
        }
        if (getVisibility() == GONE || home != origin || slots != count) {
            turn.cancel();
            home = origin;
            slots = count;
            focus = gate == home ? (home + 1) % count : gate;
            rotation = focus;
            waitUntil = 0;
            setVisibility(VISIBLE);
        }
        // A touch blocks further input immediately. Only the game can unlock
        // the ring. Recover if a simultaneous pad input rejected our request.
        if (gate == focus) waitUntil = 0;
        else if (gate != home && SystemClock.uptimeMillis() >= waitUntil) rotateTo(gate);
        int ready = gate == focus ? state[RoomMap.WARP + 2] : 0;
        if (mask != state[34] || status != ready) {
            mask = state[34];
            status = ready;
            invalidate();
        }
        return true;
    }

    private void rotateTo(int gate) {
        turn.cancel();
        focus = gate;
        float delta = gate - rotation;
        delta -= slots * Math.round(delta / slots);
        turn.setFloatValues(rotation, rotation + delta);
        turn.start();
    }

    private void preview(int gate) {
        if (gate == home || gate == focus || status == OPENING || turn.isRunning()) return;
        rotateTo(gate);
        status = OPENING;
        waitUntil = SystemClock.uptimeMillis() + 1200;
        send.accept(gate + 1);
    }

    @Override void swipe(int direction) {
        int next = (focus + direction + slots) % slots;
        if (next == home) next = (next + direction + slots) % slots;
        preview(next);
    }

    private double angle(int i) { return (i - rotation) * 2 * Math.PI / slots; }
    private float depth(int i) { return (float)Math.cos(angle(i)); }
    private float x(int i) { return X + R * (float)Math.sin(angle(i)); }
    private float y(int i) { return Y + 103 * depth(i); }
    private float radius(int i) { return 24 + 9 * depth(i) + (i == focus ? 10 : 0); }

    @Override void tap(float x, float y) {
        if (Math.abs(y - 379) <= 27 && Math.abs(x - 172) <= 70) {
            send.accept(CANCEL);
        } else if (Math.abs(y - 379) <= 27 && Math.abs(x - 328) <= 70) {
            if (status == READY && !turn.isRunning()) send.accept(-focus - 1);
        } else {
            for (int i = 0; i < slots; ++i) {
                if (Math.hypot(x - x(i), y - y(i)) <= radius(i) + 4) {
                    preview(i);
                    break;
                }
            }
        }
    }

    private void circle(Canvas c, float x, float y, float radius, int color, float width) {
        ink.setColor(color);
        ink.setStyle(width == 0 ? Paint.Style.FILL : Paint.Style.STROKE);
        ink.setStrokeWidth(width);
        c.drawCircle(x, y, radius, ink);
    }

    private void plaque(Canvas c, int x, String label, int color) {
        ink.setStyle(Paint.Style.FILL);
        ink.setColor(color == MINT ? 0xff114640 : DARK);
        c.drawRoundRect(x - 67, 358, x + 67, 400, 7, 7, ink);
        ink.setStyle(Paint.Style.STROKE);
        ink.setStrokeWidth(1);
        ink.setColor(color);
        c.drawRoundRect(x - 67, 358, x + 67, 400, 7, 7, ink);
        text(c, label, x, 385, 18, color, TITLE);
    }

    private void drawMedallion(Canvas c, int i) {
        float x = x(i), y = y(i), r = radius(i);
        boolean selected = i == focus;
        int rim = i == home ? 0xffffcc65 : selected ? MINT : GOLD;
        c.save();
        c.translate(x, y);
        c.scale(1, .86f + .14f * depth(i));
        circle(c, 0, 6, r + 2, 0x90000000, 0);
        circle(c, 0, 4, r + 1, 0xff543e26, 0);
        circle(c, 0, 3, r, LINE, 1);
        if (selected) {
            circle(c, 0, 0, r + 7, 0x5035ddca, 0);
            circle(c, 0, 0, r + 5, MINT, 1);
        }
        circle(c, 0, 0, r, selected ? 0xff174341 : i == home ? 0xff543716 : DARK, 0);
        circle(c, 0, 0, r, rim, selected || i == home ? 2 : 1);
        circle(c, 0, 0, r - 3, selected ? MINT : LINE, .8f);
        if (i == home || (mask & (1 << i)) != 0 || (selected && status == READY)) {
            c.save();
            c.scale(r / 21, r / 21);
            emblem.draw(c, i, 0, 0);
            c.restore();
        } else {
            circle(c, 0, 0, r * .38f, LINE, 1);
            circle(c, 0, 0, r * .12f, LINE, 0);
        }
        c.restore();
    }

    @Override void drawPage(Canvas c) {
        text(c, "W A R P   G A T E", X, 21, 15, GOLD, TITLE);
        c.save();
        c.scale(1, 103f / R, X, Y);
        ink.setShader(glow);
        circle(c, X, Y, R, 0xffffffff, 0);
        ink.setShader(null);
        circle(c, X, Y + 10, R, 0xff4a3926, 8);
        circle(c, X, Y, R, LINE, 6);
        circle(c, X, Y - 3, R, GOLD, 1);
        circle(c, X, Y, R - 33, LINE, 1);
        for (int i = 0; i < 120; ++i) {
            line(c, X, Y - R + 31, X, Y - R + (i % 5 == 0 ? 21 : 27), LINE);
            c.rotate(3, X, Y);
        }
        c.restore();
        boolean known = (mask & (1 << focus)) != 0 || status == READY;
        text(c, known ? NAMES[focus] : "Unknown gate", X, Y + 8, 22, PAPER, TITLE);
        // Paint the far side first so nearer medallions pass in front.
        for (int i = 0; i < slots; ++i) if (depth(i) < 0) drawMedallion(c, i);
        for (int i = 0; i < slots; ++i) if (depth(i) >= 0) drawMedallion(c, i);
        text(c, "Current: " + NAMES[home], X, 339, 19, PAPER, TITLE);
        plaque(c, 172, "Cancel", GOLD);
        plaque(c, 328, status == READY ? "Travel" : status == LOCKED ? "Locked" : "Opening...",
                status == READY ? MINT : MUTED);
    }
}
