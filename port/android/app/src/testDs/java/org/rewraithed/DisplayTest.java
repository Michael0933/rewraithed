package org.rewraithed;

import android.hardware.display.DisplayManager;
import android.view.Display;
import android.view.View;
import android.widget.CheckBox;
import android.widget.GridLayout;

import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.RuntimeEnvironment;
import org.robolectric.annotation.Config;
import org.robolectric.annotation.Implementation;
import org.robolectric.annotation.Implements;
import org.robolectric.shadows.ShadowDisplayManager;
import org.robolectric.util.ReflectionHelpers;
import org.robolectric.util.ReflectionHelpers.ClassParameter;

import static org.junit.Assert.*;
import static org.robolectric.Shadows.shadowOf;

@RunWith(RobolectricTestRunner.class)
@Config(sdk = 34)
public class DisplayTest {
    @Implements(ThorPanel.class)
    public static class PanelShadow {
        static int request;
        @Implementation protected static void selectGlyph(int index) { request = index; }
    }

    @Test @Config(shadows = PanelShadow.class)
    public void spiralCastsShiftWithoutMovingTheWheel() {
        GlyphWheel wheel = new GlyphWheel(RuntimeEnvironment.getApplication(), null);
        ReflectionHelpers.setField(wheel, "owned", 0x7f);
        ReflectionHelpers.setField(wheel, "usable", 0x7f);
        wheel.swipe(-1); // Shift to Force
        PanelShadow.request = 0;
        wheel.shift();
        assertEquals(-7, PanelShadow.request);
        assertEquals(0, (int)ReflectionHelpers.getField(wheel, "focused"));
        wheel.tap(105, 90);
        assertEquals(-1, PanelShadow.request); // Center tap still casts Force
    }

    @Test public void glyphWheelFollowsNativeOrderAndSkipsLockedGlyphs() {
        GlyphWheel wheel = new GlyphWheel(RuntimeEnvironment.getApplication(), null);
        // Supply a cached icon so update doesn't call the native texture reader.
        android.graphics.Bitmap[] icons = ReflectionHelpers.getField(wheel, "icons");
        icons[0] = android.graphics.Bitmap.createBitmap(1, 1, android.graphics.Bitmap.Config.ARGB_8888);
        int[] player = new int[RoomMap.PLAYER_WORDS];
        player[0] = 1;
        player[8] = 0xff << 18;
        int[] uncut = {6, 2, 4, 5, 1, 3, 8, 7};
        System.arraycopy(uncut, 0, player, RoomMap.GLYPH_ORDER, uncut.length);
        wheel.update(player);
        assertEquals(7, wheel.collectibleCount());
        for (int i = 0; i < uncut.length; ++i) {
            assertEquals(uncut[i] - 1, wheel.glyphAt(i));
            wheel.swipe(-1);
            assertEquals(uncut[i] - 1, (int)ReflectionHelpers.getField(wheel, "focused"));
        }
        player[8] = 0x7f << 18; // Spirit locked
        wheel.update(player);
        wheel.swipe(1);
        assertEquals(2, (int)ReflectionHelpers.getField(wheel, "focused")); // Sound
        wheel.swipe(-1);
        assertEquals(6, (int)ReflectionHelpers.getField(wheel, "focused")); // Shift

        int[] retail = {1, 2, 3, 4, 5, 6, 7, 0};
        System.arraycopy(retail, 0, player, RoomMap.GLYPH_ORDER, retail.length);
        wheel.update(player);
        assertEquals(6, wheel.collectibleCount());
        wheel.swipe(-1);
        assertEquals(0, (int)ReflectionHelpers.getField(wheel, "focused")); // Force
    }

    @Test public void timeAndReputationAreOptInAndSurvivePanelRecreation() {
        int id = ShadowDisplayManager.addDisplay("w1240dp-h1080dp");
        try {
            android.app.Application context = RuntimeEnvironment.getApplication();
            Display display = context.getSystemService(DisplayManager.class).getDisplay(id);
            ThorPanel panel = new ThorPanel(context, display, new Journey());
            panel.create();
            View info = ReflectionHelpers.getField(panel, "worldInfo");
            GridLayout actions = ReflectionHelpers.getField(panel, "logActions");
            CheckBox health = (CheckBox) actions.getChildAt(0);
            CheckBox time = (CheckBox) actions.getChildAt(1);
            CheckBox reputation = (CheckBox) actions.getChildAt(2);
            CheckBox lighting = (CheckBox) actions.getChildAt(3);
            assertFalse(lighting.isChecked());
            lighting.performClick();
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
            lighting = ReflectionHelpers.getField(panel, "analogLighting");
            assertTrue(lighting.isChecked());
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
