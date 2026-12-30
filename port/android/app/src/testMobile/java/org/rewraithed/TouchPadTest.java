package org.rewraithed;

import android.content.Intent;
import android.view.MotionEvent;
import android.view.View;
import java.util.ArrayList;

import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.Robolectric;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.RuntimeEnvironment;
import org.robolectric.annotation.Config;

import static android.view.MotionEvent.*;
import static org.junit.Assert.*;
import static org.robolectric.Shadows.shadowOf;

@RunWith(RobolectricTestRunner.class)
@Config(sdk = 34)
public class TouchPadTest {
    private TouchPad pad;
    private int mask;

    @Before public void layout() {
        pad = new TouchPad(RuntimeEnvironment.getApplication(), value -> mask = value);
        pad.layout(0, 0, 1600, 900);
    }

    // Design units at 2x scale. Non-consecutive IDs catch confusion with pointer indices.
    private void touch(int action, int... points) {
        int count = points.length / 3;
        PointerProperties[] ids = new PointerProperties[count];
        PointerCoords[] coords = new PointerCoords[count];
        for (int i = 0; i < count; ++i) {
            ids[i] = new PointerProperties();
            ids[i].id = points[3*i];
            coords[i] = new PointerCoords();
            coords[i].x = 2 * points[3*i+1];
            coords[i].y = 2 * points[3*i+2];
        }
        MotionEvent event = MotionEvent.obtain(0, 1, action, count, ids, coords,
                0, 0, 1, 1, 0, 0, 0, 0);
        assertTrue(pad.dispatchTouchEvent(event));
        event.recycle();
    }

    @Test public void diagonalAndJumpReleaseIndependently() {
        touch(ACTION_DOWN, 3, 89, 341);
        touch(ACTION_MOVE, 3, 129, 301);
        assertEquals(1 | 8, mask);
        touch(ACTION_POINTER_DOWN | (1 << ACTION_POINTER_INDEX_SHIFT), 3, 129, 301, 7, 703, 351);
        assertEquals(1 | 8 | 16, mask);
        touch(ACTION_POINTER_UP, 3, 129, 301, 7, 703, 351);
        assertEquals(16, mask);
        touch(ACTION_UP, 7, 703, 351);
        assertEquals(0, mask);
    }

    @Test public void hideCancelAndResizeClearHeldButtons() {
        touch(ACTION_DOWN, 4, 690, 148);
        assertEquals(512 | 2048, mask);
        touch(ACTION_POINTER_DOWN | (1 << ACTION_POINTER_INDEX_SHIFT), 4, 690, 148, 6, 760, 38);
        assertEquals(-1, mask);
        touch(ACTION_UP, 4, 690, 148);
        touch(ACTION_DOWN, 1, 703, 351);
        assertEquals(-1, mask); // The first tap only restores the overlay.
        touch(ACTION_UP, 1, 703, 351);
        touch(ACTION_DOWN, 1, 703, 351);
        assertEquals(16, mask);
        touch(ACTION_CANCEL, 1, 703, 351);
        assertEquals(-1, mask);
        touch(ACTION_DOWN, 1, 642, 284);
        assertEquals(64, mask);
        pad.layout(0, 0, 1280, 900);
        assertEquals(-1, mask);
    }

    @Test public void firstLaunchOpensDocumentPickerOnRequest() {
        StartActivity activity = Robolectric.buildActivity(StartActivity.class).setup().get();
        ArrayList<View> buttons = new ArrayList<>();
        activity.getWindow().getDecorView().findViewsWithText(buttons, "Choose disc image", View.FIND_VIEWS_WITH_TEXT);
        assertEquals(1, buttons.size());
        buttons.get(0).performClick();
        Intent intent = shadowOf(activity).getNextStartedActivityForResult().intent;
        assertEquals(Intent.ACTION_OPEN_DOCUMENT, intent.getAction());
        assertTrue(intent.hasCategory(Intent.CATEGORY_OPENABLE));
    }
}
