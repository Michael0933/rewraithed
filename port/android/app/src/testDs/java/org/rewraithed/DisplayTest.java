package org.rewraithed;

import android.hardware.display.DisplayManager;
import android.view.Display;

import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.RuntimeEnvironment;
import org.robolectric.annotation.Config;
import org.robolectric.shadows.ShadowDisplayManager;

import static org.junit.Assert.*;
import static org.robolectric.Shadows.shadowOf;

@RunWith(RobolectricTestRunner.class)
@Config(sdk = 34)
public class DisplayTest {
    @Test public void onlyActiveSecondaryThorScreenGetsThePanel() {
        DisplayManager manager = RuntimeEnvironment.getApplication().getSystemService(DisplayManager.class);
        int id = ShadowDisplayManager.addDisplay("w1240dp-h1080dp");
        try {
            Display display = manager.getDisplay(id);
            shadowOf(display).setState(Display.STATE_ON);
            shadowOf(display).setName("External monitor");
            assertFalse(GameActivity.isPanelDisplay(display, Display.DEFAULT_DISPLAY));
            shadowOf(display).setName("Screen-2");
            assertTrue(GameActivity.isPanelDisplay(display, Display.DEFAULT_DISPLAY));
            assertFalse(GameActivity.isPanelDisplay(display, id));
            shadowOf(display).setState(Display.STATE_OFF);
            assertFalse(GameActivity.isPanelDisplay(display, Display.DEFAULT_DISPLAY));
        } finally {
            ShadowDisplayManager.removeDisplay(id);
        }
    }
}
