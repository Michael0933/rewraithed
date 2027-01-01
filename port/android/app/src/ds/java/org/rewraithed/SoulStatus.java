package org.rewraithed;

import android.content.Context;
import android.graphics.BlendMode;
import android.graphics.Canvas;
import android.graphics.Bitmap;
import android.graphics.RectF;
import android.graphics.Paint;
import android.graphics.RadialGradient;
import android.graphics.Shader;
import android.graphics.Typeface;

/** Live health spiral and energy readout on either side of the glyph wheel. */
final class SoulStatus extends CompanionPage {
    private static final int IVORY = 0xfff1e8cb, DIM = 0xff426263;
    private static final int SPECTRAL = 0xff78eed1, MATERIAL = 0xffffb16e;
    private final RadialGradient sparkle = new RadialGradient(0, 0, 1, 0xffc5bfff, 0x001d18d8, Shader.TileMode.CLAMP);
    private final Paint pen = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final int[] state = new int[5];
    private final Typeface title = Typeface.create("serif", Typeface.BOLD);
    private final RadialGradient halo = new RadialGradient(0, 0, 63, 0xff493b98, 0x00081517, Shader.TileMode.CLAMP);
    private String energy = "", health = "";
    private float life, magic;
    Runnable shift;
    private boolean shiftReady, showPercentage, showEnergy;
    final CompanionPage energyView;

    void showPercentage(boolean visible) {
        showPercentage = visible;
        invalidate();
    }
    private long blockedUntil;

    void showBlockedShift() {
        blockedUntil = android.os.SystemClock.uptimeMillis() + 1500;
        invalidate();
    }
    private static native boolean readSlice(int[] pixels);
    private final int[] pixels = new int[96 * 96];
    private final RectF bounds = new RectF();
    private Bitmap slice, mana;

    void setManaIcon(Bitmap icon) {
        mana = icon;
        energyView.invalidate();
    }
    private static native void readSpiral(int[] words);
    // Each of the 64 POLY_2G4s holds a tag and two gouraud-shaded quads.
    private final int[] spiral = new int[64 * 17];
    private final float[] vertices = new float[64 * 2 * 6 * 2];
    private final int[] colors = new int[64 * 2 * 6];
    private static final int[] TRIANGLES = {0, 1, 2, 2, 1, 3};
    private final RadialGradient veil = new RadialGradient(76, 62, 65, 0x9933d2c4, 0x00001517, Shader.TileMode.CLAMP);
    private final RadialGradient warning = new RadialGradient(76, 62, 65, 0xbbff3010, 0x00001517, Shader.TileMode.CLAMP);
    private final Paint glow = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final RadialGradient aura = new RadialGradient(76, 78, 70,
            0xff194d41, 0x00081517, Shader.TileMode.CLAMP);

    SoulStatus(Context context) {
        super(context, 210, 157);
        energyView = new CompanionPage(context, 210, 56) {
            @Override void drawPage(Canvas c) { drawEnergy(c); }
            @Override void tap(float x, float y) { }
        };
        energyView.setClickable(false);
        energyView.setVisibility(INVISIBLE);
        pen.setFilterBitmap(true);
        pen.setTextAlign(Paint.Align.CENTER);
        // The game adds a green glowing circle over a full Spectral or any Material spiral.
        glow.setBlendMode(BlendMode.PLUS);
        glow.setShader(new RadialGradient(76, 78, 70, 0x99008000, 0x00008000, Shader.TileMode.CLAMP));
    }

    static boolean hasEldritchEnergy(int[] values) {
        return values[0] != 0 && (values[6] != 0 || values[35] != 0);
    }

    void update(int[] values) {
        boolean hasEldritch = hasEldritchEnergy(values);
        if (showEnergy != hasEldritch) {
            showEnergy = hasEldritch;
            energyView.setVisibility(showEnergy ? VISIBLE : INVISIBLE);
        }
        if (showEnergy) energyView.invalidate();
        shiftReady = values[0] == 2 && (values[12] & 64) != 0;
        // Realm, health, max health, mana, max mana.
        int i = 0;
        while (i < state.length && state[i] == values[i]) ++i;
        if (values[0] != 0) {
            readSpiral(spiral);
            if (slice == null && readSlice(pixels))
                slice = Bitmap.createBitmap(pixels, 96, 96, Bitmap.Config.ARGB_8888);
            if (i == state.length) {
                invalidate();
                return;
            }
        } else if (i == state.length) return;
        System.arraycopy(values, 0, state, 0, state.length);
        life = fraction(state[1], state[2]);
        magic = fraction(state[3], state[4]);
        health = life > 0 && life < .01f ? "<1%" : Math.round(life * 100) + "%";
        energy = state[3] + " / " + state[4];
        if (state[0] == 0) health = energy = "--";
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

    private void drawHealth(Canvas c, int realm) {
        pen.setStyle(Paint.Style.FILL);
        c.save();
        c.translate(0, -13);
        c.scale(.9f, .9f, 76, 78);
        pen.setShader(aura);
        c.drawCircle(76, 78, 70, pen);
        pen.setShader(null);
        if (state[0] != 0 && spiral[0] != 0) {
            // OT order is outside in. PSX display coordinates use non-square pixels.
            int at = 0;
            for (int n = 63; n >= 0; --n) {
                for (int side = 0; side < 2; ++side) {
                    int base = n * 17 + 1 + side * 8;
                    for (int point : TRIANGLES) {
                        int color = spiral[base + point * 2];
                        int xy = spiral[base + point * 2 + 1];
                        vertices[2 * at] = 76 + ((short)xy - 438) * 1.55f;
                        vertices[2 * at + 1] = 78 + ((xy >> 16) - 201) * 2.48f;
                        colors[at++] = 0xff000000 | ((color & 255) << 16)
                                | (color & 0xff00) | ((color >> 16) & 255);
                    }
                }
            }
            pen.setColor(0xffffffff);
            c.drawVertices(Canvas.VertexMode.TRIANGLES, vertices.length, vertices, 0,
                    null, 0, colors, 0, null, 0, 0, pen);
            if (state[0] == 1 || life == 1f) c.drawCircle(76, 78, 70, glow);
        }
        c.restore();
        long now = android.os.SystemClock.uptimeMillis();
        boolean critical = state[0] == 1 && life <= .25f;
        int tone = critical ? 0xffff7053 : realm;
        if (shiftReady || critical) {
            // Light gathers along inward paths, leaving the health mesh unobscured.
            pen.setBlendMode(BlendMode.PLUS);
            pen.setStyle(Paint.Style.FILL);
            pen.setShader(critical ? warning : veil);
            pen.setAlpha(155 + (int)(95 * Math.sin(now * (critical ? .009 : .003))));
            c.drawCircle(76, 62, 65, pen);
            pen.setShader(null);
            for (int i = 0; i < 17; i++) {
                double t = (now % 2800 / 2800.0 + i * .618) % 1;
                double a = 1.71 * i + t * 2.7;
                float r = 61 - (float)t * 41;
                float x = 76 + r * (float)Math.cos(a);
                float y = 62 + r * .78f * (float)Math.sin(a);
                pen.setColor(critical ? tone : 0xffb5ffed);
                pen.setAlpha((int)(210 * Math.sin(Math.PI * t)));
                c.drawOval(x - .85f, y - 2, x + .85f, y + 2, pen);
            }
            pen.setBlendMode(null);
        }

    }

    private void drawEnergy(Canvas c) {
        if (!showEnergy) return;
        c.save();
        c.translate(55, 28);
        c.scale(.47f, .47f);
        pen.setStyle(Paint.Style.FILL);
        pen.setShader(halo);
        c.drawCircle(0, 0, 63, pen);
        pen.setShader(null);
        if (mana != null) {
            bounds.set(-45, -45, 45, 45);
            pen.setBlendMode(BlendMode.PLUS);
            pen.setAlpha(145 + (int)(110 * magic));
            c.drawBitmap(mana, null, bounds, pen);
            pen.setAlpha(255);
            pen.setBlendMode(null);
        }
        // Five little lights orbit the mana texture as in FX_MakeMannaIcon.
        double phase = android.os.SystemClock.uptimeMillis() % 9000 * Math.PI / 4500;
        for (int i = 0; i < 5; i++) {
            double a = phase + i * 2 * Math.PI / 5;
            float x = 43 * (float)Math.cos(a), y = 31 * (float)Math.sin(a) - .32f * x;
            float r = 2 + magic * (2 + (float)Math.sin(4 * a));
            c.save();
            c.translate(x, y);
            c.scale(r, r);
            pen.setBlendMode(BlendMode.PLUS);
            pen.setShader(sparkle);
            c.save();
            c.scale(2.6f, 2.6f);
            c.drawCircle(0, 0, 1, pen);
            c.restore();
            pen.setShader(null);
            pen.setColor(IVORY);
            c.drawOval(-.18f, -2.6f, .18f, 2.6f, pen);
            c.drawOval(-1.3f, -.16f, 1.3f, .16f, pen);
            pen.setBlendMode(null);
            c.restore();
        }
        c.restore();
        label(c, energy, 132, 35, 21, IVORY, title);
    }

    void drawUpgrades(Canvas c, int mask, float center, float top) {
        for (int i = 0; i < 5; ++i) {
            boolean found = (mask & (1 << i)) != 0;
            float x = center + (i < 3 ? i - 1 : i - 3.5f) * 43;
            float y = top + (i < 3 ? 0 : 42);
            pen.setStyle(Paint.Style.FILL);
            pen.setColor(found ? 0xff5142aa : 0xff10111d);
            c.drawCircle(x, y, 17, pen);
            if (found && mana != null) {
                pen.setColor(IVORY);
                pen.setBlendMode(BlendMode.PLUS);
                bounds.set(x - 17, y - 17, x + 17, y + 17);
                c.drawBitmap(mana, null, bounds, pen);
                pen.setBlendMode(null);
            }
            pen.setStyle(Paint.Style.STROKE);
            pen.setStrokeWidth(found ? 2 : 1);
            pen.setColor(found ? 0xffddd6ff : DIM);
            c.drawCircle(x, y, 17, pen);
            if (found) shiningDot(c, x + 10, y - 12, 9);
        }
        pen.setStyle(Paint.Style.FILL);
    }

    void drawFragments(Canvas c, int fragments) {
        for (int pie = 0; pie < 3; pie++) {
            c.save();
            c.translate(30 + pie * 46, 156);
            bounds.set(-21, -21, 21, 21);
            for (int i = 0; i < 5; ++i) {
                boolean found = pie * 5 + i < fragments;
                if (slice != null) {
                    pen.setAlpha(found ? 255 : 85);
                    c.drawBitmap(slice, null, bounds, pen);
                    pen.setAlpha(255);
                } else {
                    pen.setColor(found ? SPECTRAL : DIM);
                    c.drawArc(bounds, -88, 68, true, pen);
                }
                c.rotate(-72);
            }
            c.restore();
        }
    }

    @Override void tap(float x, float y) {
        if (Math.hypot(x - 105, y - 75) < 83 && shift != null) shift.run();
    }

    @Override void drawPage(Canvas c) {
        c.save();
        c.translate(105, 75);
        c.scale(1.33f, 1.33f);
        c.translate(-76, -65);
        drawHealth(c, state[0] == 1 ? MATERIAL : SPECTRAL);
        c.restore();
        if (android.os.SystemClock.uptimeMillis() < blockedUntil)
            label(c, "Shift unavailable", 105, 151, 14, GOLD, title);
        else if (showPercentage)
            label(c, health, 184, 134, 14, IVORY, title);
    }
}
