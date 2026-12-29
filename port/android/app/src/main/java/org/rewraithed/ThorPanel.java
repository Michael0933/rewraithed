package org.rewraithed;

import android.app.Presentation;
import android.content.Context;
import android.content.res.ColorStateList;
import android.graphics.Typeface;
import android.os.Bundle;
import android.os.Debug;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.view.Display;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.View;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;

import org.libsdl.app.SDLActivity;

import java.io.File;
import java.io.IOException;
import java.io.RandomAccessFile;
import java.nio.charset.StandardCharsets;
import java.util.Locale;
import java.util.concurrent.Executors;
import java.util.concurrent.ScheduledExecutorService;
import java.util.concurrent.TimeUnit;

/** Leave keyboard and gamepad focus on SDL's window while handling taps here. */
final class ThorPanel extends Presentation {
    private static native long frameCount();
    private static native String readPlayer(int[] state);
    static native void selectGlyph(int index);
    private final int[] player = new int[41];
    private RoomMap map;
    private LinearLayout dashboard;
    private SoulStatus status;
    private final Journey journey;
    private GlyphWheel wheel;
    private Atlas atlas;
    private LinearLayout game, video;
    private Button toggle;
    private ReaverView reaver;
    private RelicFrame root;
    private int lastBlade = -2;
    private volatile boolean logVisible;
    private final File folder;
    private final Handler ui = new Handler(Looper.getMainLooper());
    private TextView metrics, output;
    private ScheduledExecutorService sampler;
    private long previousTime, previousFrames;

    ThorPanel(Context context, Display display, Journey journey) {
        super(context, display);
        this.journey = journey;
        journey.attach(context);
        folder = context.getExternalFilesDir(null);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE);
    }

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        root = new RelicFrame(getContext());
        root.setOrientation(LinearLayout.VERTICAL);
        int inset = Math.round(10 * getContext().getResources().getDisplayMetrics().density);
        root.setPadding(inset * 2, inset, inset * 2, inset);
        metrics = new TextView(getContext());
        metrics.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        metrics.setTextColor(0xff89e4cd);
        metrics.setTextSize(11);
        metrics.setText("THOR");
        LinearLayout header = new LinearLayout(getContext());
        header.setGravity(Gravity.END | Gravity.CENTER_VERTICAL);
        reaver = new ReaverView(getContext());

        header.addView(metrics, new LinearLayout.LayoutParams(0, -2, 1));
        toggle = new Button(getContext());
        toggle.setTextSize(12);
        toggle.setTypeface(Typeface.SERIF, Typeface.BOLD);
        toggle.setTextColor(0xffebce92);
        android.graphics.drawable.GradientDrawable plaque = new android.graphics.drawable.GradientDrawable();
        plaque.setColor(0xb5101717);
        plaque.setStroke(2, 0xff9b794b);
        toggle.setBackground(plaque);
        toggle.setMinimumHeight(0);
        toggle.setMinHeight(0);
        toggle.setPadding(inset, inset / 2, inset, inset / 2);
        toggle.setOnClickListener(v -> showLogs(!logVisible));
        header.addView(toggle);
        root.addView(header);

        game = new LinearLayout(getContext());
        game.setOrientation(LinearLayout.VERTICAL);
        FrameLayout gauges = new FrameLayout(getContext());
        status = new SoulStatus(getContext());
        wheel = new GlyphWheel(getContext(), status);
        dashboard = new LinearLayout(getContext());
        dashboard.setOrientation(LinearLayout.VERTICAL);
        map = new RoomMap(getContext(), () -> showMap(false));
        atlas = new Atlas(getContext(), journey, gauges, status, wheel, map, () -> showMap(true));
        gauges.addView(status);
        gauges.addView(wheel);
        dashboard.addView(atlas, new LinearLayout.LayoutParams(-1, 0, Atlas.HEIGHT));
        dashboard.addView(gauges, new LinearLayout.LayoutParams(-1, 0, 326 - Atlas.HEIGHT));
        dashboard.addView(reaver, new LinearLayout.LayoutParams(-1, 0, 73));
        game.addView(dashboard, -1, -1);
        game.addView(map, -1, -1);
        showMap(false);
        root.addView(game, new LinearLayout.LayoutParams(-1, 0, 1));
        output = new TextView(getContext());
        output.setTypeface(Typeface.MONOSPACE);
        output.setTextColor(0xffcbdbd7);
        output.setTextSize(12);
        output.setGravity(Gravity.BOTTOM);
        output.setPadding(0, 0, 0, inset);
        root.addView(output, new LinearLayout.LayoutParams(-1, 0, 1));

        video = new LinearLayout(getContext());
        addKey(video, "VSync", KeyEvent.KEYCODE_F5);
        addKey(video, "30 / 60 FPS", KeyEvent.KEYCODE_F6);
        addKey(video, "Pillarbox", KeyEvent.KEYCODE_F8);
        root.addView(video);
        setContentView(root);
    }

    private void showMap(boolean open) {
        dashboard.setVisibility(open ? View.GONE : View.VISIBLE);
        map.setVisibility(open ? View.VISIBLE : View.GONE);
        map.setExpanded(open);
    }

    private void showLogs(boolean logs) {
        logVisible = logs;
        toggle.setText(logs ? "Game" : "Logs");
        game.setVisibility(logs ? View.GONE : View.VISIBLE);
        output.setVisibility(logs ? View.VISIBLE : View.GONE);
        video.setVisibility(logs ? View.VISIBLE : View.GONE);
        metrics.setVisibility(logs ? View.VISIBLE : View.GONE);
    }

    private final Runnable refresh = new Runnable() {
        @Override public void run() {
            int previous = player[0];
            String location = readPlayer(player);
            int blade = player[7];
            if (lastBlade != blade || previous != player[0]) {
                lastBlade = blade;
                root.setPlane(player[0]);
                reaver.setForm(player[0] == 0 ? -2 : blade);
            }
            if (journey.record(player, location)) atlas.invalidate();
            if (!logVisible && map.update(player, location) && dashboard.isShown())
                atlas.invalidate();
            if (!logVisible && dashboard.isShown()) {
                reaver.combat(player);
                if (status.isShown()) status.update(player);
                wheel.update(player);
                atlas.collectibles(player[33], player[34], player[35]);
            }
            ui.postDelayed(this, logVisible || player[0] == 0 ? 100 : 33);
        }
    };

    private void addKey(LinearLayout row, String label, int key) {
        Button button = new Button(getContext());
        button.setText(label);
        button.setAllCaps(false);
        button.setTextSize(13);
        button.setTextColor(0xffe6f4f1);
        button.setBackgroundTintList(ColorStateList.valueOf(
                0xff203439));
        button.setStateListAnimator(null);
        button.setOnClickListener(v -> {
            if (frameCount() == 0 || !v.isEnabled()) return;
            v.setEnabled(false);
            SDLActivity.onNativeKeyDown(key);
            // Hold across a game poll, even at 30 FPS.
            ui.postDelayed(() -> {
                SDLActivity.onNativeKeyUp(key);
                v.setEnabled(true);
            }, 120);
        });
        row.addView(button, new LinearLayout.LayoutParams(0, -2, 1));
    }

    @Override
    protected void onStart() {
        super.onStart();
        showLogs(logVisible);
        refresh.run();
        previousTime = SystemClock.elapsedRealtime();
        previousFrames = frameCount();
        sampler = Executors.newSingleThreadScheduledExecutor();
        sampler.scheduleWithFixedDelay(this::sample, 1, 1, TimeUnit.SECONDS);
    }

    @Override
    protected void onStop() {
        ui.removeCallbacks(refresh);
        sampler.shutdownNow();
        super.onStop();
    }

    private void sample() {
        long time = SystemClock.elapsedRealtime();
        long frames = frameCount();
        double fps = (frames - previousFrames) * 1000.0 / (time - previousTime);
        previousTime = time;
        previousFrames = frames;
        String summary = String.format(Locale.US, "%.1f FPS     %d MiB heap",
                fps, Debug.getNativeHeapAllocatedSize() >> 20);
        String lines = logVisible ? tail() : null;
        ui.post(() -> {
            if (!isShowing()) return;
            metrics.setText(summary);
            if (lines != null && !lines.contentEquals(output.getText())) {
                output.setText(lines);
                output.post(() -> {
                    if (output.getLayout() != null) {
                        int height = output.getHeight() - output.getPaddingBottom();
                        output.scrollTo(0, Math.max(0, output.getLayout().getHeight() - height));
                    }
                });
            }
        });
    }

    private String tail() {
        File log = new File(folder, "rewraithed.log");
        File startup = new File(folder, "output.txt");
        if (log.length() == 0 || log.lastModified() < startup.lastModified()) log = startup;
        try (RandomAccessFile file = new RandomAccessFile(log, "r")) {
            long length = file.length();
            byte[] data = new byte[(int)Math.min(length, 768)];
            file.seek(length - data.length);
            file.readFully(data);
            return new String(data, StandardCharsets.UTF_8).trim();
        } catch (IOException e) {
            return "";
        }
    }
}
