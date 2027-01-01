package org.rewraithed;

import android.content.ContentResolver;
import android.graphics.Color;
import android.os.Build;
import android.provider.Settings;
import android.util.Log;

import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.concurrent.Executor;
import java.util.concurrent.Executors;

/** The AYN Thor has two independently addressed halves on each stick ring. */
final class ThorLighting {
    private static final String TAG = "ThorLighting";
    private static final String[] PATHS = {
        "/sys/class/sn3112l/led/brightness", "/sys/class/sn3112r/led/brightness"
    };
    // Same order as ReaverView, with saturated colours for the RGB LEDs.
    private static final int[] BLADES = {0, 0x00ffb0, 0x006aff, 0xffcf00,
            0x00caff, 0xb86422, 0xff1800, 0x922aff, 0xff50ac};
    // Serialize restores and updates even when Android replaces the presentation.
    private static final Executor IO = Executors.newSingleThreadExecutor();
    interface Output {
        void send(String path, String command) throws IOException;
    }

    private final Executor worker;
    private final Output output;
    private final ContentResolver resolver;
    private final Runnable unavailable;
    private int lastColor;
    private volatile boolean failed;

    ThorLighting(ContentResolver resolver, Runnable unavailable) {
        this(resolver, unavailable, IO, (path, command) -> {
            try (FileOutputStream stream = new FileOutputStream(path)) {
                stream.write(command.getBytes(StandardCharsets.US_ASCII));
            }
        });
    }

    ThorLighting(ContentResolver resolver, Runnable unavailable, Executor worker, Output output) {
        this.resolver = resolver;
        this.unavailable = unavailable;
        this.worker = worker;
        this.output = output;
    }

    private static int ringColor(int plane, int blade) {
        if (plane != 1 && plane != 2) return 0;
        if (blade > 0 && blade < BLADES.length) return BLADES[blade];
        return plane == 1 ? 0xff7400 : 0x00ffb0;
    }

    void update(boolean enabled, int plane, int blade) {
        int color = enabled ? ringColor(plane, blade) : 0;
        if (failed || color == lastColor) return;
        lastColor = color;
        worker.execute(() -> apply(color));
    }

    // Accessed only by IO. The driver is write-only, so keep the system palette.
    private int[] original;
    private float brightness;

    private void apply(int color) {
        if (failed) return;
        try {
            if (color == 0) {
                restore();
                return;
            }
            if (original == null) {
                if (!"AYN Thor".equalsIgnoreCase(Build.MODEL)) throw new IOException("Unsupported model");
                String colors = Settings.System.getString(resolver, "joystick_led_light_picker_color");
                String enabled = Settings.System.getString(resolver, "joystick_light_enabled");
                brightness = Settings.System.getFloat(resolver, "led_light_brightness_percent", 1f);
                if (colors == null || enabled == null || !(brightness >= 0 && brightness <= 1))
                    throw new IOException("Missing Thor LED settings");
                String[] palette = colors.split(",");
                String[] on = enabled.split(",");
                if (palette.length != 2 || !enabled.matches("[01],[01]"))
                    throw new IOException("Unknown Thor LED settings");
                original = new int[] {on[0].equals("1") ? Color.parseColor(palette[0]) : 0,
                        on[1].equals("1") ? Color.parseColor(palette[1]) : 0};
            }
            for (int stick = 0; stick < PATHS.length; stick++) write(stick, color);
            Log.d(TAG, "Both rings: " + Integer.toHexString(color));
        } catch (IOException | RuntimeException error) {
            failed = true;
            Log.w(TAG, "Cannot control stick LEDs", error);
            restore();
            unavailable.run();
        }
    }

    private void restore() {
        if (original == null) return;
        for (int i = 0; i < 2; i++) {
            try {
                write(i, original[i]);
            } catch (IOException | RuntimeException error) {
                Log.w(TAG, "Cannot restore stick " + i, error);
            }
        }
        original = null;
    }

    private void write(int stick, int rgb) throws IOException {
        String value = "-" + Math.round(Color.red(rgb) * brightness) + ":"
                + Math.round(Color.green(rgb) * brightness) + ":"
                + Math.round(Color.blue(rgb) * brightness) + ":255\n";
        for (int half = 1; half <= 2; half++) output.send(PATHS[stick], half + value);
    }
}
