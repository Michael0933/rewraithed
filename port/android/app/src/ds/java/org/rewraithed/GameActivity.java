package org.rewraithed;

import android.hardware.display.DisplayManager;
import android.view.Display;
import android.view.WindowManager;

import org.libsdl.app.SDLActivity;

abstract class GameActivity extends SDLActivity implements DisplayManager.DisplayListener {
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

    static boolean isPanelDisplay(Display display, int primaryId) {
        return "Screen-2".equals(display.getName()) && display.getState() == Display.STATE_ON
                && display.getDisplayId() != primaryId;
    }

    private void updatePanel() {
        if (mBrokenLibraries || (panel != null && panel.isShowing())) return;
        DisplayManager manager = getSystemService(DisplayManager.class);
        for (Display display : manager.getDisplays(DisplayManager.DISPLAY_CATEGORY_PRESENTATION)) {
            if (!isPanelDisplay(display, getWindowManager().getDefaultDisplay().getDisplayId())) continue;
            try {
                panel = new ThorPanel(this, display, journey);
                panel.show();
            } catch (WindowManager.InvalidDisplayException removed) {
                panel = null;
            }
            break;
        }
    }

}
