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
    private static final int[] ORIGINAL_MODERN = {13,14,15,16, 1,2,3,4, 7,8,6,8, 11,12};
    private static final int[] THOR = {13,14,15,16, 2,1,4,3, 7,5,8,6, 11,12};
    private static final int[] THOR_MODERN = {13,14,15,16, 2,1,4,3, 7,6,8,6, 11,12};
    static final int LOOK_RIGHT = 9, LOOK_LEFT = 11;
    private final SharedPreferences store;
    private final boolean modern;
    private final int[] mapping = new int[ACTION.length];

    PadBindings(SharedPreferences preferences) {
        this(preferences, false);
    }

    PadBindings(SharedPreferences preferences, boolean modern) {
        store = preferences;
        this.modern = modern;
        int[] defaults = defaults(BuildConfig.DUAL_SCREEN, modern);
        String prefix = prefix();
        for (int i = 0; i < mapping.length; ++i)
            mapping[i] = store.getInt(prefix + i, defaults[i]);
        if (modern) mapping[LOOK_LEFT] = mapping[LOOK_RIGHT];
    }

    private static int[] defaults(boolean thor, boolean modern) {
        return thor ? (modern ? THOR_MODERN : THOR) : (modern ? ORIGINAL_MODERN : ORIGINAL);
    }

    private String prefix() { return modern ? "modern.button." : "button."; }

    static String actionName(int action, boolean modern) {
        return modern && action == LOOK_RIGHT ? "Look around" : ACTION[action];
    }

    boolean isModern() { return modern; }

    int get(int action) { return mapping[action]; }

    void reset(boolean thor) {
        System.arraycopy(defaults(thor, modern), 0, mapping, 0, mapping.length);
        save();
    }

    void bind(int action, int button) {
        // Match the desktop launcher. A button already in use trades places.
        if (modern && (action == LOOK_RIGHT || action == LOOK_LEFT)) {
            int previous = mapping[LOOK_RIGHT];
            if (button != 0) {
                for (int i = 0; i < mapping.length; ++i)
                    if (i != LOOK_RIGHT && i != LOOK_LEFT && mapping[i] == button) mapping[i] = previous;
            }
            mapping[LOOK_RIGHT] = button;
            mapping[LOOK_LEFT] = button;
            save();
            return;
        }
        if (button != 0) {
            for (int i = 0; i < mapping.length; ++i)
                if (mapping[i] == button) mapping[i] = mapping[action];
        }
        mapping[action] = button;
        save();
    }

    private void save() {
        SharedPreferences.Editor editor = store.edit();
        String prefix = prefix();
        for (int i = 0; i < mapping.length; ++i) editor.putInt(prefix + i, mapping[i]);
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
