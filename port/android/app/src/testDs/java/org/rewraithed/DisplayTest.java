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
import org.robolectric.annotation.Implementation;
import org.robolectric.annotation.Implements;
import org.robolectric.shadows.ShadowDisplayManager;
import org.robolectric.util.ReflectionHelpers;

import static org.junit.Assert.*;
import static org.robolectric.Shadows.shadowOf;

@RunWith(RobolectricTestRunner.class)
@Config(sdk = 34)
public class DisplayTest {
    private static class Labels extends Canvas {
        final java.util.Map<String, android.graphics.PointF> positions = new java.util.LinkedHashMap<>();

        @Override public void drawText(String label, float x, float y, Paint paint) {
            positions.put(label, new android.graphics.PointF(x, y));
        }
    }

    @Test public void onlyAcquiredPowersAppearAndKeepTheirSlots() {
        Atlas atlas = new Atlas(RuntimeEnvironment.getApplication(), new Journey(),
                null, null, null, null, null);
        Labels full = new Labels();
        atlas.drawAbilities(full, -1);
        String[] powers = {"Phase", "Climb", "Force", "Reaver", "Swim", "Constrict",
                "Possession", "Force+", "Reaver+"};
        assertArrayEquals(powers, full.positions.keySet().toArray());
        assertEquals(9, new java.util.HashSet<>(full.positions.values()).size());
        for (int slot = 0; slot < powers.length; ++slot) {
            Labels one = new Labels();
            atlas.drawAbilities(one, 1 << (slot < 6 ? slot : slot + 1));
            String name = powers[slot];
            assertEquals(java.util.Collections.singletonMap(name, full.positions.get(name)), one.positions);
        }
        Labels none = new Labels();
        atlas.drawAbilities(none, 0x40 | (1 << 15) | (1 << 25));
        assertArrayEquals(new String[]{"None yet"}, none.positions.keySet().toArray());
    }

    @Test public void reaversKeepTheirSlotsAcrossUnlocks() {
        ReaverView blades = new ReaverView(RuntimeEnvironment.getApplication());
        Labels full = new Labels(), early = new Labels();
        blades.drawUnlocked(full, -1);
        blades.drawUnlocked(early, 8 | (1 << 17));
        assertArrayEquals(new String[]{"Spectral", "Material", "Sound"}, early.positions.keySet().toArray());
        early.positions.forEach((name, point) -> assertEquals(full.positions.get(name), point));
    }

    @Test public void journalTracksUncutPowersAndClearsOnLoad() {
        Journey journey = new Journey();
        int[] player = new int[RoomMap.PLAYER_WORDS];
        player[0] = 1;
        journey.record(player, "room\nregion");
        player[8] = 0x3c0 | (1 << 17);
        journey.record(player, "room\nregion");
        assertEquals(0x380, journey.route.get(0).powers);
        player[23]++;
        player[0] = 0;
        journey.record(player, "");
        assertEquals(0, journey.abilities);
    }

    @Test public void tabsStayAvailableOnCoverInSubmenusAndDuringPlay() {
        int id = ShadowDisplayManager.addDisplay("w1240dp-h1080dp");
        try {
            android.app.Application context = RuntimeEnvironment.getApplication();
            Display display = context.getSystemService(DisplayManager.class).getDisplay(id);
            ThorPanel panel = new ThorPanel(context, display, new Journey());
            panel.create();
            JournalCover cover = ReflectionHelpers.getField(panel, "cover");
            View optionsTab = ReflectionHelpers.getField(panel, "optionsTab");
            View mapTab = ReflectionHelpers.getField(panel, "mapTab");
            View collectiblesTab = ReflectionHelpers.getField(panel, "collectiblesTab");
            View options = ReflectionHelpers.getField(panel, "options");
            View back = ReflectionHelpers.getField(panel, "backToOptions");
            View output = ReflectionHelpers.getField(panel, "output");
            LinearLayout settings = ReflectionHelpers.getField(panel, "settings");
            Atlas atlas = ReflectionHelpers.getField(panel, "atlas");
            RoomMap map = ReflectionHelpers.getField(panel, "map");
            View blade = ReflectionHelpers.getField(panel, "reaver");
            assertEquals(View.VISIBLE, cover.getVisibility());
            assertTrue(mapTab.isSelected());
            assertEquals(View.GONE, blade.getVisibility());
            collectiblesTab.performClick();
            assertTrue(collectiblesTab.isSelected());
            assertEquals(View.VISIBLE, cover.getVisibility());
            optionsTab.performClick();
            assertTrue(optionsTab.isSelected());
            assertEquals(View.GONE, cover.getVisibility());
            assertEquals(View.VISIBLE, options.getVisibility());
            settings.getChildAt(settings.getChildCount() - 1).performClick();
            assertEquals(View.VISIBLE, output.getVisibility());
            assertEquals(View.GONE, options.getVisibility());
            assertTrue(optionsTab.isSelected());
            back.performClick();
            assertEquals(View.VISIBLE, options.getVisibility());
            assertEquals(View.GONE, output.getVisibility());
            mapTab.performClick();
            panel.setPlaying(true);
            assertEquals(View.GONE, cover.getVisibility());
            assertEquals(View.VISIBLE, blade.getVisibility());
            atlas.tap(250, 250);
            assertEquals(View.VISIBLE, map.getVisibility());
            assertTrue(mapTab.isSelected());
            map.tap(45, 28);
            assertEquals(View.VISIBLE, atlas.getVisibility());
            android.graphics.Bitmap[] emblems = ReflectionHelpers.getField(atlas, "emblems");
            // Gate zero is drawn as a vector. Gate one is the first cached bitmap.
            emblems[1] = android.graphics.Bitmap.createBitmap(1, 1, android.graphics.Bitmap.Config.ARGB_8888);
            collectiblesTab.performClick();
            atlas.tap(250, 250);
            assertTrue(collectiblesTab.isSelected());
            assertFalse(mapTab.isSelected());
            assertEquals(View.GONE, map.getVisibility());
            assertTrue((boolean)ReflectionHelpers.getField(atlas, "showJournal"));
            panel.setPlaying(false);
            assertEquals(View.VISIBLE, cover.getVisibility());
        } finally {
            ShadowDisplayManager.removeDisplay(id);
        }
    }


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
            panel.setPlaying(true);
            View info = ReflectionHelpers.getField(panel, "worldInfo");
            LinearLayout actions = ReflectionHelpers.getField(panel, "settings");
            CheckBox health = (CheckBox) actions.getChildAt(1);
            CheckBox time = (CheckBox) actions.getChildAt(2);
            CheckBox reputation = (CheckBox) actions.getChildAt(3);
            CheckBox lighting = (CheckBox) actions.getChildAt(4);
            assertFalse(lighting.isChecked());
            lighting.performClick();
            tab(panel, "mapTab");
            assertEquals(View.GONE, info.getVisibility());
            tab(panel, "optionsTab");
            time.performClick();
            assertFalse(health.isChecked());
            assertEquals(View.GONE, info.getVisibility());
            tab(panel, "mapTab");
            assertEquals(View.VISIBLE, info.getVisibility());
            assertWorldLabels(panel, View.VISIBLE, View.GONE);
            tab(panel, "optionsTab");
            reputation.performClick();
            tab(panel, "mapTab");
            assertWorldLabels(panel, View.VISIBLE, View.VISIBLE);
            tab(panel, "optionsTab");
            time.performClick();
            tab(panel, "mapTab");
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
            tab(panel, "optionsTab");
            assertEquals(View.GONE, info.getVisibility());
            reputation.performClick();
            tab(panel, "mapTab");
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

    private static void tab(ThorPanel panel, String name) {
        View button = ReflectionHelpers.getField(panel, name);
        button.performClick();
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
