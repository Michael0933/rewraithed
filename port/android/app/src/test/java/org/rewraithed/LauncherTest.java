package org.rewraithed;

import android.content.Context;
import android.view.KeyEvent;
import android.view.View;
import java.util.ArrayList;

import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.RuntimeEnvironment;
import org.robolectric.annotation.Config;

import static org.junit.Assert.*;

@RunWith(RobolectricTestRunner.class)
@Config(sdk = 34)
public class LauncherTest {
    @Test public void touchSwitchIsMobileOnlyAndPersistsAcrossMenus() {
        Context context = RuntimeEnvironment.getApplication();
        ControlMenu menu = new ControlMenu(context, uncut -> fail("Unexpected launch"));
        ArrayList<View> switches = new ArrayList<>();
        menu.findViewsWithText(switches, "Touch controls, on", View.FIND_VIEWS_WITH_CONTENT_DESCRIPTION);
        if (BuildConfig.DUAL_SCREEN) {
            assertTrue(switches.isEmpty());
            return;
        }
        assertEquals(1, switches.size());
        switches.get(0).performClick();
        ControlMenu reopened = new ControlMenu(context, uncut -> fail("Unexpected launch"));
        switches.clear();
        reopened.findViewsWithText(switches, "Touch controls, off", View.FIND_VIEWS_WITH_CONTENT_DESCRIPTION);
        assertEquals(1, switches.size());
    }

    @Test public void bindingSwapsPersistAndResetToDeviceDefaults() {
        Context context = RuntimeEnvironment.getApplication();
        PadBindings bindings = ControlMenu.bindings(context);
        int jump = PadBindings.fromKey(BuildConfig.DUAL_SCREEN ? KeyEvent.KEYCODE_BUTTON_B : KeyEvent.KEYCODE_BUTTON_A);
        int feed = PadBindings.fromKey(BuildConfig.DUAL_SCREEN ? KeyEvent.KEYCODE_BUTTON_A : KeyEvent.KEYCODE_BUTTON_B);
        assertEquals(jump, bindings.get(4));
        assertEquals(feed, bindings.get(5));

        bindings.bind(4, feed);
        bindings = ControlMenu.bindings(context);
        assertEquals(feed, bindings.get(4));
        assertEquals(jump, bindings.get(5));
        bindings.reset(BuildConfig.DUAL_SCREEN);
        assertEquals(jump, ControlMenu.bindings(context).get(4));
    }

    @Test public void lookAroundSwapsAsOneActionWithoutChangingClassic() {
        Context context = RuntimeEnvironment.getApplication();
        PadBindings classic = new PadBindings(ControlMenu.preferences(context), false);
        int right = classic.get(PadBindings.LOOK_RIGHT);
        int left = classic.get(PadBindings.LOOK_LEFT);
        PadBindings modern = new PadBindings(ControlMenu.preferences(context), true);
        int look = modern.get(PadBindings.LOOK_RIGHT);
        int jump = modern.get(4);
        modern.bind(4, look);
        assertEquals(jump, modern.get(PadBindings.LOOK_RIGHT));
        assertEquals(jump, modern.get(PadBindings.LOOK_LEFT));
        modern.bind(PadBindings.LOOK_RIGHT, look);
        assertEquals(jump, modern.get(4));
        assertEquals(look, modern.get(PadBindings.LOOK_LEFT));
        modern.bind(PadBindings.LOOK_RIGHT, 0);
        modern = new PadBindings(ControlMenu.preferences(context), true);
        assertEquals(0, modern.get(PadBindings.LOOK_RIGHT));
        assertEquals(0, modern.get(PadBindings.LOOK_LEFT));
        classic = new PadBindings(ControlMenu.preferences(context), false);
        assertEquals(right, classic.get(PadBindings.LOOK_RIGHT));
        assertEquals(left, classic.get(PadBindings.LOOK_LEFT));
    }

    @Test public void modernControlsDefaultOnDsWithRbLookAroundAndNoLbRotation() {
        Context context = RuntimeEnvironment.getApplication();
        assertEquals(BuildConfig.DUAL_SCREEN, ControlMenu.isModern(context));
        int lb = PadBindings.fromKey(KeyEvent.KEYCODE_BUTTON_L1);
        int rb = PadBindings.fromKey(KeyEvent.KEYCODE_BUTTON_R1);
        int l3 = PadBindings.fromKey(KeyEvent.KEYCODE_BUTTON_THUMBL);

        if (BuildConfig.DUAL_SCREEN) {
            assertTrue((ControlMenu.options(context) & 64) != 0);
            PadBindings bindings = ControlMenu.bindings(context);
            assertTrue(bindings.isModern());
            assertEquals(rb, bindings.get(PadBindings.LOOK_RIGHT));
            assertEquals(rb, bindings.get(PadBindings.LOOK_LEFT));
            for (int i = 0; i < PadBindings.ACTION.length; ++i)
                assertNotEquals("LB should not be bound in Thor modern defaults", lb, bindings.get(i));

            bindings.bind(PadBindings.LOOK_RIGHT, l3);
            PadBindings reloaded = ControlMenu.bindings(context);
            assertEquals(l3, reloaded.get(PadBindings.LOOK_RIGHT));
            assertEquals(l3, reloaded.get(PadBindings.LOOK_LEFT));
        } else {
            assertEquals(0, ControlMenu.options(context) & 64);
        }

        ControlMenu menu = new ControlMenu(context, uncut -> fail("Unexpected launch"));
        ArrayList<View> switches = new ArrayList<>();
        String expected = BuildConfig.DUAL_SCREEN ? "Modern controls, on" : "Modern controls, off";
        menu.findViewsWithText(switches, expected, View.FIND_VIEWS_WITH_CONTENT_DESCRIPTION);
        assertEquals(1, switches.size());
        switches.get(0).performClick();
        assertEquals(!BuildConfig.DUAL_SCREEN, ControlMenu.isModern(context));
    }
}
