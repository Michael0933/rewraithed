package org.rewraithed;

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;

import android.app.Activity;
import android.content.Intent;
import android.content.res.ColorStateList;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.Bundle;
import android.view.Gravity;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

/** Opens the game. After a crash, first shows its report (android_main.cpp and MainActivity write it):
 *  the game's process is gone by then, so the next start is the first chance. */
public class StartActivity extends Activity {
    static final String REPORT = "crash.txt";
    private static final int PICK_DISC = 1;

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
        if (!BuildConfig.DUAL_SCREEN) {
            File disc = new File(getExternalFilesDir(null), "disc");
            File[] images = disc.listFiles(f -> f.isFile() && f.getName().matches("(?i).+\\.(bin|img)"));
            if (images == null || images.length == 0) {
                importScreen(null, false);
                return;
            }
        }
        setContentView(new ControlMenu(this, this::launch));
    }

    private void importScreen(String message, boolean busy) {
        LinearLayout panel = new LinearLayout(this);
        panel.setOrientation(LinearLayout.VERTICAL);
        panel.setGravity(Gravity.CENTER);
        panel.setBackground(new GradientDrawable(GradientDrawable.Orientation.TL_BR,
                new int[]{0xff133431, 0xff091719, 0xff101314}));
        int pad = Math.round(24 * getResources().getDisplayMetrics().density);
        panel.setPadding(pad, pad, pad, pad);
        TextView title = new TextView(this);
        title.setText(R.string.app_name);
        title.setGravity(Gravity.CENTER);
        title.setTypeface(Typeface.SERIF, Typeface.BOLD);
        title.setTextColor(0xfff1e8cb);
        title.setTextSize(29);
        panel.addView(title);
        TextView note = new TextView(this);
        note.setGravity(Gravity.CENTER);
        note.setTextSize(16);
        note.setTextColor(0xffb5c5b9);
        note.setPadding(0, pad, 0, pad);
        note.setText(message != null ? message :
                "Choose your US PlayStation disc image (.bin or .img).\nThe game will keep a local copy for offline play.");
        panel.addView(note);
        if (!busy) {
            Button pick = new Button(this);
            pick.setText("Choose disc image");
            pick.setTextColor(0xff101918);
            pick.setBackgroundTintList(ColorStateList.valueOf(0xffdabd82));
            pick.setTextSize(16);
            pick.setAllCaps(false);
            pick.setTypeface(Typeface.SERIF, Typeface.BOLD);
            pick.setPadding(pad, pad / 2, pad, pad / 2);
            pick.setOnClickListener(v -> {
                try {
                    startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT)
                            .addCategory(Intent.CATEGORY_OPENABLE).setType("*/*"), PICK_DISC);
                } catch (android.content.ActivityNotFoundException e) {
                    note.setText("No file picker installed. Copy the disc image to " +
                            new File(getExternalFilesDir(null), "disc") + " and reopen the game.");
                }
            });
            panel.addView(pick, -2, -2);
            pick.requestFocus();
        }
        setContentView(panel);
    }

    @Override protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request != PICK_DISC || result != RESULT_OK || data == null || data.getData() == null) return;
        Uri uri = data.getData();
        importScreen("Copying disc image…", true);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        new Thread(() -> {
            String problem = null;
            try {
                copyDisc(uri);
            } catch (java.io.EOFException e) {
                problem = "Choose the full disc image (.bin or .img).";
            } catch (IOException | SecurityException e) {
                problem = "Couldn't import the disc image. " + e.getMessage();
            }
            String error = problem;
            runOnUiThread(() -> {
                if (isFinishing() || isDestroyed()) return;
                getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                if (error == null) play();
                else importScreen(error, false);
            });
        }, "Disc import").start();
    }

    private void copyDisc(Uri uri) throws IOException {
        File disc = new File(getExternalFilesDir(null), "disc");
        Files.createDirectories(disc.toPath());
        File part = File.createTempFile("import-", ".part", disc);
        try {
            try (InputStream input = getContentResolver().openInputStream(uri);
                 OutputStream output = Files.newOutputStream(part.toPath())) {
                if (input == null) throw new IOException("The file is unavailable.");
                // Check the raw Mode 2 volume before copying hundreds of MB.
                // The engine performs its full retail disc check on launch.
                byte[] buffer = new byte[256 * 1024];
                new java.io.DataInputStream(input).readFully(buffer);
                int volume = 16 * 2352 + 24;
                String header = new String(buffer, StandardCharsets.ISO_8859_1);
                if (!header.startsWith("CD001", volume + 1) || !header.contains("SLUS_007.08")
                        || !header.contains("BIGFILE.DAT"))
                    throw new IOException("Select the US Soul Reaver .bin or .img file.");
                long size = ByteBuffer.wrap(buffer).order(ByteOrder.LITTLE_ENDIAN).getInt(volume + 80) * 2352L;
                output.write(buffer);
                long total = buffer.length;
                int n;
                while ((n = input.read(buffer)) != -1) {
                    if (isFinishing() || isDestroyed()) throw new IOException("Import cancelled.");
                    output.write(buffer, 0, n);
                    total += n;
                }
                if (size <= 0 || total < size || total % 2352 != 0)
                    throw new IOException("The disc image is incomplete.");
            }
            Files.move(part.toPath(), new File(disc, "Soul Reaver.bin").toPath());
        } finally {
            Files.deleteIfExists(part.toPath());
        }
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
