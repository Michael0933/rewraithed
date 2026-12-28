package org.rewraithed;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RadialGradient;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.view.View;

import java.util.Arrays;
import java.util.Locale;

/** Lower-screen gauges. All coordinates are in a 500 by 260 design space. */
final class SoulStatus extends View {
    private static final int IVORY = 0xfff1e8cb, GOLD = 0xffd5b67b, DIM = 0xff426263;
    private static final int SPECTRAL = 0xff78eed1, MATERIAL = 0xffffb16e, GLYPH = 0xffaeacff;
    private final Paint pen = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final int[] state = new int[8];
    private final Typeface title = Typeface.create("serif", Typeface.BOLD);
    private final RadialGradient halo = new RadialGradient(0, 0, 93, 0xff183538, 0xff081517, Shader.TileMode.CLAMP);
    private String clock = "", fragments = "", glyphs = "", energy = "", health = "";
    private float life, magic;

    SoulStatus(Context context) {
        super(context);
        pen.setTextAlign(Paint.Align.CENTER);
    }

    void update(int[] values) {
        // Realm, health, max health, mana, max mana, fragments, glyph mask, session seconds.
        if (Arrays.equals(state, values)) return;
        System.arraycopy(values, 0, state, 0, state.length);
        life = fraction(state[1], state[2]);
        magic = fraction(state[3], state[4]);
        health = life > 0 && life < .01f ? "<1%" : Math.round(life * 100) + "%";
        energy = state[3] + " / " + state[4];
        fragments = "Health fragments   " + state[5] + " / 15";
        glyphs = "Glyphs   " + Integer.bitCount(state[6]) + " / 6";
        int t = state[7];
        clock = String.format(Locale.US, "%02d:%02d:%02d", t / 3600, t / 60 % 60, t % 60);
        invalidate();
    }

    private static float fraction(int value, int max) {
        return max <= 0 ? 0 : Math.max(0, Math.min(1, (float)value / max));
    }

    private void label(Canvas c, String text, float x, float y, float size, int color, Typeface face) {
        pen.setStyle(Paint.Style.FILL);
        pen.setTextSize(size);
        pen.setColor(color);
        pen.setTypeface(face);
        c.drawText(text, x, y, pen);
    }

    private void diamond(Canvas c, float x, float y, float size, int color, boolean filled) {
        c.save();
        c.translate(x, y);
        c.rotate(45);
        pen.setColor(color);
        pen.setStrokeWidth(1);
        pen.setStyle(filled ? Paint.Style.FILL : Paint.Style.STROKE);
        c.drawRect(-size, -size, size, size, pen);
        c.restore();
    }

    private void dial(Canvas c, int x, String name, String value, float fill, int color) {
        c.save();
        c.translate(x, 122);
        pen.setStyle(Paint.Style.FILL);
        pen.setShader(halo);
        c.drawCircle(0, 0, 93, pen);
        pen.setShader(null);
        pen.setStyle(Paint.Style.STROKE);
        pen.setColor(DIM);
        pen.setStrokeWidth(1);
        c.drawArc(-83, -83, 83, 83, 130, 280, false, pen);
        c.drawCircle(0, 0, 64, pen);
        c.save();
        c.rotate(130);
        for (int i = 0; i <= 40; ++i) {
            pen.setColor(i % 5 == 0 ? GOLD : DIM);
            c.drawLine(81, 0, i % 5 == 0 ? 88 : 84, 0, pen);
            c.rotate(7);
        }
        c.restore();
        pen.setStrokeWidth(8);
        pen.setColor(0xff243f44);
        c.drawArc(-73, -73, 73, 73, 130, 280, false, pen);
        pen.setColor(color);
        c.drawArc(-73, -73, 73, 73, 130, 280 * fill, false, pen);
        double angle = Math.toRadians(130 + 280 * fill);
        diamond(c, (float)Math.cos(angle) * 73, (float)Math.sin(angle) * 73, 4, IVORY, true);
        label(c, value, 0, 4, 29, IVORY, title);
        label(c, name, 0, 27, 12, color, Typeface.DEFAULT_BOLD);
        diamond(c, 0, -37, 5, color, fill > 0);
        c.restore();
    }

    @Override protected void onDraw(Canvas c) {
        super.onDraw(c);
        float scale = Math.min(getWidth() / 500f, getHeight() / 260f);
        c.save();
        c.translate((getWidth() - 500 * scale) / 2, (getHeight() - 260 * scale) / 2);
        c.scale(scale, scale);
        boolean spectral = state[0] == 2;
        int realm = spectral ? SPECTRAL : MATERIAL;
        label(c, spectral ? "SPECTRAL REALM" : "MATERIAL REALM", 250, 22, 16, realm, title);
        pen.setColor(DIM);
        pen.setStrokeWidth(1);
        c.drawLine(12, 16, 149, 16, pen);
        c.drawLine(351, 16, 488, 16, pen);
        diamond(c, 149, 16, 3, GOLD, true);
        diamond(c, 351, 16, 3, GOLD, true);
        dial(c, 117, "HEALTH", health, life, life <= .25f ? 0xffff765e : realm);
        dial(c, 383, "GLYPH ENERGY", energy, magic, GLYPH);
        label(c, "SESSION", 250, 111, 11, GOLD, Typeface.DEFAULT_BOLD);
        label(c, clock, 250, 134, 15, IVORY, Typeface.MONOSPACE);
        for (int i = 0; i < 15; ++i) {
            boolean found = i < state[5];
            diamond(c, 18 + i * 13 + i / 5 * 8, 210, 3.4f, found ? realm : DIM, found);
        }
        for (int i = 0; i < 6; ++i) {
            boolean found = (state[6] & (1 << i)) != 0;
            diamond(c, 308 + i * 30, 210, 6, found ? GLYPH : DIM, found);
        }
        label(c, fragments, 117, 240, 14, IVORY, Typeface.DEFAULT);
        label(c, glyphs, 383, 240, 14, IVORY, Typeface.DEFAULT);
        c.restore();
    }
}
