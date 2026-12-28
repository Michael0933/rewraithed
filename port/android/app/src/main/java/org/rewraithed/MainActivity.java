package org.rewraithed;

import java.io.File;

import org.libsdl.app.SDLActivity;

/** The game's window. The settings, the saves and the disc folder are in the app's own folder of the
 *  shared storage: Android/data/org.rewraithed/files. */
public class MainActivity extends SDLActivity {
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
