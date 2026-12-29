package org.rewraithed;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Typeface;
import android.os.SystemClock;
import android.view.View;

/** A curved blade with a travelling vein of light, in a 212 by 60 viewport. */
final class ReaverView extends View {
    private static final String[] BLADES = {"Deactivated", "Spectral", "Material", "Sunlight",
            "Water", "Stone", "Fire", "Spirit", "Sound"};
    private static final int[] TINTS = {0xffacb9b8, 0xff78eed1, 0xff99caff, 0xffffe582,
            0xff68daff, 0xffdfb48b, 0xffff8652, 0xffcea5ff, 0xffecc0df};
    private final Paint ink = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Path blade = new Path(), vein = new Path(), guard = new Path();
    private int form = -2, tint;
    private String label;

    ReaverView(Context context) {
        super(context);
        ink.setTextAlign(Paint.Align.CENTER);
        ink.setTypeface(Typeface.create("serif", Typeface.BOLD));
        ink.setTextSize(13);
        ink.setStrokeJoin(Paint.Join.ROUND);
        blade.moveTo(41, 12);
        blade.cubicTo(72, -3, 83, 29, 114, 13);
        blade.cubicTo(145, -2, 159, 27, 207, 10);
        blade.cubicTo(167, 40, 145, 8, 118, 24);
        blade.cubicTo(85, 43, 74, 12, 41, 26);
        blade.close();
        guard.moveTo(31, 18);
        guard.quadTo(43, 16, 29, 2);
        guard.quadTo(51, 8, 45, 19);
        guard.quadTo(51, 30, 29, 36);
        guard.quadTo(43, 22, 31, 20);
        guard.close();
    }

    void setForm(int id) {
        form = id;
        boolean known = id >= 0 && id < BLADES.length;
        tint = known ? TINTS[id] : 0xffbeaa83;
        label = id < 0 ? "" : known ? BLADES[id] + " Reaver" : "Reaver Form " + id;
        setContentDescription(form < 0 ? null : label);
        invalidate();
    }

    private final Paint collectionInk = new Paint(Paint.ANTI_ALIAS_FLAG);

    void drawUnlocked(Canvas c, int abilities) {
        Paint pen = collectionInk;
        pen.setTextAlign(Paint.Align.CENTER);
        pen.setTypeface(CompanionPage.TITLE);
        pen.setTextSize(15);
        int count = 0;
        // The forge flags follow REAVER_BIT in uncut_reaver.h. Picking up
        // the base weapon grants both realm forms, including on debug starts.
        for (int id = 1; id < BLADES.length; id++) {
            if ((abilities & 8) == 0) break;
            if (id > 2 && (abilities & (1 << (id + 9))) == 0) continue;
            float x = 60 + (count % 2) * 119, y = 206 + (count / 2) * 36;
            c.save();
            c.translate(x - 43, y - 7);
            c.scale(.41f, .41f);
            pen.setColor(TINTS[id]);
            c.drawPath(blade, pen);
            pen.setColor(CompanionPage.GOLD);
            c.drawPath(guard, pen);
            c.drawRect(5, 16, 40, 22, pen);
            c.restore();
            pen.setColor(TINTS[id]);
            c.drawText(BLADES[id], x, y + 20, pen);
            count++;
        }
        if (count == 0) {
            pen.setColor(CompanionPage.MUTED);
            c.drawText("None yet", 120, 262, pen);
        }
    }

    private final int[] combatState = new int[8];
    private String enemy = "", weapon = "", action = "";

    private static String objectName(int low, int high) {
        StringBuilder name = new StringBuilder();
        long bytes = (low & 0xffffffffL) | ((long)high << 32);
        for (int i = 0; i < 8; ++i, bytes >>>= 8) {
            char ch = (char)(bytes & 255);
            if (ch == 0) break;
            if (Character.isLetterOrDigit(ch))
                name.append(i == 0 ? Character.toUpperCase(ch) : Character.toLowerCase(ch));
        }
        switch (name.toString()) {
            case "Wallcr": return "Zephonim";
            case "Lstaff": return "Staff";
            default: return name.toString();
        }
    }

    void combat(int[] player) {
        int i = 0;
        while (i < combatState.length && player[25 + i] == combatState[i]) ++i;
        if (i == combatState.length) return;
        System.arraycopy(player, 25, combatState, 0, combatState.length);
        enemy = objectName(player[25], player[26]);
        weapon = player[30] != 0 ? "Soul Reaver" : objectName(player[27], player[28]);
        switch (player[29]) {
            case 0x1000002: action = "Grab"; break;
            case 0x100000a: action = "Impale"; break;
            case 0x1000018: action = "Ignite"; break;
            case 0x1000023: action = "Reaver strike"; break;
            case 0x800010: action = player[30] == 1 ? "Projectile" : "Throw"; break;
            case 0x80000: action = "Force"; break;
            default: action = "";
        }
        invalidate();
    }

    private boolean hasCombat() {
        return !enemy.isEmpty() || (!weapon.isEmpty() && combatState[5] == 0);
    }

    private void drawCombat(Canvas c) {
        ink.setStyle(Paint.Style.FILL);
        ink.setTextSize(11);
        ink.setColor(0xffd5b67b);
        c.drawText("WEAPON", 68, 29, ink);
        ink.setColor(0xfff1e8cb);
        ink.setTextSize(15);
        c.drawText(weapon.isEmpty() ? "Claws" : weapon, 68, 49, ink);
        if (!enemy.isEmpty()) {
            int max = combatState[7];
            c.drawText(enemy, 432, max > 0 ? 21 : 30, ink);
            if (max > 0) {
                float hp = Math.max(0, Math.min(1, (float)combatState[6] / max));
                ink.setColor(0xffb7905b);
                c.drawRoundRect(378, 26, 486, 34, 4, 4, ink);
                ink.setColor(0xff250e12);
                c.drawRoundRect(379, 27, 485, 33, 3, 3, ink);
                ink.setColor(0xffcc4141);
                c.drawRoundRect(380, 28, 380 + 104 * hp, 32, 2, 2, ink);
                ink.setColor(0xffff9280);
                c.drawRect(380, 28, 380 + 104 * hp, 29, ink);
            }
            if (!action.isEmpty()) {
                ink.setColor(0xffd5b67b);
                ink.setTextSize(10);
                c.drawText("HOLD ATTACK", 432, 48, ink);
                ink.setColor(0xfff1e8cb);
                ink.setTextSize(14);
                c.drawText(action, 432, 64, ink);
            }
        }
        ink.setTextSize(13);
    }

    @Override protected void onDraw(Canvas c) {
        float scale = Math.min(getWidth() / 500f, getHeight() / 73f);
        c.save();
        c.translate((getWidth() - 500 * scale) / 2, (getHeight() - 73 * scale) / 2);
        c.scale(scale, scale);
        ink.setStrokeWidth(.8f);
        ink.setColor(0xff967649);
        c.drawLine(4, 2, 496, 2, ink);
        // Keep the panel in the layout while waiting for player data.
        if (form == -2) {
            c.restore();
            return;
        }
        if (form == -1 || hasCombat()) {
            drawCombat(c);
        } else {
            for (int side = 0; side < 2; ++side) {
                c.save();
                if (side == 1) c.scale(-1, 1, 250, 0);
                c.drawLine(22, 32, 122, 32, ink);
                c.drawLine(58, 35, 122, 32, ink);
                c.rotate(45, 122, 32);
                ink.setStyle(Paint.Style.FILL);
                c.drawRect(119, 29, 125, 35, ink);
                c.restore();
            }
        }
        if (form < 0) {
            c.restore();
            return;
        }
        c.translate(144, 7);
        boolean active = form > 0;
        double phase = SystemClock.uptimeMillis() % 2400 * Math.PI / 1200;
        ink.setStyle(Paint.Style.STROKE);
        ink.setColor(tint);
        if (active) {
            for (int i = 3; i > 0; --i) {
                ink.setStrokeWidth(5 * i);
                ink.setAlpha(23 + (int)(9 * Math.sin(phase)));
                c.drawPath(blade, ink);
            }
        }
        ink.setStyle(Paint.Style.FILL);
        ink.setAlpha(active ? 155 : form == 0 ? 50 : 13);
        c.drawPath(blade, ink);
        ink.setStyle(Paint.Style.STROKE);
        ink.setStrokeWidth(1);
        ink.setAlpha(active ? 255 : 140);
        c.drawPath(blade, ink);
        if (active) {
            c.save();
            c.clipPath(blade);
            vein.rewind();
            for (int x = 40; x <= 208; x += 2) {
                float y = 18 + (float)(4.6 * Math.sin((x - 76) * .072)
                        + 2.4 * Math.sin(x * .15 - phase * 2));
                if (x == 40) vein.moveTo(x, y);
                else vein.lineTo(x, y);
            }
            ink.setStrokeWidth(2);
            ink.setColor(0xffefffff);
            c.drawPath(vein, ink);
            c.restore();
            // The alternate forms share the same blade but shed different particles.
            for (int i = 0; i < 13; ++i) {
                double t = (phase / (2 * Math.PI) + i * .38197) % 1;
                float x = 46 + (float)t * 148;
                float y = 16 + (float)(Math.sin(i * 43 + phase) * 11);
                ink.setColor(i % 3 == 0 ? 0xffffffff : tint);
                ink.setAlpha((int)(220 * Math.sin(t * Math.PI)));
                switch (form) {
                    case 3: // Sunlight
                        c.drawLine(x, y - 3, x, y + 3, ink);
                        c.drawLine(x - 2, y, x + 2, y, ink);
                        break;
                    case 4: // Water
                        c.drawCircle(x, y, 1 + (i % 3), ink);
                        break;
                    case 5: // Stone
                        c.drawRect(x - 1, y - 1, x + 1, y + 1, ink);
                        break;
                    case 6: // Fire
                        c.drawLine(x, y, x + 3, y - 6, ink);
                        break;
                    case 7: // Spirit
                        c.drawArc(x - 6, y - 4, x + 6, y + 4, 195, 115, false, ink);
                        break;
                    case 8: // Sound
                        float amplitude = (float)Math.sin(t * Math.PI * 6) * 7;
                        c.drawLine(x, 18 - amplitude, x, 18 + amplitude, ink);
                        break;
                    default:
                        c.drawLine(x, y, x + 3, y - 1, ink);
                }
            }
        }
        ink.setColor(0xffdab375);
        ink.setStrokeWidth(4);
        c.drawLine(7, 19, 39, 19, ink);
        ink.setStyle(Paint.Style.FILL);
        c.drawPath(guard, ink);
        c.drawCircle(8, 19, 4, ink);
        ink.setColor(0xff241c14);
        ink.setStrokeWidth(1.6f);
        for (int x = 13; x < 34; x += 4) c.drawLine(x, 17, x - 1, 21, ink);
        c.drawCircle(41, 19, 5, ink);
        ink.setColor(tint);
        c.drawCircle(41, 19, 3, ink);
        c.drawText(label, 106, 52, ink);
        c.restore();
        if (active) postInvalidateDelayed(40);
    }
}
