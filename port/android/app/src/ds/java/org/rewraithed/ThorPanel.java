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
import android.widget.CheckBox;
import android.widget.ScrollView;
import android.graphics.drawable.GradientDrawable;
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
    private final int[] player = new int[RoomMap.PLAYER_WORDS];
    private RoomMap map;
    private TextView place, clockView, reputationView;
    private SoulStatus status;
    private final Journey journey;
    private GlyphWheel wheel;
    private Atlas atlas;
    private static native void selectWarp(int command);
    private WarpRing warp;
    private LinearLayout body;
    private enum Page { COLLECTIBLES, MAP, MAP_DETAIL, OPTIONS, LOGS }
    private Page page = Page.MAP;
    private LinearLayout worldInfo, settings;
    private ScrollView options;
    private Button collectiblesTab, mapTab, optionsTab;
    private CheckBox showTime, showReputation, analogLighting;
    private ThorLighting lighting;
    private Button backToOptions;
    private ReaverView reaver;
    private RelicFrame root;
    private LinearLayout left;
    private View separator;
    private JournalCover cover;
    private boolean playing;
    private int lastBlade = -2, lastTimeOfDay = Integer.MIN_VALUE, lastOpinion = Integer.MIN_VALUE;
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
        header.setGravity(Gravity.CENTER_VERTICAL);
        reaver = new ReaverView(getContext());

        backToOptions = button("Back to options", Page.OPTIONS);
        header.addView(metrics, new LinearLayout.LayoutParams(0, -2, 1));
        header.addView(backToOptions);
        metrics.setGravity(Gravity.CENTER);
        place = new TextView(getContext());
        place.setTypeface(Typeface.SERIF, Typeface.BOLD);
        place.setTextSize(17);
        place.setTextColor(CompanionPage.PAPER);
        place.setGravity(Gravity.CENTER);
        place.setMaxLines(1);
        place.setAutoSizeTextTypeUniformWithConfiguration(11, 17, 1, android.util.TypedValue.COMPLEX_UNIT_SP);
        header.addView(place, new LinearLayout.LayoutParams(0, -2, 1));

        body = new LinearLayout(getContext());
        left = new LinearLayout(getContext());
        left.setOrientation(LinearLayout.VERTICAL);
        body.addView(left, new LinearLayout.LayoutParams(0, -1, 37));
        separator = new View(getContext());
        separator.setBackgroundColor(CompanionPage.LINE);
        LinearLayout.LayoutParams rule = new LinearLayout.LayoutParams(2, -1);
        rule.setMargins(inset / 2, inset, inset / 2, inset);
        body.addView(separator, rule);
        LinearLayout right = new LinearLayout(getContext());
        right.setOrientation(LinearLayout.VERTICAL);
        right.addView(header);
        worldInfo = new LinearLayout(getContext());
        worldInfo.setGravity(Gravity.CENTER_VERTICAL);
        worldInfo.setPadding(inset / 2, 0, inset / 2, inset / 4);
        clockView = new TextView(getContext());
        clockView.setTypeface(Typeface.SERIF, Typeface.BOLD);
        clockView.setTextSize(12);
        clockView.setTextColor(CompanionPage.GOLD);
        clockView.setGravity(Gravity.START);
        clockView.setMaxLines(1);
        reputationView = new TextView(getContext());
        reputationView.setTypeface(Typeface.SERIF, Typeface.BOLD);
        reputationView.setTextSize(12);
        reputationView.setTextColor(CompanionPage.PAPER);
        reputationView.setGravity(Gravity.END);
        reputationView.setMaxLines(1);
        worldInfo.addView(clockView, new LinearLayout.LayoutParams(0, -2, 1));
        worldInfo.addView(reputationView, new LinearLayout.LayoutParams(0, -2, 1));
        right.addView(worldInfo);
        body.addView(right, new LinearLayout.LayoutParams(0, -1, 63));
        root.addView(body, new LinearLayout.LayoutParams(-1, 0, 340));
        root.addView(reaver, new LinearLayout.LayoutParams(-1, 0, 73));

        status = new SoulStatus(getContext());
        wheel = new GlyphWheel(getContext(), status);
        status.shift = wheel::shift;
        // Center the spiral in the space above the wheel's visible rim.
        status.addOnLayoutChangeListener((v, l, t, r, b, oldL, oldT, oldR, oldB) ->
                v.setTranslationY((b - t) * 0.075f));
        left.addView(status, new LinearLayout.LayoutParams(-1, 0, 157));
        left.addView(wheel, new LinearLayout.LayoutParams(-1, 0, 210));

        left.addView(status.energyView, new LinearLayout.LayoutParams(-1, 0, 56));

        map = new RoomMap(getContext(), () -> select(Page.MAP));
        atlas = new Atlas(getContext(), journey, status, wheel, map, reaver,
                () -> select(Page.MAP_DETAIL));
        warp = new WarpRing(getContext(), atlas::drawGate, ThorPanel::selectWarp);
        root.addView(warp, -1, -1);
        cover = new JournalCover(getContext());
        right.addView(cover, new LinearLayout.LayoutParams(-1, 0, 1));
        right.addView(atlas, new LinearLayout.LayoutParams(-1, 0, 1));
        right.addView(map, new LinearLayout.LayoutParams(-1, 0, 1));
        output = new TextView(getContext());
        output.setTypeface(Typeface.MONOSPACE);
        output.setTextColor(0xffcbdbd7);
        output.setTextSize(12);
        output.setGravity(Gravity.BOTTOM);
        output.setPadding(0, 0, 0, inset);
        right.addView(output, new LinearLayout.LayoutParams(-1, 0, 1));

        options = new ScrollView(getContext());
        settings = new LinearLayout(getContext());
        settings.setOrientation(LinearLayout.VERTICAL);
        options.addView(settings, -1, -2);
        right.addView(options, new LinearLayout.LayoutParams(-1, 0, 1));
        LinearLayout video = new LinearLayout(getContext());
        addKey(video, "VSync", KeyEvent.KEYCODE_F5);
        addKey(video, "30 / 60 FPS", KeyEvent.KEYCODE_F6);
        addKey(video, "Pillarbox", KeyEvent.KEYCODE_F8);
        android.content.SharedPreferences prefs = getContext().getSharedPreferences("thor_panel", Context.MODE_PRIVATE);
        if (prefs.contains("world_info")) {
            boolean both = prefs.getBoolean("world_info", false);
            prefs.edit().putBoolean("time_of_day", both).putBoolean("human_reputation", both)
                    .remove("world_info").apply();
        }
        addHeading("Companion");
        CheckBox percentage = addToggle("Health percentage", "health_percentage");
        status.showPercentage(percentage.isChecked());
        percentage.setOnCheckedChangeListener((button, checked) -> status.showPercentage(checked));
        showTime = addToggle("Time of day", "time_of_day");
        showReputation = addToggle("Human reputation", "human_reputation");
        analogLighting = addToggle("Analog lighting", "analog_lighting");
        lighting = new ThorLighting(getContext().getContentResolver(), () -> ui.post(() -> {
            if (!isShowing()) return;
            analogLighting.setChecked(false);
            analogLighting.setEnabled(false);
            analogLighting.setText("Lighting unavailable");
            prefs.edit().putBoolean("analog_lighting", false).apply();
        }));
        addHeading("Video");
        settings.addView(video);
        video.setPadding(0, 0, 0, inset);
        settings.addView(button("Logs  \u203a", Page.LOGS), -1, -2);

        LinearLayout tabs = new LinearLayout(getContext());
        collectiblesTab = button("Collectibles", Page.COLLECTIBLES);
        mapTab = button("Map", Page.MAP);
        optionsTab = button("Options", Page.OPTIONS);
        for (Button tab : new Button[]{collectiblesTab, mapTab, optionsTab}) {
            LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(0, -1, 1);
            params.setMargins(inset / 6, 0, inset / 6, 0);
            tabs.addView(tab, params);
        }
        LinearLayout.LayoutParams bar = new LinearLayout.LayoutParams(-1, inset * 4);
        bar.topMargin = inset / 2;
        right.addView(tabs, bar);
        select(page);
        setContentView(root);
    }

    private void addHeading(String label) {
        TextView heading = new TextView(getContext());
        heading.setText(label);
        heading.setTypeface(CompanionPage.TITLE);
        heading.setTextColor(CompanionPage.GOLD);
        heading.setTextSize(15);
        heading.setGravity(Gravity.CENTER);
        heading.setAccessibilityHeading(true);
        settings.addView(heading, -1, -2);
    }

    private CheckBox addToggle(String label, String key) {
        android.content.SharedPreferences prefs = getContext().getSharedPreferences("thor_panel", Context.MODE_PRIVATE);
        CheckBox toggle = new CheckBox(getContext());
        toggle.setText(label);
        toggle.setTextSize(13);
        toggle.setMinHeight(Math.round(44 * getContext().getResources().getDisplayMetrics().density));
        toggle.setTextColor(CompanionPage.PAPER);
        toggle.setButtonTintList(ColorStateList.valueOf(CompanionPage.MINT));
        toggle.setChecked(prefs.getBoolean(key, false));
        toggle.setOnClickListener(v -> prefs.edit().putBoolean(key, toggle.isChecked()).apply());
        settings.addView(toggle, -1, -2);
        return toggle;
    }

    private Button button(String label, Page target) {
        Button button = new Button(getContext());
        button.setAllCaps(false);
        button.setText(label);
        button.setTypeface(CompanionPage.TITLE);
        button.setSingleLine();
        button.setAutoSizeTextTypeUniformWithConfiguration(9, 13, 1, android.util.TypedValue.COMPLEX_UNIT_SP);
        button.setPadding(12, 4, 12, 4);
        button.setOnClickListener(v -> select(target));
        highlight(button, false);
        return button;
    }

    private static void highlight(Button button, boolean selected) {
        button.setSelected(selected);
        button.setTextColor(selected ? CompanionPage.DARK : CompanionPage.GOLD);
        GradientDrawable plaque = new GradientDrawable();
        plaque.setColor(selected ? CompanionPage.GOLD : 0xb5101717);
        plaque.setCornerRadius(6);
        plaque.setStroke(2, selected ? CompanionPage.PAPER : CompanionPage.LINE);
        button.setBackground(plaque);
    }

    private void select(Page next) {
        if (page == Page.MAP_DETAIL && next != page) map.followPlayer();
        page = next;
        boolean journal = page == Page.COLLECTIBLES;
        boolean logs = page == Page.LOGS;
        boolean controls = logs || page == Page.OPTIONS;
        logVisible = logs;
        highlight(collectiblesTab, journal);
        highlight(mapTab, !controls && !journal);
        highlight(optionsTab, controls);
        cover.showJournal(journal);
        cover.setVisibility(!playing && !controls ? View.VISIBLE : View.GONE);
        left.setVisibility(playing ? View.VISIBLE : View.GONE);
        separator.setVisibility(playing ? View.VISIBLE : View.GONE);
        reaver.setVisibility(playing && warp.getVisibility() != View.VISIBLE ? View.VISIBLE : View.GONE);
        atlas.showJournal(playing && journal);
        atlas.setVisibility(playing && (journal || page == Page.MAP) ? View.VISIBLE : View.GONE);
        map.setVisibility(playing && page == Page.MAP_DETAIL ? View.VISIBLE : View.GONE);
        options.setVisibility(page == Page.OPTIONS ? View.VISIBLE : View.GONE);
        backToOptions.setVisibility(logs ? View.VISIBLE : View.GONE);
        output.setVisibility(logs ? View.VISIBLE : View.GONE);
        place.setVisibility(playing && !controls ? View.VISIBLE : View.GONE);
        clockView.setVisibility(showTime.isChecked() ? View.VISIBLE : View.GONE);
        reputationView.setVisibility(showReputation.isChecked() ? View.VISIBLE : View.GONE);
        worldInfo.setVisibility(playing && !controls && (showTime.isChecked() || showReputation.isChecked())
                ? View.VISIBLE : View.GONE);
        metrics.setVisibility(logs ? View.VISIBLE : View.GONE);
    }

    void setPlaying(boolean active) {
        if (playing == active) return;
        playing = active;
        select(!active && page == Page.MAP_DETAIL ? Page.MAP : page);
    }

    private final Runnable refresh = new Runnable() {
        @Override public void run() {
            int previous = player[0];
            String location = readPlayer(player);
            setPlaying(player[0] != 0 && player[9] != -1);
            boolean inGate = warp.update(player);
            if (inGate != (body.getVisibility() == View.GONE)) {
                if (inGate) atlas.ensureEmblems();
                body.setVisibility(inGate ? View.GONE : View.VISIBLE);
                reaver.setVisibility(playing && !inGate ? View.VISIBLE : View.GONE);
            }
            int blade = player[7];
            lighting.update(analogLighting.isChecked(), player[0], blade);
            if (lastBlade != blade || previous != player[0]) {
                lastBlade = blade;
                root.setPlane(player[0]);
                reaver.setForm(player[0] == 0 ? -2 : blade);
            }
            if (journey.record(player, location) || (place.length() == 0 && !journey.route.isEmpty())) {
                Journey.Room room = journey.route.isEmpty() ? null : journey.route.get(journey.route.size() - 1);
                place.setText(room == null ? "" : room.region + "  \u00b7  " + room.name);
                atlas.invalidate();
            }
            // Reading the spiral also tells the renderer that the Thor is displaying it.
            status.update(player);
            wheel.update(player);
            reaver.combat(player);
            if (!logVisible) {
                if (worldInfo.getVisibility() == View.VISIBLE) updateWorldInfo();
                if (map.update(player) && atlas.isShown()) atlas.invalidate();
                atlas.collectibles(player[33], player[34], player[35]);
            }
            ui.postDelayed(this, (!inGate && logVisible) || player[0] == 0 ? 100 : 33);
        }
    };

    static String formatTimeOfDay(int timeOfDay) {
        if (timeOfDay < 0) return "";
        int hour = (timeOfDay / 100) % 24;
        int minute = Math.abs(timeOfDay % 100) % 60;
        String phase;
        String symbol;
        if (timeOfDay >= 601 && timeOfDay < 700) {
            phase = "Dawn";
            symbol = "\u2600";
        } else if (timeOfDay >= 700 && timeOfDay < 1800) {
            phase = "Day";
            symbol = "\u2600";
        } else if (timeOfDay >= 1800 && timeOfDay < 1900) {
            phase = "Dusk";
            symbol = "\u263d";
        } else {
            phase = "Night";
            symbol = "\u263d";
        }
        return String.format(Locale.US, "%s %02d:%02d  %s", symbol, hour, minute, phase);
    }

    static int timeOfDayColor(int timeOfDay) {
        if (timeOfDay >= 601 && timeOfDay < 1800) return 0xfff0cc7a;
        if (timeOfDay >= 1800 && timeOfDay < 1900) return 0xffe89c68;
        return 0xff9ac4e8;
    }

    static String formatHumanOpinion(int opinion) {
        if (opinion > 0) return String.format(Locale.US, "Humans: Worship (+%d)", opinion);
        if (opinion < 0) return String.format(Locale.US, "Humans: Hostile (%d)", opinion);
        return "Humans: Neutral (0)";
    }

    static int humanOpinionColor(int opinion) {
        if (opinion > 0) return CompanionPage.MINT;
        if (opinion < 0) return 0xffff8a75;
        return CompanionPage.PAPER;
    }

    private void updateWorldInfo() {
        int timeOfDay = player[0] == 0 ? -1 : player[RoomMap.TIME_OF_DAY];
        if (showTime.isChecked() && timeOfDay != lastTimeOfDay) {
            lastTimeOfDay = timeOfDay;
            clockView.setText(formatTimeOfDay(timeOfDay));
            clockView.setTextColor(timeOfDayColor(timeOfDay));
        }
        int opinion = player[0] == 0 ? Integer.MIN_VALUE : player[RoomMap.HUMAN_OPINION];
        if (showReputation.isChecked() && opinion != lastOpinion) {
            lastOpinion = opinion;
            if (opinion == Integer.MIN_VALUE) {
                reputationView.setText("");
            } else {
                reputationView.setText(formatHumanOpinion(opinion));
                reputationView.setTextColor(humanOpinionColor(opinion));
            }
        }
    }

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
        select(page);
        refresh.run();
        previousTime = SystemClock.elapsedRealtime();
        previousFrames = frameCount();
        sampler = Executors.newSingleThreadScheduledExecutor();
        sampler.scheduleWithFixedDelay(this::sample, 1, 1, TimeUnit.SECONDS);
    }

    @Override
    protected void onStop() {
        ui.removeCallbacks(refresh);
        lighting.update(false, 0, 0);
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
