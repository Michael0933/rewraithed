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
    private static native void readPlayer(int[] state);
    private final int[] player = new int[8];
    private SoulStatus status;
    private Button toggle;
    private boolean showLog;
    private volatile boolean logVisible;
    private final File folder;
    private final Handler ui = new Handler(Looper.getMainLooper());
    private TextView metrics, output;
    private ScheduledExecutorService sampler;
    private long previousTime, previousFrames;

    ThorPanel(Context context, Display display) {
        super(context, display);
        folder = context.getExternalFilesDir(null);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE);
    }

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        LinearLayout root = new LinearLayout(getContext());
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(0xff081517);
        int inset = Math.round(18 * getContext().getResources().getDisplayMetrics().density);
        root.setPadding(inset, inset, inset, inset);
        metrics = new TextView(getContext());
        metrics.setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        metrics.setTextColor(0xff89e4cd);
        metrics.setTextSize(13);
        metrics.setText("REWRAITHED");
        LinearLayout header = new LinearLayout(getContext());
        header.setGravity(Gravity.CENTER_VERTICAL);
        header.addView(metrics, new LinearLayout.LayoutParams(0, -2, 1));
        toggle = new Button(getContext());
        toggle.setTextSize(12);
        toggle.setTextColor(0xff9eead9);
        toggle.setBackgroundColor(0xff10292b);
        toggle.setOnClickListener(v -> {
            showLog = !showLog;
            updatePage();
        });
        header.addView(toggle);
        root.addView(header);
        status = new SoulStatus(getContext());
        root.addView(status, new LinearLayout.LayoutParams(-1, 0, 1));
        output = new TextView(getContext());
        output.setTypeface(Typeface.MONOSPACE);
        output.setTextColor(0xffcbdbd7);
        output.setTextSize(12);
        output.setGravity(Gravity.BOTTOM);
        output.setPadding(0, 0, 0, inset);
        root.addView(output, new LinearLayout.LayoutParams(-1, 0, 1));

        LinearLayout actions = new LinearLayout(getContext());
        addKey(actions, "Start / Pause", KeyEvent.KEYCODE_ESCAPE);
        addKey(actions, "Confirm / Jump", KeyEvent.KEYCODE_SPACE);
        addKey(actions, "Glyph menu", KeyEvent.KEYCODE_TAB);
        root.addView(actions);
        LinearLayout video = new LinearLayout(getContext());
        addKey(video, "VSync", KeyEvent.KEYCODE_F5);
        addKey(video, "30 / 60 FPS", KeyEvent.KEYCODE_F6);
        addKey(video, "Pillarbox", KeyEvent.KEYCODE_F8);
        root.addView(video);
        setContentView(root);
    }

    private void updatePage() {
        boolean playing = player[0] == 1 || player[0] == 2;
        boolean stats = playing && !showLog;
        logVisible = !stats;
        toggle.setVisibility(playing ? View.VISIBLE : View.INVISIBLE);
        toggle.setText(stats ? "Log" : "Status");
        status.setVisibility(stats ? View.VISIBLE : View.GONE);
        output.setVisibility(stats ? View.GONE : View.VISIBLE);
    }

    private final Runnable refresh = new Runnable() {
        @Override public void run() {
            int previous = player[0];
            readPlayer(player);
            player[7] = Integer.divideUnsigned(player[7], 1000);
            if (previous != player[0]) updatePage();
            if (status.getVisibility() == View.VISIBLE) status.update(player);
            ui.postDelayed(this, 100);
        }
    };

    private void addKey(LinearLayout row, String label, int key) {
        Button button = new Button(getContext());
        button.setText(label);
        button.setAllCaps(false);
        button.setTextSize(13);
        button.setTextColor(0xffe6f4f1);
        button.setBackgroundTintList(ColorStateList.valueOf(
                key >= KeyEvent.KEYCODE_F1 && key <= KeyEvent.KEYCODE_F12 ? 0xff203439 : 0xff18564f));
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
        updatePage();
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
        String summary = String.format(Locale.US, "%.1f FPS    %d MiB native heap",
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
