package org.rewraithed;

import java.io.File;
import java.io.PrintWriter;

import android.os.Bundle;

import org.libsdl.app.SDLActivity;

/** The game's window. The settings, the saves and the disc folder are in the app's own folder of the
 *  shared storage: Android/data/org.rewraithed/files. */
public class MainActivity extends SDLActivity {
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
    }

    /** Options for the game: adb shell am start -n org.rewraithed/.MainActivity --es args "-area city2" */
    @Override
    protected String[] getArguments() {
        String args = getIntent().getStringExtra("args");
        return (args == null || args.trim().isEmpty()) ? new String[0] : args.trim().split("\\s+");
    }
}
