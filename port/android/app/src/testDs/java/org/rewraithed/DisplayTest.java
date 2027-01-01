package org.rewraithed;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.hardware.display.DisplayManager;
import android.view.Display;
import android.view.View;
import android.widget.CheckBox;
import android.widget.LinearLayout;

import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.RuntimeEnvironment;
import org.robolectric.annotation.Config;
import org.robolectric.shadows.ShadowDisplayManager;
import org.robolectric.util.ReflectionHelpers;
import org.robolectric.util.ReflectionHelpers.ClassParameter;

import static org.junit.Assert.*;
import static org.robolectric.Shadows.shadowOf;

@RunWith(RobolectricTestRunner.class)
@Config(sdk = 34)
public class DisplayTest {
    @Test public void onlyAcquiredPowersAreDrawn() {
        Atlas atlas = new Atlas(RuntimeEnvironment.getApplication(), new Journey(),
                null, null, null, null, null, null);
        java.util.List<String> labels = new java.util.ArrayList<>();
        Canvas canvas = new Canvas() {
            @Override public void drawText(String text, float x, float y, Paint paint) {
                labels.add(text);
            }
        };
        atlas.drawAbilities(canvas, 0x40 | (1 << 15) | (1 << 25));
        assertEquals(java.util.List.of("None yet"), labels);
        labels.clear();
        atlas.drawAbilities(canvas, 0x2 | 0x80 | 0x200);
        assertEquals(java.util.List.of("Climb", "Possession", "Reaver+"), labels);
        labels.clear();
        atlas.drawAbilities(canvas, -1);
        assertEquals(java.util.List.of("Phase", "Climb", "Force", "Reaver", "Swim", "Constrict",
                "Possession", "Force+", "Reaver+"), labels);
    }

    @Test public void timeAndReputationAreOptInAndSurvivePanelRecreation() {
        int id = ShadowDisplayManager.addDisplay("w1240dp-h1080dp");
        try {
            android.app.Application context = RuntimeEnvironment.getApplication();
            Display display = context.getSystemService(DisplayManager.class).getDisplay(id);
            ThorPanel panel = new ThorPanel(context, display, new Journey());
            panel.create();
            View info = ReflectionHelpers.getField(panel, "worldInfo");
            LinearLayout actions = ReflectionHelpers.getField(panel, "logActions");
            CheckBox health = (CheckBox) actions.getChildAt(0);
            CheckBox time = (CheckBox) actions.getChildAt(1);
            CheckBox reputation = (CheckBox) actions.getChildAt(2);
            showLogs(panel, false);
            assertEquals(View.GONE, info.getVisibility());
            showLogs(panel, true);
            time.performClick();
            assertFalse(health.isChecked());
            assertEquals(View.GONE, info.getVisibility());
            showLogs(panel, false);
            assertEquals(View.VISIBLE, info.getVisibility());
            assertWorldLabels(panel, View.VISIBLE, View.GONE);
            showLogs(panel, true);
            reputation.performClick();
            showLogs(panel, false);
            assertWorldLabels(panel, View.VISIBLE, View.VISIBLE);
            showLogs(panel, true);
            time.performClick();
            showLogs(panel, false);
            assertWorldLabels(panel, View.GONE, View.VISIBLE);

            panel = new ThorPanel(context, display, new Journey());
            panel.create();
            info = ReflectionHelpers.getField(panel, "worldInfo");
            time = ReflectionHelpers.getField(panel, "showTime");
            reputation = ReflectionHelpers.getField(panel, "showReputation");
            assertFalse(time.isChecked());
            assertTrue(reputation.isChecked());
            showLogs(panel, true);
            assertEquals(View.GONE, info.getVisibility());
            reputation.performClick();
            showLogs(panel, false);
            assertEquals(View.GONE, info.getVisibility());
        } finally {
            ShadowDisplayManager.removeDisplay(id);
        }
    }

    private static void assertWorldLabels(ThorPanel panel, int time, int reputation) {
        View clock = ReflectionHelpers.getField(panel, "clockView");
        View humans = ReflectionHelpers.getField(panel, "reputationView");
        assertEquals(time, clock.getVisibility());
        assertEquals(reputation, humans.getVisibility());
    }

    private static void showLogs(ThorPanel panel, boolean logs) {
        ReflectionHelpers.callInstanceMethod(panel, "showLogs", ClassParameter.from(boolean.class, logs));
    }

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
