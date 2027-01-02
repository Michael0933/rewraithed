package org.rewraithed;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.drawable.Drawable;

/** The journal's front cover while the game has no active player. */
final class JournalCover extends CompanionPage {
    private final Drawable portrait;
    private final Path medallion = new Path();
    private String prompt;

    JournalCover(Context context) {
        super(context, 500, 365);
        setClickable(false);
        portrait = context.getDrawable(R.mipmap.ic_launcher);
        medallion.addCircle(250, 140, 96, Path.Direction.CW);
        portrait.setBounds(149, 39, 351, 241);
    }

    void showJournal(boolean journal) {
        prompt = journal ? "Start or load a game to see your collectibles"
                         : "Start or load a game to explore the map";
        setContentDescription("Rewraithed. " + prompt);
        invalidate();
    }

    @Override void drawPage(Canvas c) {
        ink.setStyle(Paint.Style.STROKE);
        ink.setStrokeWidth(1);
        ink.setColor(LINE);
        c.drawCircle(250, 140, 101, ink);
        c.drawCircle(250, 140, 112, ink);
        c.save();
        for (int i = 0; i < 72; i++) {
            boolean major = i % 6 == 0;
            ink.setColor(major ? GOLD : LINE);
            c.drawLine(250, major ? 20 : 32, 250, 37, ink);
            c.rotate(5, 250, 140);
        }
        c.restore();
        c.save();
        ink.setStyle(Paint.Style.FILL);
        c.clipPath(medallion);
        c.drawColor(0xff081619);
        portrait.draw(c);
        c.restore();
        for (int side : new int[]{-1, 1}) {
            line(c, 250 + side * 115, 140, 250 + side * 205, 140, LINE);
            shiningDot(c, 250 + side * 147, 140, 15);
            shiningDot(c, 250 + side * 205, 140, 6);
        }
        text(c, "Rewraithed", 250, 301, 39, PAPER, TITLE);
        text(c, prompt, 250, 335, 16, MINT, TITLE);
    }

    @Override void tap(float x, float y) { }
}
