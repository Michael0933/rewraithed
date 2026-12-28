package org.rewraithed;

import java.io.File;
import java.io.PrintWriter;

import android.os.Bundle;
import android.hardware.display.DisplayManager;
import android.view.Display;
import android.view.WindowManager;

import org.libsdl.app.SDLActivity;

/** The game's window. The settings, the saves and the disc folder are in the app's own folder of the
 *  shared storage: Android/data/org.rewraithed/files. */
public class MainActivity extends SDLActivity implements DisplayManager.DisplayListener {
    private ThorPanel panel;
    private final Journey journey = new Journey();

    @Override
    protected void onResume() {
        super.onResume();
        getSystemService(DisplayManager.class).registerDisplayListener(this, null);
        updatePanel();
    }

    @Override
    protected void onPause() {
        getSystemService(DisplayManager.class).unregisterDisplayListener(this);
        if (panel != null) {
            panel.dismiss();
            panel = null;
        }
        super.onPause();
    }

    @Override public void onDisplayAdded(int id) { updatePanel(); }
    @Override public void onDisplayChanged(int id) { updatePanel(); }
    @Override public void onDisplayRemoved(int id) { updatePanel(); }

    private void updatePanel() {
        if (mBrokenLibraries || (panel != null && panel.isShowing())) return;
        DisplayManager manager = getSystemService(DisplayManager.class);
        for (Display display : manager.getDisplays(DisplayManager.DISPLAY_CATEGORY_PRESENTATION)) {
            if (!"Screen-2".equals(display.getName()) || display.getState() != Display.STATE_ON
                    || display.getDisplayId() == getWindowManager().getDefaultDisplay().getDisplayId()) continue;
            try {
                panel = new ThorPanel(this, display, journey);
                panel.show();
            } catch (WindowManager.InvalidDisplayException removed) {
                panel = null;
            }
            break;
        }
    }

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
        PadBindings bindings = ControlMenu.bindings(this);
        for (int action = 0; action < PadBindings.ACTION.length; ++action)
            nativeSetenv("REWRAITHED_BIND_" + action, Integer.toString(bindings.get(action)));
    }

    /** Options for the game: adb shell am start -n org.rewraithed/.MainActivity --es args "-area city2" */
    @Override
    protected String[] getArguments() {
        String args = getIntent().getStringExtra("args");
        return (args == null || args.trim().isEmpty()) ? new String[0] : args.trim().split("\\s+");
    }
}
