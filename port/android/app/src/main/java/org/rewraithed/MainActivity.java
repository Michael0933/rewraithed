package org.rewraithed;

import java.io.File;
import java.io.PrintWriter;

import android.os.Bundle;

/** Common SDL launch, game data and crash handling. */
public class MainActivity extends GameActivity {
    /** An error in Java. android_main.cpp reports those of the game. */
    @Override
    protected void onCreate(Bundle state) {
        Thread.UncaughtExceptionHandler system = Thread.getDefaultUncaughtExceptionHandler();
        File report = new File(getExternalFilesDir(null), StartActivity.REPORT);

        Thread.setDefaultUncaughtExceptionHandler((thread, error) -> {
            try (PrintWriter out = new PrintWriter(report)) {
                error.printStackTrace(out);
            } catch (Exception ignored) {
            }
            system.uncaughtException(thread, error);
        });
        super.onCreate(state);
    }

    @Override
    protected String[] getLibraries() {
        return new String[] { "main" };
    }

    @Override
    public void loadLibraries() {
        super.loadLibraries();

        File files = getExternalFilesDir(null);
        new File(files, "disc").mkdirs();

        // The program is /system/bin/app_process64. port/linux/src/win32.c gives APPIMAGE for a
        // program inside APPDIR.
        nativeSetenv("APPDIR", "/system/bin");
        nativeSetenv("APPIMAGE", files.getAbsolutePath() + "/Rewraithed");
        nativeSetenv("HOME", files.getAbsolutePath());
        nativeSetenv("REWRAITHED_CONTROLS", Integer.toString(ControlMenu.options(this)));
        // Both profiles are available when switching layouts in the pause menu.
        exportBindings(false, 0);
        exportBindings(true, PadBindings.ACTION.length);
    }

    private void exportBindings(boolean modern, int offset) {
        PadBindings bindings = new PadBindings(ControlMenu.preferences(this), modern);
        for (int action = 0; action < PadBindings.ACTION.length; ++action)
            nativeSetenv("REWRAITHED_BIND_" + (offset + action), Integer.toString(bindings.get(action)));
    }

    /** Options for the game: adb shell am start -n org.rewraithed/.MainActivity --es args "-area city2" */
    @Override
    protected String[] getArguments() {
        String args = getIntent().getStringExtra("args");
        return (args == null || args.trim().isEmpty()) ? new String[0] : args.trim().split("\\s+");
    }
}
