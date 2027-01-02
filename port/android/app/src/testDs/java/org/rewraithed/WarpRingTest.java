package org.rewraithed;

import android.graphics.Canvas;
import android.view.View;
import java.util.ArrayList;
import java.util.List;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.RuntimeEnvironment;
import org.robolectric.annotation.Config;
import static org.junit.Assert.*;

@RunWith(RobolectricTestRunner.class)
@Config(sdk = 34)
public class WarpRingTest {
    private final int[] state = new int[RoomMap.PLAYER_WORDS];
    private final List<Integer> commands = new ArrayList<>();
    private final List<Integer> drawn = new ArrayList<>();
    private final WarpRing ring = new WarpRing(RuntimeEnvironment.getApplication(),
            (c, gate, x, y) -> drawn.add(gate), commands::add);

    private void update(int count, int home, int current, int status) {
        state[33] = count;
        state[RoomMap.WARP] = current + 1;
        state[RoomMap.WARP + 1] = home;
        state[RoomMap.WARP + 2] = status;
        ring.update(state);
    }

    @Test public void showsHomeEvenWithoutUnlockBitAndSkipsItInBothEditions() {
        for (int count : new int[]{14, 16}) {
            update(count, 0, 1, 2);
            drawn.clear();
            ring.drawPage(new Canvas());
            assertTrue(drawn.contains(0));
            ring.tap(250 + 194 * (float)Math.sin(-2 * Math.PI / count),
                    156 + 103 * (float)Math.cos(-2 * Math.PI / count));
            assertTrue(commands.isEmpty());
            ring.swipe(-1);
            assertEquals(Integer.valueOf(count), commands.remove(0));
            update(count, 0, -1, 0);
            assertEquals(View.GONE, ring.getVisibility());
        }
    }

    @Test public void ignoresRepeatedInputAndStaleSnapshotsDuringTransition() {
        update(14, 0, 1, 2);
        ring.swipe(1);
        update(14, 0, 1, 2);
        ring.swipe(1);
        ring.tap(328, 379);
        update(14, 0, 2, 0);
        ring.swipe(-1);
        ring.tap(328, 379);
        assertEquals("[3]", commands.toString());
        ring.tap(172, 379);
        assertEquals("[3, 17]", commands.toString());
    }

    @Test public void lockedGateCannotTravelAndConfirmationNamesExactGate() {
        update(16, 5, 15, 1);
        ring.tap(328, 379);
        assertTrue(commands.isEmpty());
        update(16, 5, 15, 2);
        ring.tap(328, 379);
        assertEquals("[-16]", commands.toString());
    }

    @Test public void tappingDistantIconRequestsThatPreview() {
        update(14, 0, 1, 2);
        ring.tap(250, 53);
        assertEquals("[9]", commands.toString());
    }
}
