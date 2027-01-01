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

    @Test public void worldInfoFormatsTimeOfDayAndHumanOpinion() {
        assertEquals("", ThorPanel.formatTimeOfDay(-1));
        assertEquals("\u2600 06:30  Dawn", ThorPanel.formatTimeOfDay(630));
        assertEquals("\u2600 12:00  Day", ThorPanel.formatTimeOfDay(1200));
        assertEquals("\u263d 18:45  Dusk", ThorPanel.formatTimeOfDay(1845));
        assertEquals("\u263d 23:10  Night", ThorPanel.formatTimeOfDay(2310));
        assertEquals("\u263d 00:05  Night", ThorPanel.formatTimeOfDay(5));

        assertEquals("Humans: Worship (+12)", ThorPanel.formatHumanOpinion(12));
        assertEquals("Humans: Neutral (0)", ThorPanel.formatHumanOpinion(0));
        assertEquals("Humans: Hostile (-40)", ThorPanel.formatHumanOpinion(-40));
    }

    @Test public void eldritchReadoutHiddenUntilGlyphOrUpgradeCollected() {
        int[] player = new int[RoomMap.PLAYER_WORDS];
        assertFalse(SoulStatus.hasEldritchEnergy(player));
        player[0] = 1;
        assertFalse(SoulStatus.hasEldritchEnergy(player));
        player[6] = 1;
        assertTrue(SoulStatus.hasEldritchEnergy(player));
        player[6] = 0;
        player[35] = 1;
        assertTrue(SoulStatus.hasEldritchEnergy(player));
        player[0] = 0;
        assertFalse(SoulStatus.hasEldritchEnergy(player));
    }
}
