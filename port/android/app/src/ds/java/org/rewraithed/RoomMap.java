package org.rewraithed;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Typeface;
import android.view.MotionEvent;
import android.view.ScaleGestureDetector;

/** Local terrain survey. North is world +Y. See room_map.c for the snapshot format. */
final class RoomMap extends CompanionPage {
    private static native int[] readGeometry(boolean request);
    interface GeometrySource { int[] read(boolean request); }
    private final GeometrySource geometry;
    private static final float CX = 250, CY = 250, TOP = 50, BOTTOM = 460;
    private static final int LOW = 0xff1d4346, FLOOR = 0xff29625c, HIGH = 0xff426e65;
    private final Runnable close;
    private final ScaleGestureDetector pinch;
    private final Path walls = new Path();
    private final Layer adjacent = new Layer(0xff1a292b), low = new Layer(LOW);
    private final Layer floor = new Layer(FLOOR), high = new Layer(HIGH);
    private final Path arrow = new Path();
    // Packed local x, y, z and type after the live player fields (panel_state.h).
    private static final int PICKUP_COUNT = 41, PICKUPS = 42, MAX_PICKUPS = 32;
    static final int TIME_OF_DAY = PICKUPS + 4 * MAX_PICKUPS;
    static final int HUMAN_OPINION = TIME_OF_DAY + 1;
    static final int GLYPH_ORDER = HUMAN_OPINION + 1;
    static final int WARP = GLYPH_ORDER + 8;
    static final int PLAYER_WORDS = WARP + 3;
    private static final String[] PICKUP_NAMES = {
        "Health piece", "Eldritch energy upgrade", "Force Glyph", "Stone Glyph",
        "Sound Glyph", "Water Glyph", "Fire Glyph", "Sunlight Glyph", null, "Spirit Glyph"
    };
    private final int[] pickups = new int[MAX_PICKUPS * 4];
    private int pickupCount, playerZ, selectedPickup = -1;
    private final Path heart = new Path(), crystal = new Path(), star = new Path();
    private int[] data;
    private String[] exits = new String[0];
    private String hint = "";
    private int room, realm, generation, streams, altitude, facing;
    private float px, py, centerX, centerY, homeX, homeY, fit, zoom;
    private float downX, downY, lastX, lastY;
    private boolean dragging, multi, follow, slice, waiting;
    private int selected = -1;
    private final float[] trail = new float[128];
    private int trailSize, trailHead;

    // Group geometry by height so the floor nearest Raziel draws last.
    private static final class Layer {
        final Path outline = new Path();
        final int base;
        int size;
        float[] vertices = new float[384];
        int[] colors = new int[192];

        Layer(int color) { base = color; }
        void clear() { outline.rewind(); size = 0; }

        void add(int[] data, int i) {
            if (size + 3 > colors.length) {
                vertices = java.util.Arrays.copyOf(vertices, vertices.length * 2);
                colors = java.util.Arrays.copyOf(colors, colors.length * 2);
            }
            for (int n = 0; n < 3; ++n) {
                int x = data[i + n*2], y = data[i + n*2 + 1];
                if (n == 0) outline.moveTo(x, y);
                else outline.lineTo(x, y);
                vertices[2*size] = x;
                vertices[2*size+1] = y;
                int light = (data[i+9] >>> (8*n)) & 255;
                int shade = Math.min(base == FLOOR ? 54 : 26, light * 2 / 5);
                colors[size++] = base + shade * 0x010101;
            }
            outline.close();
        }
    }

    RoomMap(Context context, Runnable close) {
        this(context, close, RoomMap::readGeometry);
    }

    RoomMap(Context context, Runnable close, GeometrySource geometry) {
        super(context, 545);
        this.geometry = geometry;
        this.close = close;
        heart.moveTo(0, 7);
        heart.cubicTo(-17, -4, -5, -12, 0, -5);
        heart.cubicTo(5, -12, 17, -4, 0, 7);
        heart.close();
        crystal.moveTo(0, -9);
        crystal.lineTo(5, 0);
        crystal.lineTo(0, 9);
        crystal.lineTo(-5, 0);
        crystal.close();
        for (int i = 0; i < 8; ++i) {
            double angle = i * Math.PI / 4;
            float radius = i % 2 == 0 ? 9 : 4;
            float x = radius * (float)Math.cos(angle), y = radius * (float)Math.sin(angle);
            if (i == 0) star.moveTo(x, y); else star.lineTo(x, y);
        }
        star.close();
        arrow.moveTo(0, 10);
        arrow.lineTo(-7, -8);
        arrow.lineTo(0, -5);
        arrow.lineTo(7, -8);
        arrow.close();
        pinch = new ScaleGestureDetector(context, new ScaleGestureDetector.SimpleOnScaleGestureListener() {
            @Override public boolean onScale(ScaleGestureDetector d) {
                magnify(d.getScaleFactor(), pageX(d.getFocusX()), pageY(d.getFocusY()));
                return true;
            }
        });
    }

    private void reset() {
        streams = 0;
        realm = 0;
        data = null;
        follow = true;
        slice = false;
        pickupCount = 0;
        selectedPickup = -1;
        selected = -1;
        invalidate();
    }

    boolean update(int[] state) {
        if (state[0] == 0 || state[40] == 0) {
            if (realm == 0) return false;
            reset();
            return true;
        }
        boolean changed = room != state[9] || realm != state[0] || generation != state[23];
        boolean request = changed || streams != state[40];
        if (changed) {
            room = state[9];
            realm = state[0];
            generation = state[23];
            data = null;
            selectedPickup = -1;
            trailSize = trailHead = 0;
            selected = -1;
        }
        streams = state[40];
        boolean moved = px != state[36] || py != state[37] || facing != state[39];
        // The player can collect a pickup without moving or changing rooms.
        int count = state[PICKUP_COUNT];
        boolean newPickups = count != pickupCount;
        for (int i = 0; i < count * 4 && !newPickups; ++i)
            newPickups = pickups[i] != state[PICKUPS + i];
        if (newPickups) {
            pickupCount = count;
            System.arraycopy(state, PICKUPS, pickups, 0, count * 4);
            selectedPickup = -1;
        }
        moved |= newPickups || (count > 0 && playerZ != state[38]);
        playerZ = state[38];
        if (selectedPickup >= 0 && !atHeight(selectedPickup)) selectedPickup = -1;
        px = state[36];
        py = state[37];
        facing = state[39];
        int last = (trailHead + trail.length - 2) % trail.length;
        if (trailSize == 0 || Math.hypot(px - trail[last], py - trail[last+1]) > 220) {
            trail[trailHead] = px;
            trail[trailHead+1] = py;
            trailHead = (trailHead+2) % trail.length;
            trailSize = Math.min(trail.length, trailSize+2);
        }
        if (follow) { centerX = px; centerY = py; }
        if (request) waiting = true;
        boolean rebuild = Math.abs(state[38] - altitude) > 500;
        if (waiting) {
            int[] next = geometry.read(request);
            if (next != null && (next[0] != room || next[1] != realm || next[2] != generation)) {
                // A stream change can land between the two native reads.
                streams = 0;
            } else if (next != null) {
                boolean first = data == null;
                data = next;
                waiting = false;
                rebuild = true;
                exits = new String[data[3]];
                for (int i = 0; i < exits.length; i++) {
                    StringBuilder label = new StringBuilder();
                    for (int j = 0; j < 16; j++) {
                        int ch = (data[8 + 7*i + j/4] >>> (8 * (j%4))) & 255;
                        if (ch < 32 || ch > 126 || ch == ',') break;
                        label.append((char)ch);
                    }
                    exits[i] = label.length() == 0 ? "Passage" : label.toString();
                }
                if (selected >= exits.length) selected = -1;
                hint = exits.length == 0 ? "Drag to pan   \u00b7   Pinch to zoom"
                        : "Drag to pan   \u00b7   Pinch to zoom   \u00b7   Tap a diamond for exits";
                if (first) measureRoom();
            }
        }
        if (rebuild && data != null) {
            altitude = state[38];
            buildPaths();
        }
        if (!request && !moved && !rebuild) return false;
        invalidate();
        return true;
    }

    private void measureRoom() {
        float l = px, r = px, b = py, t = py;
        int start = 5 + exits.length * 7;
        for (int i = 5; i < data[4]; i += (i < start ? 7 : 10)) {
            if (i >= start && data[i+9] < 0) continue;
            int pairs = i < start ? 1 : 3;
            for (int j = i; j < i + pairs * 2; j += 2) {
                l = Math.min(l, data[j]); r = Math.max(r, data[j]);
                b = Math.min(b, data[j+1]); t = Math.max(t, data[j+1]);
            }
        }
        homeX = (l + r) / 2;
        homeY = (t + b) / 2;
        fit = Math.min(425 / Math.max(1000, r-l), 365 / Math.max(1000, t-b));
        if (follow) followPlayer();
        else frameRoom();
    }

    void followPlayer() {
        follow = true;
        centerX = px;
        centerY = py;
        zoom = fit * 1.35f;
        selected = selectedPickup = -1;
        invalidate();
    }

    // The dashboard shares the survey and trail with the expanded view.
    void drawPreview(Canvas c, float top, float bottom) {
        if (data == null) {
            text(c, "Waiting for terrain", CX, (top + bottom) / 2 + 5, 14, MUTED, TITLE);
            return;
        }
        c.save();
        c.clipRect(5, top, 495, bottom);
        c.translate(0, (top + bottom) / 2 - CY);
        survey(c, CY - 245, CY + 245);
        c.restore();
    }

    private void frameRoom() {
        centerX = homeX; centerY = homeY;
        zoom = fit;
        follow = false;
        selected = selectedPickup = -1;
    }

    private void buildPaths() {
        adjacent.clear(); low.clear(); floor.clear(); high.clear(); walls.rewind();
        for (int i = 5 + exits.length * 7; i < data.length; i += 10) {
            if (data[i+9] < 0) {
                cutWall(i, altitude + 400);
                continue;
            }
            int dz = (data[i+6] + data[i+7] + data[i+8]) / 3 - altitude;
            if (slice && Math.abs(dz) > 1500) continue;
            Layer layer = i >= data[4] ? adjacent : dz < -1100 ? low : dz > 1100 ? high : floor;
            layer.add(data, i);
        }
    }

    private void cutWall(int i, int z) {
        boolean first = true;
        for (int a = 0; a < 3; ++a) {
            int b = (a+1) % 3;
            int za = data[i+6+a], zb = data[i+6+b];
            if ((za < z) == (zb < z)) continue;
            float t = (float)(z-za) / (zb-za);
            float x = data[i+2*a] * (1-t) + data[i+2*b] * t;
            float y = data[i+2*a+1] * (1-t) + data[i+2*b+1] * t;
            if (first) walls.moveTo(x, y);
            else walls.lineTo(x, y);
            first = false;
        }
    }

    private void magnify(float amount, float x, float y) {
        if (data == null) return;
        float next = Math.max(fit * .3f, Math.min(fit * 10, zoom * amount));
        if (!follow) {
            centerX += (x - CX) * (1/zoom - 1/next);
            centerY -= (y - CY) * (1/zoom - 1/next);
        }
        zoom = next;
        invalidate();
    }

    private float sx(float x) { return CX + (x - centerX) * zoom; }
    private float sy(float y) { return CY - (y - centerY) * zoom; }

    @Override public boolean onTouchEvent(MotionEvent event) {
        pinch.onTouchEvent(event);
        float x = pageX(event.getX()), y = pageY(event.getY());
        switch (event.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
                downX = lastX = x; downY = lastY = y;
                multi = dragging = false;
                break;
            case MotionEvent.ACTION_POINTER_DOWN:
                multi = true;
                break;
            case MotionEvent.ACTION_MOVE:
                if (multi || data == null || downY < TOP || downY > BOTTOM) break;
                if (!dragging && Math.hypot(x - downX, y - downY) < 4) break;
                dragging = true;
                follow = false;
                centerX -= (x - lastX) / zoom;
                centerY += (y - lastY) / zoom;
                lastX = x; lastY = y;
                invalidate();
                break;
            case MotionEvent.ACTION_UP:
                if (!multi && !dragging && Math.hypot(x-downX, y-downY) < 14) {
                    tap(x, y);
                    performClick();
                }
                break;
        }
        return true;
    }

    @Override void tap(float x, float y) {
        if (y < 58 && x < 110) { close.run(); return; }
        if (data == null) return;
        if (y >= 495) {
            if (x < 74) magnify(1 / 1.5f, CX, CY);
            else if (x < 171) frameRoom();
            else if (x < 286) {
                follow = !follow;
                if (follow) {
                    centerX = px; centerY = py;
                    zoom = Math.max(zoom, fit * 1.35f);
                    selected = selectedPickup = -1;
                }
            } else if (x < 427) {
                slice = !slice;
                selectedPickup = -1;
                buildPaths();
            } else magnify(1.5f, CX, CY);
        } else if (y >= TOP && y <= BOTTOM) {
            double nearest = 23;
            int found = -1;
            for (int i = 0; i < exits.length; ++i) {
                int at = 5 + i * 7;
                double d = Math.hypot(sx(data[at]) - x, sy(data[at+1]) - y);
                if (d < nearest) { nearest = d; found = i; }
            }
            int pickup = -1;
            for (int i = 0; i < pickupCount; ++i) {
                if (!atHeight(i)) continue;
                double d = Math.hypot(sx(pickups[4*i]) - x, sy(pickups[4*i+1]) - y);
                if (d <= nearest) { nearest = d; pickup = i; }
            }
            selectedPickup = pickup == selectedPickup ? -1 : pickup;
            selected = pickup >= 0 || found == selected ? -1 : found;
        }
        invalidate();
    }

    private void terrain(Canvas c, Layer layer, int edge) {
        if (layer.size == 0) return;
        ink.setStyle(Paint.Style.STROKE);
        ink.setStrokeJoin(Paint.Join.ROUND);
        ink.setStrokeWidth(1.9f / zoom);
        ink.setColor(edge);
        c.drawPath(layer.outline, ink);
        ink.setStyle(Paint.Style.FILL);
        ink.setColor(layer.base);
        c.drawPath(layer.outline, ink);
        ink.setColor(0xffffffff);
        c.drawVertices(Canvas.VertexMode.TRIANGLES, layer.size * 2, layer.vertices, 0,
                null, 0, layer.colors, 0, null, 0, 0, ink);
    }

    private boolean atHeight(int i) {
        return !slice || Math.abs(pickups[4*i+2] - playerZ) <= 1500;
    }

    private void drawPickups(Canvas c) {
        for (int i = 0; i < pickupCount; ++i) {
            if (!atHeight(i)) continue;
            int type = pickups[i*4+3], dz = pickups[i*4+2] - playerZ;
            int color = type == 0 ? 0xffff717d : type == 1 ? 0xff67dbff : 0xffed9bff;
            c.save();
            c.translate(sx(pickups[4*i]), sy(pickups[4*i+1]));
            ink.setStyle(Paint.Style.FILL);
            ink.setColor(i == selectedPickup ? PAPER : 0x6606171a);
            c.drawCircle(0, 0, 13, ink);
            ink.setColor(0xff09171d);
            c.drawCircle(0, 0, 11, ink);
            ink.setColor(color);
            c.drawPath(type == 0 ? heart : type == 1 ? crystal : star, ink);
            ink.setColor(0xffefffff);
            c.drawCircle(type == 0 ? -4 : 0, type == 0 ? -3 : -1, 1.5f, ink);
            if (Math.abs(dz) > 1200) {
                float sign = dz > 0 ? -1 : 1;
                for (int pass = 0; pass < 2; ++pass) {
                    ink.setColor(pass == 0 ? DARK : GOLD);
                    ink.setStrokeWidth(pass == 0 ? 5 : 2);
                    c.drawLine(-5, sign*14, 0, sign*18, ink);
                    c.drawLine(0, sign*18, 5, sign*14, ink);
                }
            }
            c.restore();
        }
    }

    private void survey(Canvas c, float top, float bottom) {
        c.save();
        c.clipRect(5, top, 495, bottom);
        ink.setColor(0x70020c10);
        c.drawRect(5, top, 495, bottom, ink);
        float step = 1024 * zoom;
        while (step < 28) step *= 2;
        while (step > 56) step /= 2;
        for (float x = sx(0) % step; x < 500; x += step) line(c, x, top, x, bottom, 0x184d9187);
        for (float y = top + (sy(0) - top) % step; y < bottom; y += step) line(c, 5, y, 495, y, 0x184d9187);
        c.save();
        c.translate(CX, CY);
        c.scale(zoom, -zoom);
        c.translate(-centerX, -centerY);
        terrain(c, adjacent, 0xff58625a);
        terrain(c, low, 0xff578383);
        terrain(c, high, 0xffa4b899);
        terrain(c, floor, 0xff88dac1);
        ink.setStyle(Paint.Style.STROKE);
        ink.setStrokeWidth(3 / zoom);
        ink.setColor(0xc50a181a);
        c.drawPath(walls, ink);
        ink.setStrokeWidth(1 / zoom);
        ink.setColor(0xffdfcb99);
        c.drawPath(walls, ink);
        ink.setStyle(Paint.Style.FILL);
        c.restore();

        for (int n = 0; n < trailSize; n += 2) {
            int i = (trailHead - trailSize + n + trail.length) % trail.length;
            float x = sx(trail[i]), y = sy(trail[i+1]);
            ink.setColor(0x80102a2b);
            c.drawCircle(x, y, 2.2f, ink);
            ink.setColor(MINT);
            ink.setAlpha(80 + 170*n / trailSize);
            c.drawCircle(x, y, 1.6f, ink);
        }
        for (int i = 0; i < exits.length; i++) {
            int at = 5 + i*7;
            float x = sx(data[at]), y = sy(data[at+1]);
            ink.setColor(0xff141914);
            c.drawCircle(x, y, 8, ink);
            c.save();
            c.rotate(45, x, y);
            ink.setColor(selected == i ? PAPER : GOLD);
            c.drawRect(x-5, y-5, x+5, y+5, ink);
            c.restore();
            if (selected == i) {
                ink.setStyle(Paint.Style.STROKE);
                ink.setStrokeWidth(1);
                c.drawCircle(x, y, 11, ink);
                ink.setStyle(Paint.Style.FILL);
            }
        }
        drawPickups(c);
        c.save();
        c.translate(sx(px), sy(py));
        c.rotate(-facing * 360f / 4096);
        ink.setColor(0x4092ffda);
        c.drawCircle(0, 0, 15, ink);
        ink.setColor(0xff102122);
        c.drawCircle(0, 0, 11, ink);
        ink.setColor(MINT);
        c.drawPath(arrow, ink);
        c.restore();
        if (selected >= 0) {
            int at = 5 + selected * 7;
            float x = sx(data[at]), y = sy(data[at+1]);
            if (x >= 5 && x <= 495 && y >= TOP && y <= BOTTOM) {
                ink.setTextSize(12);
                ink.setTypeface(TITLE);
                float half = ink.measureText(exits[selected]) / 2 + 9;
                x = Math.max(8 + half, Math.min(492 - half, x));
                y += y < TOP + 44 ? 29 : -29;
                ink.setColor(0xf0121c1c);
                c.drawRoundRect(x-half, y-11, x+half, y+11, 4, 4, ink);
                text(c, exits[selected], x, y+4, 12, GOLD, TITLE);
            }
        }
        c.restore();
    }

    private void control(Canvas c, float l, float r, String title, boolean active) {
        ink.setStyle(Paint.Style.FILL);
        ink.setColor(active ? 0xff1a433c : 0xff101f21);
        c.drawRoundRect(l, 499, r, 544, 4, 4, ink);
        ink.setStyle(Paint.Style.STROKE);
        ink.setStrokeWidth(1);
        ink.setColor(active ? MINT : LINE);
        c.drawRoundRect(l, 499, r, 544, 4, 4, ink);
        text(c, title, (l+r)/2, 528, title.length() == 1 ? 25 : 17, active ? MINT : PAPER, TITLE);
    }

    @Override void drawPage(Canvas c) {
        if (data == null) text(c, "Waiting for terrain", CX, CY, 16, MUTED, TITLE);
        else survey(c, TOP, BOTTOM);
        ink.setStyle(Paint.Style.FILL);
        ink.setColor(0xe5101b1b);
        c.drawRect(5, 5, 495, 50, ink);
        text(c, "\u2039  Back", 56, 34, 19, GOLD, TITLE);
        text(c, "N", 462, 22, 14, GOLD, TITLE);
        line(c, 456, 42, 462, 27, GOLD);
        line(c, 468, 42, 462, 27, GOLD);
        line(c, 462, 28, 462, 44, GOLD);
        line(c, 5, TOP, 495, TOP, LINE);
        line(c, 5, BOTTOM, 495, BOTTOM, LINE);
        if (data != null) {
            String caption = pickupCount == 0 ? hint : "Tap a collectible or passage for details";
            if (selectedPickup >= 0) {
                int at = 4 * selectedPickup;
                int dz = pickups[at+2] - playerZ;
                caption = PICKUP_NAMES[pickups[at+3]] + (dz > 1200 ? "   \u2191  Above" :
                        dz < -1200 ? "   \u2193  Below" : "");
            } else if (selected >= 0) {
                int height = data[7 + selected*7] - altitude;
                caption = "Exit to " + exits[selected] + (height > 1800 ? "   \u2191  Above" :
                        height < -1800 ? "   \u2193  Below" : "");
            }
            ink.setColor(0xe5101b1b);
            c.drawRect(5, 460, 495, 495, ink);
            text(c, caption, CX, 483, 15, selected >= 0 || selectedPickup >= 0 ? GOLD : MUTED, TITLE);
        }
        control(c, 5, 70, "\u2212", false);
        control(c, 78, 167, "Fit", false);
        control(c, 175, 282, "Follow", follow);
        control(c, 290, 423, slice ? "Near height" : "All heights", slice);
        control(c, 431, 495, "+", false);
    }
}
