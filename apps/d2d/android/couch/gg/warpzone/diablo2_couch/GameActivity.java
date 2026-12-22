// SPDX-License-Identifier: GPL-3.0-or-later
// Fork (Diablo 2 Couch, docs/WARPZONE.md "Android"): SDL's activity, in the
// :game process, with what the Warpzone launcher handed StartActivity in the
// game's environment before SDL loads libmain.so: WARPZONE_HOME in the app's
// own files, the launcher's server, vanilla mode and settings, and its players
// for couch_wz (wz_adopt_players / wz_adopt_identity). warpzone.args become
// d2d's command line, which libwarpzone reads (wz_warp_launch_json).
package gg.warpzone.diablo2_couch;

import android.content.Intent;
import android.os.Bundle;
import android.system.ErrnoException;
import android.system.Os;
import android.util.Log;

import org.libsdl.app.SDLActivity;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;

public class GameActivity extends SDLActivity {
    private static final String TAG = "d2couch";
    private String[] arguments = new String[0];

    @Override
    protected void onCreate(Bundle state) {
        apply(getIntent());
        super.onCreate(state);
        // No focus frame round the game: Android draws one on the focused
        // view after a key (Back, a keyboard, a pad), a green edge on screen.
        if (mSurface != null) mSurface.setDefaultFocusHighlightEnabled(false);
        if (mLayout != null) mLayout.setDefaultFocusHighlightEnabled(false);
    }

    // A running game is restarted by StartActivity (a new process), so a new
    // intent here only brings it to the front.
    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
    }

    @Override
    protected String[] getArguments() {
        return arguments;
    }

    private void apply(Intent intent) {
        String[] args = intent.getStringArrayExtra("warpzone.args");
        arguments = args != null ? args : new String[0];
        File home = new File(getFilesDir(), "warpzone");
        if (!home.isDirectory() && !home.mkdirs()) Log.w(TAG, "no " + home);
        set("WARPZONE_HOME", home.getPath());
        set("WARPZONE_ARGS", String.join("\n", arguments));
        set("WARPZONE_VANILLA", intent.getBooleanExtra("warpzone.vanilla", false) ? "1" : "0");
        set("WARPZONE_SERVER", intent.getStringExtra("warpzone.server"));
        set("D2COUCH_WZ_PLAYERS", intent.getStringExtra("warpzone.players"));
        set("D2COUCH_WZ_IDENTITY", intent.getStringExtra("warpzone.identity"));
        // The launcher's settings for all games: libwarpzone reads them from
        // $WARPZONE_SETTINGS, so they go into a file of the game's own.
        String settings = intent.getStringExtra("warpzone.settings");
        File file = new File(getFilesDir(), "launcher-settings.json");
        if (settings != null && !settings.isEmpty()) {
            try (FileOutputStream out = new FileOutputStream(file)) {
                out.write(settings.getBytes(StandardCharsets.UTF_8));
                set("WARPZONE_SETTINGS", file.getPath());
            } catch (IOException e) {
                Log.w(TAG, "launcher settings: " + e);
                set("WARPZONE_SETTINGS", null);
            }
        } else {
            set("WARPZONE_SETTINGS", null);
        }
    }

    // A process keeps its environment: what this start lacks is unset.
    private static void set(String name, String value) {
        try {
            if (value == null || value.isEmpty()) Os.unsetenv(name);
            else Os.setenv(name, value, true);
        } catch (ErrnoException e) {
            Log.w(TAG, name + ": " + e);
        }
    }
}
