package com.wsgmilo.tiktok3dscast;

import android.app.Activity;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Matrix;
import android.media.MediaMetadataRetriever;
import android.net.Uri;
import android.os.Bundle;
import android.os.ParcelFileDescriptor;
import android.text.InputType;
import android.view.Gravity;
import android.view.View;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Toast;

import java.io.ByteArrayOutputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.ArrayList;
import java.util.List;

// Sends pictures to a 3DS that runs the page server. The phone decodes the
// video with its own hardware, so the 3DS only has to show small pictures.
public class MainActivity extends Activity {
    private static final int PICK = 42;
    private static final int FPS = 8;
    private static final int MAX_SECONDS = 20;
    private static final int W = 400, H = 240;

    private EditText addr;
    private TextView status;
    private Uri video;
    private volatile boolean running;
    private Thread worker;

    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(48, 64, 48, 48);

        TextView title = new TextView(this);
        title.setText("TikTok 3DS Cast");
        title.setTextSize(26);
        title.setGravity(Gravity.CENTER);
        root.addView(title);

        TextView help = new TextView(this);
        help.setText("1. On the 3DS, press L. The bottom screen shows an address.\n"
                + "2. Type that address here.\n"
                + "3. Pick a video, then press send.\n\n"
                + "The phone sends pictures. The 3DS has no video decoder, so the clip is not smooth.");
        help.setTextSize(15);
        help.setPadding(0, 24, 0, 24);
        root.addView(help);

        addr = new EditText(this);
        addr.setHint("192.168.1.42:8080");
        addr.setInputType(InputType.TYPE_CLASS_TEXT);
        addr.setTextSize(18);
        root.addView(addr);

        Button pick = new Button(this);
        pick.setText("1. Pick a video");
        pick.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType("video/*");
                startActivityForResult(i, PICK);
            }
        });
        root.addView(pick);

        Button send = new Button(this);
        send.setText("2. Send to the 3DS");
        send.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                start();
            }
        });
        root.addView(send);

        Button stop = new Button(this);
        stop.setText("Stop");
        stop.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                stop();
            }
        });
        root.addView(stop);

        status = new TextView(this);
        status.setTextSize(16);
        status.setPadding(0, 24, 0, 0);
        status.setText("Ready.");
        root.addView(status);

        setContentView(root);
    }

    @Override
    protected void onActivityResult(int req, int res, Intent data) {
        super.onActivityResult(req, res, data);
        if (req == PICK && res == RESULT_OK && data != null && data.getData() != null) {
            video = data.getData();
            try {
                getContentResolver().takePersistableUriPermission(video,
                        Intent.FLAG_GRANT_READ_URI_PERMISSION);
            } catch (Exception ignored) {
            }
            say("Video ready. Press 2.");
        }
    }

    private void say(final String s) {
        runOnUiThread(new Runnable() {
            public void run() {
                status.setText(s);
            }
        });
    }

    private String base() {
        String a = addr.getText().toString().trim();
        if (a.startsWith("http://")) a = a.substring(7);
        if (a.endsWith("/")) a = a.substring(0, a.length() - 1);
        return "http://" + a;
    }

    private void stop() {
        running = false;
        say("Stopped.");
    }

    private void start() {
        if (video == null) {
            Toast.makeText(this, "Pick a video first.", Toast.LENGTH_SHORT).show();
            return;
        }
        if (running) return;
        final String where = base();
        final Uri uri = video;
        running = true;
        say("Reading the video...");

        worker = new Thread(new Runnable() {
            public void run() {
                try {
                    List<byte[]> frames = buildFrames(uri);
                    if (frames.isEmpty()) {
                        say("No pictures. Try a shorter clip.");
                        running = false;
                        return;
                    }
                    say(frames.size() + " pictures ready. Sending...");
                    int sent = 0, fails = 0;
                    while (running) {
                        for (int i = 0; i < frames.size() && running; i++) {
                            long t0 = System.currentTimeMillis();
                            if (post(where, frames.get(i))) {
                                sent++;
                                fails = 0;
                            } else {
                                fails++;
                                if (fails == 1) say("Cannot reach the 3DS. Check the address and Wi-Fi.");
                                if (fails > 20) { running = false; break; }
                            }
                            if (sent % 8 == 0) say("Sent " + sent + " pictures.");
                            long used = System.currentTimeMillis() - t0;
                            long wait = 1000L / FPS - used;
                            if (wait > 5) Thread.sleep(wait);
                        }
                    }
                    say("Done. Sent " + sent + " pictures.");
                } catch (Exception e) {
                    say("Error: " + e.getMessage());
                }
                running = false;
            }
        });
        worker.start();
    }

    private List<byte[]> buildFrames(Uri uri) throws Exception {
        List<byte[]> out = new ArrayList<byte[]>();
        MediaMetadataRetriever r = new MediaMetadataRetriever();
        ParcelFileDescriptor pfd = getContentResolver().openFileDescriptor(uri, "r");
        r.setDataSource(pfd.getFileDescriptor());

        int ms = 0;
        try {
            ms = Integer.parseInt(r.extractMetadata(MediaMetadataRetriever.METADATA_KEY_DURATION));
        } catch (Exception ignored) {
        }
        if (ms <= 0) ms = 8000;
        int limit = Math.min(ms, MAX_SECONDS * 1000);

        int rot = 0;
        try {
            rot = Integer.parseInt(r.extractMetadata(MediaMetadataRetriever.METADATA_KEY_VIDEO_ROTATION));
        } catch (Exception ignored) {
        }

        int step = 1000 / FPS;
        for (int t = 0; t < limit && running; t += step) {
            Bitmap fm = null;
            try {
                fm = r.getFrameAtTime(t * 1000L, MediaMetadataRetriever.OPTION_CLOSEST);
            } catch (Exception ignored) {
            }
            if (fm == null) continue;

            if (rot == 90 || rot == 270) {
                Matrix m = new Matrix();
                m.postRotate(rot);
                Bitmap rb = Bitmap.createBitmap(fm, 0, 0, fm.getWidth(), fm.getHeight(), m, true);
                if (rb != fm) fm.recycle();
                fm = rb;
            }

            Bitmap frame = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888);
            Canvas cv = new Canvas(frame);
            cv.drawColor(Color.BLACK);

            float sc = Math.min((float) W / fm.getWidth(), (float) H / fm.getHeight());
            int dw = Math.max(1, (int) (fm.getWidth() * sc));
            int dh = Math.max(1, (int) (fm.getHeight() * sc));
            Bitmap scaled = Bitmap.createScaledBitmap(fm, dw, dh, true);
            cv.drawBitmap(scaled, (W - dw) / 2f, (H - dh) / 2f, null);
            scaled.recycle();
            fm.recycle();

            ByteArrayOutputStream bos = new ByteArrayOutputStream();
            frame.compress(Bitmap.CompressFormat.JPEG, 60, bos);
            frame.recycle();
            out.add(bos.toByteArray());

            int pct = (t * 100) / Math.max(1, limit);
            say("Reading the video... " + pct + "%");
        }
        r.release();
        pfd.close();
        return out;
    }

    private boolean post(String where, byte[] jpeg) {
        HttpURLConnection c = null;
        try {
            c = (HttpURLConnection) new URL(where + "/f").openConnection();
            c.setRequestMethod("POST");
            c.setDoOutput(true);
            c.setConnectTimeout(3000);
            c.setReadTimeout(3000);
            c.setFixedLengthStreamingMode(jpeg.length);
            c.setRequestProperty("Content-Type", "image/jpeg");
            OutputStream os = c.getOutputStream();
            os.write(jpeg);
            os.flush();
            os.close();
            return c.getResponseCode() == 200;
        } catch (Exception e) {
            return false;
        } finally {
            if (c != null) c.disconnect();
        }
    }

    @Override
    protected void onDestroy() {
        running = false;
        super.onDestroy();
    }
}
