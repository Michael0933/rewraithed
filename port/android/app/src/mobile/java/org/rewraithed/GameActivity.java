package org.rewraithed;

import android.os.Bundle;
import android.view.ViewGroup;
import org.libsdl.app.SDLActivity;

abstract class GameActivity extends SDLActivity {
    private TouchPad pad;

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        if (!mBrokenLibraries && ControlMenu.preferences(this).getBoolean("touch", true)) {
            pad = new TouchPad(this);
            mLayout.addView(pad, ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT);
        }
    }

    @Override protected void onPause() {
        if (pad != null) pad.release();
        super.onPause();
    }

    @Override public void onWindowFocusChanged(boolean focused) {
        if (!focused && pad != null) pad.release();
        super.onWindowFocusChanged(focused);
    }
}
