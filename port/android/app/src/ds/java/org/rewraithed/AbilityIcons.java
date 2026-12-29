package org.rewraithed;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;

/** Six original engraved marks in the order of the low six Raziel ability bits. */
final class AbilityIcons {
    private final Path[] marks = new Path[6];
    private final Paint pen = new Paint(Paint.ANTI_ALIAS_FLAG);

    AbilityIcons() {
        pen.setStyle(Paint.Style.STROKE);
        pen.setStrokeJoin(Paint.Join.ROUND);
        pen.setStrokeCap(Paint.Cap.ROUND);
        for (int i = 0; i < marks.length; ++i) marks[i] = new Path();

        Path phase = marks[0];
        for (int x = -6; x <= 6; x += 6) {
            phase.moveTo(x, -9);
            phase.lineTo(x, -3);
            phase.moveTo(x, 3);
            phase.lineTo(x, 9);
        }
        phase.moveTo(-10, 0);
        phase.lineTo(10, 0);
        phase.lineTo(6, -4);
        phase.moveTo(10, 0);
        phase.lineTo(6, 4);

        Path claw = marks[1];
        for (int x = -6; x <= 6; x += 6) {
            int y = x == 0 ? -10 : -7;
            claw.moveTo(x - 3, 8);
            claw.quadTo(x + 3, 2, x + 1, y);
            claw.quadTo(x + 6, 0, x - 3, 8);
        }

        Path force = marks[2];
        force.addCircle(4, 0, 4, Path.Direction.CW);
        force.moveTo(-10, 0);
        force.lineTo(-3, 0);
        for (int side : new int[]{-1, 1}) {
            force.moveTo(-8, 4 * side);
            force.quadTo(3, 3 * side, 7, 9 * side);
        }

        Path blade = marks[3];
        blade.moveTo(-5, 3);
        blade.cubicTo(-1, -6, 3, -1, 9, -9);
        blade.cubicTo(7, 0, 0, -1, -2, 6);
        blade.close();
        blade.moveTo(-8, 1);
        blade.lineTo(-1, 8);
        blade.moveTo(-4, 5);
        blade.lineTo(-8, 9);

        Path wave = marks[4];
        wave.moveTo(-10, 3);
        wave.cubicTo(-3, 2, -3, -11, 9, -6);
        wave.cubicTo(-2, -6, 3, 7, 10, 1);
        wave.moveTo(-9, 7);
        wave.cubicTo(-3, 1, 2, 11, 9, 6);

        Path coil = marks[5];
        coil.moveTo(10, 2);
        for (int i = 0; i <= 76; ++i) {
            double a = i * .18, r = 10 - i * .119;
            coil.lineTo((float)(r * Math.cos(a)), (float)(r * Math.sin(a)));
        }
    }

    void draw(Canvas c, int slot, float x, float y, boolean acquired) {
        c.save();
        c.translate(x, y);
        pen.setStyle(Paint.Style.FILL);
        pen.setColor(acquired ? 0xff173633 : 0xff101311);
        c.drawCircle(0, 0, 15, pen);
        pen.setStyle(Paint.Style.STROKE);
        pen.setColor(acquired ? CompanionPage.GOLD : 0xff816542);
        pen.setStrokeWidth(.8f);
        c.drawCircle(0, 0, 14, pen);
        c.drawArc(-16, -16, 16, 16, 202, 136, false, pen);
        pen.setStrokeWidth(1.6f);
        pen.setColor(acquired ? CompanionPage.MINT : CompanionPage.MUTED);
        c.drawPath(marks[slot], pen);
        c.restore();
    }
}
