package org.rewraithed;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.graphics.RadialGradient;
import android.graphics.Shader;
import android.view.MotionEvent;
import android.view.View;

/** Match SoulStatus's 500 unit wide canvas for drawing and touch targets. */
abstract class CompanionPage extends View {
    static final int PAPER = 0xfff1e8cb, GOLD = 0xffd5b67b, MUTED = 0xffb3ac94;
    static final int MINT = 0xff78eed1, LILAC = 0xffb5b4ff, LINE = 0xff90734a, DARK = 0xff101513;
    static final Typeface TITLE = Typeface.create("serif", Typeface.BOLD);
    final Paint ink = new Paint(Paint.ANTI_ALIAS_FLAG);
    private float scale, left, top, startX, startY;

    final float pageX(float x) { return (x - left) / scale; }
    final float pageY(float y) { return (y - top) / scale; }

    private final int designWidth, designHeight;

    CompanionPage(Context context, int designHeight) {
        this(context, 500, designHeight);
    }

    CompanionPage(Context context, int designWidth, int designHeight) {
        super(context);
        this.designWidth = designWidth;
        this.designHeight = designHeight;
        ink.setTextAlign(Paint.Align.CENTER);
        setClickable(true);
    }

    @Override protected void onSizeChanged(int width, int height, int oldWidth, int oldHeight) {
        scale = Math.min((float)width / designWidth, (float)height / designHeight);
        left = (width - designWidth * scale) / 2;
        top = (height - designHeight * scale) / 2;
    }

    @Override protected void onDraw(Canvas c) {
        c.save();
        c.translate(left, top);
        c.scale(scale, scale);
        drawPage(c);
        c.restore();
    }

    @Override public boolean onTouchEvent(MotionEvent event) {
        if (scale <= 0) return false;
        float x = pageX(event.getX()), y = pageY(event.getY());
        if (event.getActionMasked() == MotionEvent.ACTION_DOWN) {
            startX = x;
            startY = y;
        } else if (event.getActionMasked() == MotionEvent.ACTION_UP) {
            float dx = x - startX, dy = y - startY;
            if (Math.abs(dx) >= 24 && Math.abs(dx) > Math.abs(dy)) {
                swipe(dx < 0 ? 1 : -1);
                return true;
            }
            if (Math.hypot(dx, dy) >= 24) return true;
            tap(x, y);
            performClick();
        }
        return true;
    }

    @Override public boolean performClick() {
        super.performClick();
        return true;
    }

    private final Paint gleam = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final RadialGradient light = new RadialGradient(0, 0, 1,
            new int[]{0xffffffff, 0xffc7fff2, 0x953cdbcb, 0x00034c50},
            new float[]{0, .13f, .34f, 1}, Shader.TileMode.CLAMP);

    void shiningDot(Canvas c, float x, float y, float radius) {
        c.save();
        c.translate(x, y);
        c.scale(radius, radius);
        gleam.setShader(light);
        c.drawCircle(0, 0, 1, gleam);
        gleam.setShader(null);
        gleam.setColor(0xccf8fff8);
        c.drawOval(-.052f, -.55f, .052f, .55f, gleam);
        c.drawOval(-.39f, -.045f, .39f, .045f, gleam);
        c.restore();
    }

    void text(Canvas c, String label, float x, float y, int size, int color, Typeface face) {
        ink.setStyle(Paint.Style.FILL);
        ink.setTextSize(size);
        ink.setColor(color);
        ink.setTypeface(face);
        c.drawText(label, x, y, ink);
    }

    void line(Canvas c, float x, float y, float endX, float endY, int color) {
        ink.setColor(color);
        ink.setStrokeWidth(1);
        c.drawLine(x, y, endX, endY, ink);
    }

    abstract void drawPage(Canvas c);
    void swipe(int direction) { }
    abstract void tap(float x, float y);
}
