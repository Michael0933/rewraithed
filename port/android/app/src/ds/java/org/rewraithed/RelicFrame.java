package org.rewraithed;

import android.animation.ValueAnimator;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapShader;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RadialGradient;
import android.graphics.Shader;
import android.widget.LinearLayout;
import java.util.Random;

/** Fixed bronze tracery over a tiled stone grain. Only the realm light changes. */
final class RelicFrame extends LinearLayout {
    private final Paint pen = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Path corner = new Path();
    private final BitmapShader grain;
    private final RadialGradient spectral = light(0xff143735);
    private final RadialGradient material = light(0xff38261e);
    private int plane;
    private float warmth;
    private final ValueAnimator transition = new ValueAnimator();

    private static RadialGradient light(int color) {
        return new RadialGradient(250, 150, 305, color, 0xff06090b, Shader.TileMode.CLAMP);
    }

    RelicFrame(Context context) {
        super(context);
        setWillNotDraw(false);
        transition.setDuration(950);
        transition.addUpdateListener(value -> {
            warmth = (float)value.getAnimatedValue();
            invalidate();
        });
        Random random = new Random(1536);
        int[] tile = new int[256 * 256];
        for (int step = 64; step > 0; step /= 2) {
            float[] field = new float[tile.length];
            for (int i = 0; i < field.length; ++i) field[i] = random.nextFloat() - .5f;
            for (int i = 0; i < tile.length; ++i) {
                int x = i % 256, y = i / 256, a = x / step, b = y / step;
                int next = (a + 1) % (256 / step), row = (b + 1) % (256 / step);
                float u = (x % step) / (float)step, v = (y % step) / (float)step;
                float top = field[b * 256 + a] * (1-u) + field[b * 256 + next] * u;
                float bottom = field[row * 256 + a] * (1-u) + field[row * 256 + next] * u;
                tile[i] += Math.round((top * (1-v) + bottom * v) * (step == 1 ? 18 : 9));
            }
        }
        for (int i = 0; i < tile.length; ++i)
            tile[i] = tile[i] > 0 ? (tile[i] << 24) | 0x00ffe6af : (-tile[i] * 5 << 24);
        grain = new BitmapShader(Bitmap.createBitmap(tile, 256, 256, Bitmap.Config.ARGB_8888),
                Shader.TileMode.REPEAT, Shader.TileMode.REPEAT);
        corner.moveTo(6, 62);
        corner.cubicTo(16, 30, 2, 19, 30, 6);
        corner.cubicTo(12, 24, 21, 33, 6, 39);
        corner.moveTo(9, 9);
        corner.quadTo(24, 14, 14, 24);
        corner.quadTo(14, 13, 9, 9);
    }

    void setPlane(int value) {
        if (plane == value) return;
        transition.cancel();
        float target = value == 1 ? 1f : 0f;
        if (plane != 0 && value != 0) {
            transition.setFloatValues(warmth, target);
            transition.start();
        } else {
            warmth = target;
            invalidate();
        }
        plane = value;
    }

    @Override protected void onDraw(Canvas c) {
        c.save();
        float scale = getWidth() / 500f, h = getHeight() / scale;
        c.scale(scale, scale);
        pen.setStyle(Paint.Style.FILL);
        if (warmth < 1) {
            pen.setShader(spectral);
            c.drawRect(0, 0, 500, h, pen);
        }
        if (warmth > 0) {
            pen.setShader(material);
            pen.setAlpha(Math.round(255 * warmth));
            c.drawRect(0, 0, 500, h, pen);
            pen.setAlpha(255);
        }
        pen.setShader(grain);
        c.drawRect(0, 0, 500, h, pen);
        pen.setShader(null);
        pen.setStyle(Paint.Style.STROKE);
        pen.setStrokeWidth(1);
        pen.setColor(0xff604527);
        c.drawRect(3, 3, 497, h-3, pen);
        pen.setColor(0xffbc975c);
        pen.setStrokeWidth(.55f);
        c.drawRect(6, 6, 494, h-6, pen);
        for (int i = 0; i < 4; i++) {
            c.save();
            c.scale((i & 1) == 0 ? 1 : -1, i < 2 ? 1 : -1, 250, h/2);
            c.drawPath(corner, pen);
            c.save();
            c.rotate(90);
            c.scale(1, -1);
            c.drawPath(corner, pen);
            c.restore();
            c.restore();
        }
        c.restore();
    }
}
