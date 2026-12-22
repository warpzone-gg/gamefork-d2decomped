// SPDX-License-Identifier: GPL-3.0-or-later
// Fork (Diablo 2 Couch, docs/WARPZONE.md "Android"): the app's launch
// activity, the one the Warpzone launcher starts. It
//  - copies the player's game files into the app's own folder once
//    (Android/data/<package>/files, where d2d looks for its MPQs): a folder
//    chosen with Android's picker, opened at Download/Warpzone/diablo2-couch,
//    where the launcher saves the files it got from the player's other devices;
//  - sends a fault report d2d left there (fault-report.txt, components/couch/
//    fault_report.hpp: no curl on Android) to the Warpzone server, in the
//    background;
//  - starts the game (GameActivity, process :game) with the launcher's extras,
//    restarting a running game when the launcher asks for a new start
//    (FLAG_ACTIVITY_CLEAR_TOP: new arguments, the other mode, another player).
package gg.warpzone.diablo2_couch;

import android.app.Activity;
import android.app.ActivityManager;
import android.content.ContentResolver;
import android.content.Intent;
import android.database.Cursor;
import android.graphics.Color;
import android.net.Uri;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.Process;
import android.os.StatFs;
import android.provider.DocumentsContract;
import android.util.Log;
import android.view.Gravity;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

public class StartActivity extends Activity {
    private static final String TAG = "d2couch";
    private static final int PICK = 1;
    private Intent launch;
    private TextView message;
    private Button choose;

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        handle(getIntent());
    }

    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        setIntent(intent);
        handle(intent);
    }

    private void handle(Intent intent) {
        launch = intent;
        sendFaultReport(intent.getStringExtra("warpzone.server"));
        if (hasGame()) start();
        else showImport(Text.NEED);
    }

    // ---- the game -----------------------------------------------------------

    private File files() {
        File dir = getExternalFilesDir(null);
        return dir != null ? dir : getFilesDir();
    }

    private boolean hasGame() {
        String[] names = files().list();
        boolean data = false, exp = false;
        if (names != null) for (String name : names) {
            data |= name.equalsIgnoreCase("d2data.mpq");
            exp |= name.equalsIgnoreCase("d2exp.mpq");
        }
        return data && exp;
    }

    private void start() {
        final Intent game = new Intent(this, GameActivity.class);
        if (launch.getExtras() != null) game.putExtras(launch.getExtras());
        String[] args = launch.getStringArrayExtra("warpzone.args");
        boolean restart = (launch.getFlags() & Intent.FLAG_ACTIVITY_CLEAR_TOP) != 0 || (args != null && args.length > 0);
        final int pid = restart ? gamePid() : 0;
        if (pid == 0) {
            startActivity(game);
            finish();
            return;
        }
        // A restart asked for is no crash: the game's running mark goes
        // first (components/couch/fault_report.hpp).
        if (!new File(files(), "d2d.running").delete()) Log.i(TAG, "no running mark");
        Process.killProcess(pid);
        final Handler handler = new Handler(Looper.getMainLooper());
        handler.postDelayed(new Runnable() {
            int tries;
            @Override public void run() {
                if (gamePid() != 0 && ++tries < 40) { handler.postDelayed(this, 50); return; }
                startActivity(game);
                finish();
            }
        }, 50);
    }

    private int gamePid() {
        ActivityManager manager = getSystemService(ActivityManager.class);
        List<ActivityManager.RunningAppProcessInfo> running = manager != null ? manager.getRunningAppProcesses() : null;
        if (running != null) for (ActivityManager.RunningAppProcessInfo info : running)
            if (info.processName.equals(getPackageName() + ":game")) return info.pid;
        return 0;
    }

    // ---- importing the game files --------------------------------------------

    private void showImport(int text, Object... args) {
        if (message == null) {
            LinearLayout layout = new LinearLayout(this);
            layout.setOrientation(LinearLayout.VERTICAL);
            layout.setGravity(Gravity.CENTER);
            layout.setBackgroundColor(Color.BLACK);
            int pad = (int) (32 * getResources().getDisplayMetrics().density);
            layout.setPadding(pad, pad, pad, pad);
            TextView title = new TextView(this);
            title.setText("Diablo 2 Couch");
            title.setTextColor(Color.rgb(0xd6, 0xb3, 0x6a));
            title.setTextSize(28);
            title.setGravity(Gravity.CENTER);
            layout.addView(title);
            message = new TextView(this);
            message.setTextColor(Color.rgb(0xe0, 0xe0, 0xe0));
            message.setTextSize(17);
            message.setGravity(Gravity.CENTER);
            message.setPadding(0, pad / 2, 0, pad / 2);
            layout.addView(message);
            choose = new Button(this);
            choose.setText(Text.get(Text.CHOOSE));
            choose.setOnClickListener(v -> pick());
            layout.addView(choose);
            setContentView(layout);
        }
        message.setText(String.format(Locale.getDefault(), Text.get(text), args));
        choose.setEnabled(true);
    }

    private void pick() {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
        intent.putExtra(DocumentsContract.EXTRA_INITIAL_URI, DocumentsContract.buildDocumentUri(
                "com.android.externalstorage.documents", "primary:Download/Warpzone/diablo2-couch"));
        try {
            startActivityForResult(intent, PICK);
        } catch (RuntimeException e) {
            showImport(Text.FAILED, e.getMessage());
        }
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request != PICK || result != RESULT_OK || data == null || data.getData() == null) return;
        final Uri tree = data.getData();
        choose.setEnabled(false);
        message.setText("…");
        new Thread(() -> copyFrom(tree), "d2couch-import").start();
    }

    private static final class Doc {
        final String id, name, mime;
        final long size;
        Doc(String id, String name, String mime, long size) { this.id = id; this.name = name; this.mime = mime; this.size = size; }
        boolean folder() { return DocumentsContract.Document.MIME_TYPE_DIR.equals(mime); }
    }

    private List<Doc> children(Uri tree, String id) {
        List<Doc> out = new ArrayList<>();
        Uri uri = DocumentsContract.buildChildDocumentsUriUsingTree(tree, id);
        String[] columns = { DocumentsContract.Document.COLUMN_DOCUMENT_ID, DocumentsContract.Document.COLUMN_DISPLAY_NAME,
                DocumentsContract.Document.COLUMN_MIME_TYPE, DocumentsContract.Document.COLUMN_SIZE };
        try (Cursor cursor = getContentResolver().query(uri, columns, null, null, null)) {
            while (cursor != null && cursor.moveToNext())
                out.add(new Doc(cursor.getString(0), cursor.getString(1), cursor.getString(2), cursor.isNull(3) ? 0 : cursor.getLong(3)));
        }
        return out;
    }

    // What d2d reads (the descriptor's [[data]] copy): the MPQs, the 1.14d patch
    // installer, Game.exe and D2Client.dll for the version check.
    private static boolean wanted(String name) {
        String lower = name.toLowerCase(Locale.ROOT);
        return (lower.startsWith("d2") && lower.endsWith(".mpq")) || lower.equals("patch_d2.mpq") || lower.equals("game.exe")
                || lower.equals("d2client.dll") || lower.equals("lodpatch_114d.exe");
    }

    // The shallowest folder (four levels at most) that holds d2exp.mpq.
    private List<Doc> gameFolder(Uri tree) {
        List<String> level = new ArrayList<>();
        level.add(DocumentsContract.getTreeDocumentId(tree));
        for (int depth = 0; depth < 5 && !level.isEmpty(); ++depth) {
            List<String> next = new ArrayList<>();
            for (String id : level) {
                List<Doc> docs = children(tree, id);
                for (Doc doc : docs) if (!doc.folder() && doc.name.equalsIgnoreCase("d2exp.mpq")) return docs;
                for (Doc doc : docs) if (doc.folder()) next.add(doc.id);
            }
            level = next;
        }
        return null;
    }

    private void copyFrom(Uri tree) {
        try {
            List<Doc> folder = gameFolder(tree);
            if (folder == null) { ui(Text.NOT_FOUND); return; }
            List<Doc> copy = new ArrayList<>();
            long bytes = 0;
            for (Doc doc : folder) if (!doc.folder() && wanted(doc.name)) { copy.add(doc); bytes += doc.size; }
            File dir = files();
            if (!dir.isDirectory() && !dir.mkdirs()) throw new IOException("no " + dir);
            if (new StatFs(dir.getPath()).getAvailableBytes() < bytes + (64L << 20)) { ui(Text.SPACE, (bytes >> 20) + 64); return; }
            ContentResolver resolver = getContentResolver();
            byte[] buffer = new byte[1 << 20];
            for (int i = 0; i < copy.size(); ++i) {
                Doc doc = copy.get(i);
                ui(Text.COPYING, doc.name, i + 1, copy.size());
                File part = new File(dir, doc.name + ".part");
                try (InputStream in = resolver.openInputStream(DocumentsContract.buildDocumentUriUsingTree(tree, doc.id));
                     OutputStream out = new FileOutputStream(part)) {
                    if (in == null) throw new IOException(doc.name);
                    for (int n; (n = in.read(buffer)) > 0; ) out.write(buffer, 0, n);
                }
                if (!part.renameTo(new File(dir, doc.name))) throw new IOException(doc.name);
            }
            runOnUiThread(() -> { if (hasGame()) start(); else showImport(Text.NOT_FOUND); });
        } catch (IOException | RuntimeException e) {
            Log.w(TAG, "import", e);
            ui(Text.FAILED, String.valueOf(e.getMessage()));
        }
    }

    private void ui(int text, Object... args) { runOnUiThread(() -> showImport(text, args)); }

    // ---- fault reports ----------------------------------------------------------

    private void sendFaultReport(String server) {
        final File pending = new File(files(), "fault-report.txt");
        if (!pending.isFile()) return;
        String base = server != null && !server.isEmpty() ? server : CouchBuild.SERVER;
        while (base.endsWith("/")) base = base.substring(0, base.length() - 1);
        if (base.isEmpty()) return;
        final String url = base + "/api/v1/feedback";
        new Thread(() -> {
            try {
                String line;
                try (BufferedReader in = new BufferedReader(new InputStreamReader(new FileInputStream(pending), StandardCharsets.UTF_8))) {
                    line = in.readLine();
                }
                if (line == null || line.isEmpty()) { pending.delete(); return; }
                HttpURLConnection connection = (HttpURLConnection) new URL(url).openConnection();
                connection.setConnectTimeout(8000);
                connection.setReadTimeout(8000);
                connection.setRequestMethod("POST");
                connection.setDoOutput(true);
                connection.setRequestProperty("Content-Type", "application/json");
                try (OutputStream out = connection.getOutputStream()) { out.write(feedbackJson(line).getBytes(StandardCharsets.UTF_8)); }
                int code = connection.getResponseCode();
                connection.disconnect();
                if (code / 100 == 2) pending.delete();
            } catch (IOException | RuntimeException e) {
                Log.i(TAG, "fault report not sent: " + e);
            }
        }, "d2couch-report").start();
    }

    // As fault_report.hpp's feedback_json: the line is the title, "v..." its version.
    static String feedbackJson(String line) {
        StringBuilder title = new StringBuilder();
        for (char c : line.substring(0, Math.min(line.length(), 160)).toCharArray()) {
            if (c == '"' || c == '\\') title.append('\\');
            if (c >= 0x20) title.append(c);
        }
        String version = "";
        int at = title.indexOf(" v");
        if (at >= 0) {
            int end = title.indexOf(" ", at + 1);
            version = title.substring(at + 1, end < 0 ? title.length() : end);
        }
        return "{\"game\":\"diablo2-couch\",\"kind\":\"crash\",\"title\":\"" + title + "\",\"version\":\"" + version + "\",\"client\":\"d2d\"}";
    }
}
