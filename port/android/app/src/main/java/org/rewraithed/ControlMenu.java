package org.rewraithed;

import android.app.Dialog;
import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.File;
import java.util.function.Consumer;

/** Launch options shared by the Thor and single-screen devices. */
final class ControlMenu extends ScrollView {
    // Same bits as controls.c.
    private static final int CAMERA = 8, X = 16, Y = 32, MODERN = 64;
    private static final int GOLD = 0xffdabd82, MINT = 0xff8fe3cf, PAPER = 0xfff1e8cb;
    private final SharedPreferences settings;
    private int flags;
    private boolean uncut, modern;
    private final TextView retail, extended, play, modernSwitch;
    private final TextView[] switches = new TextView[3];
    private PadBindings pad;

    static SharedPreferences preferences(Context context) {
        return context.getSharedPreferences("launch", Context.MODE_PRIVATE);
    }

    static boolean isModern(Context context) {
        return preferences(context).getBoolean("modern", BuildConfig.DUAL_SCREEN);
    }

    static int options(Context context) {
        int value = preferences(context).getInt("controls", CAMERA) & (CAMERA | X | Y);
        return value | (isModern(context) ? MODERN : 0);
    }

    static PadBindings bindings(Context context) { return new PadBindings(preferences(context), isModern(context)); }

    ControlMenu(Context context, Consumer<Boolean> launch) {
        super(context);
        settings = preferences(context);
        modern = isModern(context);
        pad = bindings(context);
        flags = options(context) & (CAMERA | X | Y);
        File files = context.getExternalFilesDir(null);
        boolean ready = files != null && new File(files, "lost/index.txt").isFile()
                && new File(files, "lost/units.txt").isFile() && new File(files, "proto").isDirectory()
                && new File(files, "lost/kain2/area/cathy/bin/cathy56.drm").isFile();
        uncut = ready && settings.getBoolean("uncut", false);

        setFillViewport(true);
        setBackground(new GradientDrawable(GradientDrawable.Orientation.TL_BR,
                new int[]{0xff133431, 0xff091719, 0xff101314}));
        LinearLayout columns = new LinearLayout(context);
        columns.setGravity(Gravity.CENTER_VERTICAL);
        columns.setPadding(dp(36), dp(18), dp(36), dp(18));
        addView(columns);
        LinearLayout left = column(columns, 0.83f);
        left.setPadding(0, 0, dp(36), 0);
        LinearLayout right = column(columns, 1f);

        label(left, context.getString(R.string.app_name), 29, PAPER);
        label(left, context.getString(R.string.game_mode), 12, GOLD);
        retail = button(left, "", v -> mode(false));
        extended = button(left, "", v -> mode(true));
        extended.setEnabled(ready);
        extended.setAlpha(ready ? 1f : .45f);
        TextView info = label(left, ready ? context.getString(R.string.separate_saves)
                : "Uncut requires the prototypes, the Lost Levels and the Cathedral Pinnacle.", 13, 0xffb5c5b9);
        info.setPadding(0, dp(10), 0, dp(14));
        play = button(left, "", v -> launch.accept(uncut));
        play.setGravity(Gravity.CENTER);
        play.setTypeface(Typeface.SERIF, Typeface.BOLD);
        play.setTextSize(19);
        play.setTextColor(GOLD);
        updateMode();
        play.setFocusedByDefault(true);
        play.requestFocus();

        label(right, BuildConfig.DUAL_SCREEN ? "Controller" : "Controls", 23, PAPER);
        if (!BuildConfig.DUAL_SCREEN) {
            TextView touch = button(right, "", v -> {
                boolean enabled = !settings.getBoolean("touch", true);
                settings.edit().putBoolean("touch", enabled).apply();
                touchLabel((TextView)v, enabled);
            });
            touchLabel(touch, settings.getBoolean("touch", true));
        }
        modernSwitch = button(right, "", v -> {
            modern = !modern;
            settings.edit().putBoolean("modern", modern).apply();
            pad = new PadBindings(settings, modern);
            updateControls();
        });
        button(right, "Button bindings     \u203a", v -> editBindings()).setTextColor(GOLD);
        for (int i = 0; i < switches.length; ++i) {
            final int option = CAMERA << i;
            switches[i] = button(right, "", v -> {
                flags ^= option;
                settings.edit().putInt("controls", flags).apply();
                updateControls();
            });
        }
        updateControls();
    }

    private void touchLabel(TextView view, boolean enabled) {
        view.setText((enabled ? "\u25c6   " : "\u25c7   ") + "Touch controls");
        view.setTextColor(enabled ? MINT : PAPER);
        view.setContentDescription("Touch controls, " + (enabled ? "on" : "off"));
    }

    private void mode(boolean value) {
        uncut = value;
        settings.edit().putBoolean("uncut", value).apply();
        updateMode();
    }

    private void updateMode() {
        retail.setText((uncut ? "" : "\u25c6   ") + getContext().getString(R.string.retail));
        extended.setText((uncut ? "\u25c6   " : "") + getContext().getString(R.string.uncut));
        retail.setTextColor(uncut ? PAPER : MINT);
        extended.setTextColor(uncut ? MINT : PAPER);
        play.setText(uncut ? "Play Uncut" : "Play Normal");
    }

    private void updateControls() {
        modernSwitch.setText((modern ? "\u25c6   " : "\u25c7   ") + "Modern controls");
        modernSwitch.setTextColor(modern ? MINT : PAPER);
        modernSwitch.setContentDescription("Modern controls, " + (modern ? "on" : "off"));
        String[] names = {"Right stick camera", "Invert camera X", "Invert camera Y"};
        for (int i = 0; i < switches.length; ++i) {
            boolean on = (i == 0 && modern) || (flags & (CAMERA << i)) != 0;
            TextView row = switches[i];
            row.setText((on ? "\u25c6   " : "\u25c7   ") + names[i]);
            row.setTextColor(on ? MINT : PAPER);
            row.setContentDescription(names[i] + (on ? ", on" : ", off"));
            boolean enabled = i == 0 ? !modern : (modern || (flags & CAMERA) != 0);
            row.setEnabled(enabled);
            row.setAlpha(enabled ? 1f : .4f);
        }
    }

    private LinearLayout sheet(Dialog dialog, String title) {
        ScrollView scroll = new ScrollView(getContext());
        LinearLayout body = new LinearLayout(getContext());
        body.setOrientation(LinearLayout.VERTICAL);
        body.setPadding(dp(24), dp(10), dp(24), dp(10));
        scroll.setBackgroundColor(0xff091719);
        scroll.addView(body);
        dialog.setContentView(scroll);
        label(body, title, 21, GOLD);
        return body;
    }

    private LinearLayout row(LinearLayout parent) {
        LinearLayout line = new LinearLayout(getContext());
        parent.addView(line, -1, -2);
        return line;
    }

    private TextView cell(LinearLayout line, String text, View.OnClickListener action) {
        TextView item = button(line, text, action);
        LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(0, -2, 1);
        params.setMargins(dp(3), dp(2), dp(3), dp(2));
        item.setLayoutParams(params);
        item.setMinHeight(dp(43));
        item.setTextSize(15);
        return item;
    }

    private void editBindings() {
        Dialog dialog = new Dialog(getContext(), android.R.style.Theme_Material_NoActionBar_Fullscreen);
        LinearLayout body = sheet(dialog, "Button bindings");
        TextView[] values = new TextView[PadBindings.ACTION.length];
        Runnable refresh = () -> {
            for (int i = 0; i < values.length; ++i) {
                if (values[i] == null) continue;
                values[i].setText(PadBindings.BUTTON[pad.get(i)]);
                values[i].setTextColor(pad.get(i) == 0 ? GOLD : MINT);
            }
        };
        // Actions on the left, movement and menus on the right.
        int[] order = modern
                ? new int[]{4,0, 5,1, 6,2, 7,3, 8,12, 10,13, PadBindings.LOOK_RIGHT}
                : new int[]{4,0, 5,1, 6,2, 7,3, 8,12, 10,13, PadBindings.LOOK_RIGHT, PadBindings.LOOK_LEFT};
        for (int i = 0; i < order.length; i += 2) {
            LinearLayout line = row(body);
            for (int j = i; j < Math.min(i + 2, order.length); ++j) {
                int action = order[j];
                LinearLayout item = new LinearLayout(getContext());
                LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(0, -2, 1);
                params.setMargins(dp(3), dp(2), dp(3), dp(2));
                line.addView(item, params);
                item.setGravity(Gravity.CENTER_VERTICAL);
                item.setPadding(dp(13), 0, dp(13), 0);
                item.setMinimumHeight(dp(43));
                styleButton(item, v -> choose(action, refresh));
                label(item, PadBindings.actionName(action, modern), 15, PAPER)
                        .setLayoutParams(new LinearLayout.LayoutParams(0, -2, 1));
                values[action] = label(item, "", 15, MINT);
                values[action].setLayoutParams(new LinearLayout.LayoutParams(-2, -2));
            }
        }
        refresh.run();
        LinearLayout footer = row(body);
        if (BuildConfig.DUAL_SCREEN) cell(footer, "Thor defaults", v -> { pad.reset(true); refresh.run(); });
        cell(footer, "Original layout", v -> { pad.reset(false); refresh.run(); });
        cell(footer, "Done", v -> dialog.dismiss()).setTextColor(MINT);
        dialog.show();
    }

    private void choose(int action, Runnable refresh) {
        class Capture extends Dialog {
            Capture(Context context) { super(context, android.R.style.Theme_Material_NoActionBar_Fullscreen); }
            void assign(int button) {
                pad.bind(action, button);
                refresh.run();
                dismiss();
            }
            @Override public boolean dispatchKeyEvent(KeyEvent event) {
                int button = PadBindings.fromKey(event.getKeyCode());
                if (button == 0) return super.dispatchKeyEvent(event);
                if (event.getAction() == KeyEvent.ACTION_DOWN && event.getRepeatCount() == 0)
                    assign(button);
                return true;
            }
            @Override public boolean dispatchGenericMotionEvent(MotionEvent event) {
                int button = PadBindings.fromMotion(event);
                if (button == 0) return super.dispatchGenericMotionEvent(event);
                assign(button);
                return true;
            }
        }
        Capture dialog = new Capture(getContext());
        LinearLayout body = sheet(dialog, PadBindings.actionName(action, modern));
        label(body, "Press a button or tap below. An assigned button swaps with the current one.", 14, PAPER);
        for (int i = 1; i < PadBindings.BUTTON.length; i += 4) {
            LinearLayout line = row(body);
            for (int j = i; j < i + 4; ++j) {
                int button = j;
                TextView item = cell(line, PadBindings.BUTTON[j], v -> dialog.assign(button));
                if (button == pad.get(action)) item.setTextColor(MINT);
            }
        }
        LinearLayout footer = row(body);
        cell(footer, "Unbind", v -> dialog.assign(0));
        cell(footer, "Cancel", v -> dialog.dismiss());
        dialog.show();
    }

    private int dp(int value) {
        return Math.round(value * getResources().getDisplayMetrics().density);
    }

    private LinearLayout column(LinearLayout parent, float weight) {
        LinearLayout column = new LinearLayout(getContext());
        column.setOrientation(LinearLayout.VERTICAL);
        parent.addView(column, new LinearLayout.LayoutParams(0, -2, weight));
        return column;
    }

    private TextView label(LinearLayout parent, String text, int size, int color) {
        TextView view = new TextView(getContext());
        view.setText(text);
        view.setTextSize(size);
        view.setTextColor(color);
        if (size > 18) view.setTypeface(Typeface.SERIF, Typeface.BOLD);
        view.setPadding(0, dp(4), 0, dp(4));
        parent.addView(view, -1, -2);
        return view;
    }

    private GradientDrawable frame(int fill, int edge) {
        GradientDrawable shape = new GradientDrawable();
        shape.setColor(fill);
        shape.setCornerRadius(dp(4));
        shape.setStroke(dp(1), edge);
        return shape;
    }

    private TextView button(LinearLayout parent, String text, View.OnClickListener action) {
        TextView view = label(parent, text, 16, PAPER);
        view.setGravity(Gravity.CENTER_VERTICAL);
        view.setPadding(dp(14), dp(6), dp(14), dp(6));
        view.setMinHeight(dp(48));
        styleButton(view, action);
        ((LinearLayout.LayoutParams)view.getLayoutParams()).topMargin = dp(6);
        return view;
    }

    private void styleButton(View view, View.OnClickListener action) {
        view.setFocusable(true);
        view.setOnClickListener(action);
        StateListDrawable bg = new StateListDrawable();
        bg.addState(new int[]{android.R.attr.state_pressed}, frame(0xff32655e, MINT));
        bg.addState(new int[]{android.R.attr.state_focused}, frame(0xff24453f, GOLD));
        bg.addState(new int[0], frame(0xff122524, 0xff39504b));
        view.setBackground(bg);
    }
}
