package org.rewraithed;

import android.content.ContentResolver;
import android.provider.Settings;

import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.RuntimeEnvironment;
import org.robolectric.annotation.Config;
import org.robolectric.shadows.ShadowBuild;

import java.io.IOException;
import java.util.ArrayList;
import java.util.List;

import static org.junit.Assert.*;

@RunWith(RobolectricTestRunner.class)
@Config(sdk = 34)
public class ThorLightingTest {
    private ContentResolver resolver;
    private final List<String> commands = new ArrayList<>();
    private int failures;

    @Before public void setup() {
        ShadowBuild.setModel("AYN Thor");
        resolver = RuntimeEnvironment.getApplication().getContentResolver();
        Settings.System.putString(resolver, "joystick_led_light_picker_color", "#ff0000ff,#ffff0000");
        Settings.System.putString(resolver, "joystick_light_enabled", "1,0");
        Settings.System.putFloat(resolver, "led_light_brightness_percent", 0.5f);
    }

    @Test public void followsRealmAndBladeOnlyWhenChangedAndRestoresOnExit() {
        ThorLighting lights = new ThorLighting(resolver, () -> failures++, Runnable::run,
                (path, command) -> commands.add((path.contains("3112l") ? "L" : "R") + command));
        lights.update(false, 1, 2);
        lights.update(true, 0, 2);
        assertTrue(commands.isEmpty());
        lights.update(true, 1, 2);
        lights.update(true, 1, 2);
        assertEquals(List.of("L1-0:53:128:255\n", "L2-0:53:128:255\n",
                "R1-0:53:128:255\n", "R2-0:53:128:255\n"), commands);
        lights.update(true, 1, 6);
        assertEquals("L1-128:12:0:255\n", commands.get(4));
        assertEquals("R1-128:12:0:255\n", commands.get(6));
        lights.update(true, 2, -1);
        assertEquals("L1-0:128:88:255\n", commands.get(8));
        assertEquals("R1-0:128:88:255\n", commands.get(10));
        lights.update(true, 0, 0);
        lights.update(false, 0, 0);
        assertEquals(16, commands.size());
        assertEquals("L1-0:0:128:255\n", commands.get(12));
        assertEquals("R2-0:0:0:255\n", commands.get(15));
        lights.update(true, 1, 8);
        lights.update(false, 1, 8);
        assertEquals(commands.subList(12, 16), commands.subList(20, 24));
        lights.update(true, 1, 0);
        assertEquals("L1-128:58:0:255\n", commands.get(24));
        assertEquals("R1-128:58:0:255\n", commands.get(26));
        assertEquals(0, failures);
    }

    @Test public void failedWriteRestoresAndStopsRetrying() {
        ThorLighting lights = new ThorLighting(resolver, () -> failures++, Runnable::run,
                (path, command) -> {
                    commands.add(command);
                    if (commands.size() == 3) throw new IOException("unavailable");
                });
        lights.update(true, 1, 3);
        lights.update(true, 2, 1);
        assertEquals(1, failures);
        assertEquals(7, commands.size());
        assertEquals("1-0:0:128:255\n", commands.get(3));
    }
}
