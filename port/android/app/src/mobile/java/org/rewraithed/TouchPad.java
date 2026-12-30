package org.rewraithed;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Typeface;
import android.util.SparseIntArray;
import android.view.MotionEvent;
import android.view.View;

import java.util.function.IntConsumer;

/** Independent fingers drive the directional pad and held actions. The native
 * mask uses the action order in PadBindings, independent of physical bindings. */
final class TouchPad extends View {
    private static native void setActions(int mask);
    private final IntConsumer actions;
    private static final int UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8;
    private static final int JUMP = 16, FEED = 32, ATTACK = 64, FORCE = 128;
    private static final int CROUCH = 256, TURN_RIGHT = 512, SNEAK = 1024, TURN_LEFT = 2048;
    private static final int GLYPHS = 4096, PAUSE = 8192, AIM = TURN_LEFT | TURN_RIGHT;
    private static final int MOVE = -1, HIDE = -2;
    private static final int[] DIRECTIONS = {UP, RIGHT, DOWN, LEFT};
    private static final int GOLD = 0xffd5b67b, JADE = 0xff88f5d6, LIGHT = 0xfff6efd9;
    private static final float STICK_X = 89, STICK_Y = 341;
    private static final Typeface TITLE = Typeface.create("serif", Typeface.BOLD);
    private final Paint ink = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Path arrow = new Path();
    private final SparseIntArray fingers = new SparseIntArray();
    private float scale, width, top, stickX, stickY;
    private int held;
    private boolean hidden;

    private static final class Button {
        final int action;
        final float x, y, w, h;
        final String text, detail;
        Button(int action, float x, float y, float w, float h, String text, String detail) {
            this.action = action;
            this.x = x; this.y = y; this.w = w; this.h = h;
            this.text = text; this.detail = detail;
        }
    }

    // Negative offsets anchor the right-hand controls to the screen edge.
    private final Button[] buttons = {
        new Button(GLYPHS, 56, 38, 84, 44, "Glyphs", null),
        new Button(PAUSE, 56, 95, 84, 44, "Start", null),
        new Button(HIDE, -40, 38, 50, 44, "", null),
        new Button(CROUCH, 54, 224, 82, 45, "Crouch", null),
        new Button(SNEAK, 139, 224, 76, 45, "Stealth", null),
        new Button(TURN_LEFT, -175, 148, 55, 45, "<", null),
        new Button(AIM, -110, 148, 62, 45, "Aim", null),
        new Button(TURN_RIGHT, -45, 148, 55, 45, ">", null),
        new Button(FORCE, -97, 226, 61, 61, "Y", "Force"),
        new Button(ATTACK, -158, 284, 67, 67, "X", "Attack"),
        new Button(FEED, -40, 284, 61, 61, "B", "Feed"),
        new Button(JUMP, -97, 351, 69, 69, "A", "Jump")
    };

    TouchPad(Context context) {
        this(context, TouchPad::setActions);
    }

    TouchPad(Context context, IntConsumer actions) {
        super(context);
        this.actions = actions;
        ink.setTextAlign(Paint.Align.CENTER);
        arrow.moveTo(-7, -46);
        arrow.lineTo(0, -55);
        arrow.lineTo(7, -46);
        arrow.close();
        setContentDescription("Touch controls. Tap the eye to hide, then tap anywhere to restore.");
    }

    @Override protected void onSizeChanged(int w, int h, int oldW, int oldH) {
        release();
        scale = Math.min(w / 640f, h / 450f);
        if (scale <= 0) return;
        width = w / scale;
        top = (h - 450 * scale) / 2;
    }

    private float center(Button b) { return b.x < 0 ? width + b.x : b.x; }

    private int hit(float x, float y) {
        if (Math.hypot(x - STICK_X, y - STICK_Y) <= 87) return MOVE;
        for (Button b : buttons) {
            float dx = x - center(b), dy = y - b.y;
            if (b.detail == null ? Math.abs(dx) <= b.w / 2 + 3 && Math.abs(dy) <= b.h / 2 + 4
                    : Math.hypot(dx, dy) <= b.w / 2 + 7) return b.action;
        }
        return 0;
    }

    private int direction(float x, float y) {
        float dx = x - STICK_X, dy = y - STICK_Y;
        float length = (float)Math.hypot(dx, dy);
        float k = length > 38 ? 38 / length : 1;
        stickX = dx * k;
        stickY = dy * k;
        if (length < 11) return 0;
        int bits = 0;
        if (Math.abs(dx) > length * .383f) bits |= dx < 0 ? LEFT : RIGHT;
        if (Math.abs(dy) > length * .383f) bits |= dy < 0 ? UP : DOWN;
        return bits;
    }

    void release() {
        fingers.clear();
        stickX = stickY = 0;
        held = 0;
        actions.accept(-1);
        invalidate();
    }

    @Override public boolean onTouchEvent(MotionEvent event) {
        int type = event.getActionMasked(), index = event.getActionIndex();
        if (type == MotionEvent.ACTION_CANCEL) { release(); return true; }
        if (hidden) {
            if (type == MotionEvent.ACTION_DOWN) { hidden = false; invalidate(); }
            return true;
        }
        int id = event.getPointerId(index);
        if (type == MotionEvent.ACTION_DOWN || type == MotionEvent.ACTION_POINTER_DOWN) {
            int target = hit(event.getX(index) / scale, (event.getY(index) - top) / scale);
            if (target == HIDE) {
                release();
                hidden = true;
                return true;
            }
            if (target != MOVE || fingers.indexOfValue(MOVE) < 0) fingers.put(id, target);
        } else if (type == MotionEvent.ACTION_UP || type == MotionEvent.ACTION_POINTER_UP) {
            fingers.delete(id);
        }

        int mask = 0;
        stickX = stickY = 0;
        for (int i = 0; i < event.getPointerCount(); i++) {
            int target = fingers.get(event.getPointerId(i));
            if (target == MOVE)
                mask |= direction(event.getX(i) / scale, (event.getY(i) - top) / scale);
            else mask |= target;
        }
        if (mask != held) actions.accept(mask);
        held = mask;
        invalidate();
        return true;
    }

    private void paint(int color, float stroke) {
        ink.setColor(color);
        ink.setStyle(stroke == 0 ? Paint.Style.FILL : Paint.Style.STROKE);
        ink.setStrokeWidth(stroke);
    }

    private void label(Canvas c, String text, int color, float size, float y) {
        paint(color, 0);
        ink.setTextSize(size);
        ink.setTypeface(TITLE);
        c.drawText(text, 0, y, ink);
    }

    @Override protected void onDraw(Canvas c) {
        if (hidden || scale <= 0) return;
        c.save();
        c.translate(0, top);
        c.scale(scale, scale);
        c.save();
        c.translate(STICK_X, STICK_Y);
        paint(0x81071618, 0);
        c.drawCircle(0, 0, 69, ink);
        paint(0xc8b69b6b, 1.4f);
        c.drawCircle(0, 0, 69, ink);
        paint(0x88716248, 1);
        c.drawCircle(0, 0, 64, ink);
        for (int bit : DIRECTIONS) {
            paint((held & bit) == 0 ? GOLD : JADE, 0);
            c.drawPath(arrow, ink);
            c.rotate(90);
        }
        paint(0xc11a3b3b, 0);
        c.drawCircle(stickX, stickY, 26, ink);
        paint(JADE, 1.4f);
        c.drawCircle(stickX, stickY, 26, ink);
        c.restore();

        for (Button b : buttons) {
            c.save();
            c.translate(center(b), b.y);
            boolean pressed = (held & b.action) == b.action;
            float radius = b.detail == null ? 8 : b.w / 2;
            paint(pressed ? 0xdf20554c : 0x9a071519, 0);
            c.drawRoundRect(-b.w/2, -b.h/2, b.w/2, b.h/2, radius, radius, ink);
            paint(pressed ? JADE : 0xd7d5b67b, pressed ? 2.5f : 1.2f);
            c.drawRoundRect(-b.w/2, -b.h/2, b.w/2, b.h/2, radius, radius, ink);
            if (b.action == HIDE) {
                c.drawOval(-13, -7, 13, 7, ink);
                c.drawCircle(0, 0, 4, ink);
                c.drawLine(-11, 11, 11, -11, ink);
            } else if (b.detail != null) {
                label(c, b.text, pressed ? LIGHT : JADE, 20, 0);
                label(c, b.detail, LIGHT, 11, 16);
            } else label(c, b.text, LIGHT, b.w < 60 ? 20 : 14, 5);
            c.restore();
        }
        c.restore();
    }
}
