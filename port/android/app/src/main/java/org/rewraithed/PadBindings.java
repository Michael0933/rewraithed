package org.rewraithed;

import android.content.SharedPreferences;
import android.view.KeyEvent;
import android.view.MotionEvent;

/** Match BIND_* and port_joy_button_names in port/shared/settings. */
final class PadBindings {
    static final String[] ACTION = {"Move up", "Move down", "Move left", "Move right",
            "Jump / Confirm", "Feed / Cancel", "Attack", "Telekinesis", "Crouch", "Look right",
            "Stealth", "Look left", "Glyph menu", "Pause"};
    static final String[] BUTTON = {"Unbound", "A", "B", "X", "Y", "LB", "RB", "LT", "RT",
            "L3", "R3", "Select", "Start", "D-pad up", "D-pad down", "D-pad left", "D-pad right"};
    private static final int[] KEY = {0, KeyEvent.KEYCODE_BUTTON_A, KeyEvent.KEYCODE_BUTTON_B,
            KeyEvent.KEYCODE_BUTTON_X, KeyEvent.KEYCODE_BUTTON_Y, KeyEvent.KEYCODE_BUTTON_L1,
            KeyEvent.KEYCODE_BUTTON_R1, KeyEvent.KEYCODE_BUTTON_L2, KeyEvent.KEYCODE_BUTTON_R2,
            KeyEvent.KEYCODE_BUTTON_THUMBL, KeyEvent.KEYCODE_BUTTON_THUMBR,
            KeyEvent.KEYCODE_BUTTON_SELECT, KeyEvent.KEYCODE_BUTTON_START, KeyEvent.KEYCODE_DPAD_UP,
            KeyEvent.KEYCODE_DPAD_DOWN, KeyEvent.KEYCODE_DPAD_LEFT, KeyEvent.KEYCODE_DPAD_RIGHT};
    private static final int[] ORIGINAL = {13,14,15,16, 1,2,3,4, 5,7,6,8, 11,12};
    private static final int[] THOR = {13,14,15,16, 2,1,4,3, 7,5,8,6, 11,12};
    private final SharedPreferences store;
    private final int[] mapping = new int[ACTION.length];

    PadBindings(SharedPreferences preferences) {
        store = preferences;
        int[] defaults = BuildConfig.DUAL_SCREEN ? THOR : ORIGINAL;
        for (int i = 0; i < mapping.length; ++i)
            mapping[i] = store.getInt("button." + i, defaults[i]);
    }

    int get(int action) { return mapping[action]; }

    void reset(boolean thor) {
        System.arraycopy(thor ? THOR : ORIGINAL, 0, mapping, 0, mapping.length);
        save();
    }

    void bind(int action, int button) {
        // Match the desktop launcher. A button already in use trades places.
        if (button != 0) {
            for (int i = 0; i < mapping.length; ++i)
                if (mapping[i] == button) mapping[i] = mapping[action];
        }
        mapping[action] = button;
        save();
    }

    private void save() {
        SharedPreferences.Editor editor = store.edit();
        for (int i = 0; i < mapping.length; ++i) editor.putInt("button." + i, mapping[i]);
        editor.apply();
    }

    static int fromKey(int code) {
        for (int i = 1; i < KEY.length; ++i) if (KEY[i] == code) return i;
        return 0;
    }

    static int fromMotion(MotionEvent e) {
        if (e.getAxisValue(MotionEvent.AXIS_LTRIGGER) > .6f || e.getAxisValue(MotionEvent.AXIS_BRAKE) > .6f) return 7;
        if (e.getAxisValue(MotionEvent.AXIS_RTRIGGER) > .6f || e.getAxisValue(MotionEvent.AXIS_GAS) > .6f) return 8;
        float x = e.getAxisValue(MotionEvent.AXIS_HAT_X), y = e.getAxisValue(MotionEvent.AXIS_HAT_Y);
        if (y < -.5f) return 13;
        if (y > .5f) return 14;
        if (x < -.5f) return 15;
        if (x > .5f) return 16;
        return 0;
    }
}
