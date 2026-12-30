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
}
