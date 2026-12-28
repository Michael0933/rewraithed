package org.rewraithed;

import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

/** Opens the game. After a crash, first shows its report (android_main.cpp and MainActivity write it):
 *  the game's process is gone by then, so the next start is the first chance. */
public class StartActivity extends Activity {
    static final String REPORT = "crash.txt";

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);

        File report = new File(getExternalFilesDir(null), REPORT);
        if (!report.exists()) {
            play();
            return;
        }

        String text;
        try {
            text = new String(Files.readAllBytes(report.toPath()), StandardCharsets.UTF_8);
        } catch (Exception e) {
            text = e.toString();
        }
        report.renameTo(new File(report.getParent(), "last_crash.txt"));
        show(text);
    }

    private void play() {
        if (getIntent().hasExtra("args")) {
            launch(false);
            return;
        }
        setContentView(new ControlMenu(this, this::launch));
    }

    private void launch(boolean uncut) {
        Intent game = new Intent(this, MainActivity.class);
        if (getIntent().getExtras() != null) {
            game.putExtras(getIntent().getExtras());
        }
        if (uncut) game.putExtra("args", "-uncut");
        startActivity(game);
        finish();
    }

    private void show(String text) {
        TextView view = new TextView(this);
        view.setText(text);
        view.setTextIsSelectable(true);
        view.setTextSize(12);

        ScrollView scroll = new ScrollView(this);
        scroll.addView(view);

        Button share = new Button(this);
        share.setText(R.string.share_report);
        share.setOnClickListener(v -> startActivity(Intent.createChooser(
            new Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_TEXT, text), null)));

        Button again = new Button(this);
        again.setText(R.string.start_again);
        again.setOnClickListener(v -> play());

        LinearLayout buttons = new LinearLayout(this);
        buttons.addView(again);
        buttons.addView(share);

        LinearLayout all = new LinearLayout(this);
        all.setOrientation(LinearLayout.VERTICAL);
        all.setPadding(32, 32, 32, 32);
        all.addView(buttons);
        all.addView(scroll);
        setContentView(all);
    }
}
