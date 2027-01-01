package org.rewraithed;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.view.MotionEvent;

import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.RuntimeEnvironment;
import org.robolectric.annotation.Config;

import java.util.ArrayList;
import java.util.List;

import static org.junit.Assert.*;

@RunWith(RobolectricTestRunner.class)
@Config(sdk = 34)
public class RoomMapTest {
    private final int[] player = new int[RoomMap.PLAYER_WORDS];
    private RoomMap map;
    private boolean closed;
    private int requests;

    @Before public void setup() {
        // One exit west of the player and one Force Glyph above and to the east.
        player[0] = 1;
        player[9] = 7;
        player[40] = 1;
        player[41] = 1;
        player[42] = 300;
        player[44] = 2000;
        player[45] = 2;
        map = new RoomMap(RuntimeEnvironment.getApplication(), () -> closed = true, request -> {
            if (request) ++requests;
            return new int[]{7, 1, 0, 1, 12, -300, 0, 0, 0, 0, 0, 0};
        });
        map.layout(0, 0, 1000, 1090);
        map.followPlayer();
        assertTrue(map.update(player));
    }

    private void tap(int x, int y) {
        for (int action : new int[]{MotionEvent.ACTION_DOWN, MotionEvent.ACTION_UP}) {
            MotionEvent event = MotionEvent.obtain(0, 1, action, 2*x, 2*y, 0);
            assertTrue(map.dispatchTouchEvent(event));
            event.recycle();
        }
    }

    private boolean shows(String label) {
        List<String> labels = new ArrayList<>();
        map.drawPage(new Canvas() {
            @Override public void drawText(String text, float x, float y, Paint paint) {
                labels.add(text);
            }
        });
        return labels.stream().anyMatch(text -> text.contains(label));
    }

    @Test public void pickupDisappearsWithoutMovingOrReloadingTerrain() {
        tap(398, 250);
        assertTrue(shows("Force Glyph"));
        assertTrue(shows("Above"));
        assertFalse(map.update(player));
        player[41] = 0;
        assertTrue(map.update(player));
        assertFalse(shows("Force Glyph"));
        assertEquals(1, requests);
        tap(102, 250);
        assertTrue(shows("Exit to Passage"));
    }

    @Test public void heightFilterRespectsPlayerElevation() {
        tap(350, 520);
        assertTrue(shows("Near height"));
        tap(398, 250);
        assertFalse(shows("Force Glyph"));
        player[38] = 2000;
        assertTrue(map.update(player));
        tap(398, 250);
        assertTrue(shows("Force Glyph"));
        assertFalse(shows("Above"));
    }

    @Test public void mapClearsDuringLoadingAndBackStillWorks() {
        player[40] = 0;
        assertTrue(map.update(player));
        assertTrue(shows("Waiting for terrain"));
        tap(50, 25);
        assertTrue(closed);
    }
}
