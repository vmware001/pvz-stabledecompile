package io.github.vmware001.pvzgodyt;

import android.content.Intent;
import android.os.Build;
import android.os.Bundle;
import android.util.Log;
import android.view.KeyEvent;
import android.view.View;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.widget.RelativeLayout;
import android.window.OnBackInvokedCallback;
import android.window.OnBackInvokedDispatcher;

import org.libsdl.app.SDLActivity;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;

/**
 * SDL3 activity for the PvZ GOTY mod.
 *
 * The game reads its data (main.pak / dependency.pak / properties/) directly
 * from the app-specific external directory.  {@link DeployActivity} is the
 * launcher and makes sure that directory is populated from the APK assets
 * before this activity starts; if this activity is started directly (adb) and
 * the payload is still missing, it redirects to the deploy screen instead of
 * letting libmain.so fail on a missing pak.
 *
 * <p>Debug switches (--iz-endless, --iz-enhanced, ...) are passed without a
 * command line: {@code am start --es pvzargs "--iz-enhanced"} writes
 * {@code files/pvz_args_intent.txt}, which AndroidEntry's GetCommandLineA()
 * folds into the game's "command line".  A persistent
 * {@code files/pvz_args.txt} works the same way for repeated runs.
 */
public class PvzActivity extends SDLActivity {
    private static final String TAG = "PvzAndroid";
    /** One-line debug arguments written by the deploy/launcher flow. */
    public static final String ARGS_INTENT_FILE = "pvz_args_intent.txt";
    private OnBackInvokedCallback mBackCallback;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        if (!AssetDeployer.isReady(this)) {
            Log.i(TAG, "game data not deployed yet; handing over to DeployActivity");
            startActivity(new Intent(this, DeployActivity.class));
            finish();
            return;
        }
        applyDebugArgs();

        File extDir = getExternalFilesDir(null);
        if (extDir != null && !extDir.exists()) {
            extDir.mkdirs();
        }
        Log.i(TAG, "External files dir: " + (extDir != null ? extDir.getAbsolutePath() : "null"));

        super.onCreate(savedInstanceState);
        hideSystemUI();
        setupImeLayoutAdjustment();

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            mBackCallback = this::dispatchBackToSdl;
            getOnBackInvokedDispatcher().registerOnBackInvokedCallback(
                OnBackInvokedDispatcher.PRIORITY_DEFAULT,
                mBackCallback
            );
        }
    }

    /**
     * Writes the optional {@code pvzargs} intent extra to the file that the
     * native GetCommandLineA() reads.  A stale file is deleted so a debug run
     * does not leak into the next normal launch.
     */
    private void applyDebugArgs() {
        File aDir = AssetDeployer.dataDir(this);
        if (aDir == null) {
            return;
        }
        File aFile = new File(aDir, ARGS_INTENT_FILE);
        String aArgs = null;
        Intent aIntent = getIntent();
        if (aIntent != null) {
            aArgs = aIntent.getStringExtra("pvzargs");
        }
        try {
            if (aArgs != null && !aArgs.trim().isEmpty()) {
                FileOutputStream aOut = new FileOutputStream(aFile, false);
                try {
                    aOut.write((aArgs.trim() + "\n").getBytes());
                } finally {
                    aOut.close();
                }
                Log.i(TAG, "debug args: " + aArgs.trim());
            } else if (aFile.exists() && !aFile.delete()) {
                Log.w(TAG, "cannot delete stale " + aFile);
            }
        } catch (IOException anError) {
            Log.w(TAG, "cannot write debug args file: " + anError);
        }
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            hideSystemUI();
        }
    }

    @Override
    public void onBackPressed() {
        dispatchBackToSdl();
    }

    @Override
    protected void onDestroy() {
        if (mBackCallback != null) {
            getOnBackInvokedDispatcher().unregisterOnBackInvokedCallback(mBackCallback);
            mBackCallback = null;
        }
        super.onDestroy();
    }

    private void dispatchBackToSdl() {
        // Android back = the PC "ESC" key: in a level it opens the game menu
        // (from which MAIN MENU is reachable), in dialogs it cancels them.
        // SDL maps KEYCODE_BACK to SDLK_AC_BACK, which the game does not know,
        // so send the ESC key explicitly.
        SDLActivity.onNativeKeyDown(KeyEvent.KEYCODE_ESCAPE);
        SDLActivity.onNativeKeyUp(KeyEvent.KEYCODE_ESCAPE);
    }

    private void hideSystemUI() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            Window window = getWindow();
            window.setDecorFitsSystemWindows(false);
            WindowInsetsController controller = window.getInsetsController();
            if (controller != null) {
                controller.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars());
                controller.setSystemBarsBehavior(
                    WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            }
        } else {
            getWindow().getDecorView().setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                | View.SYSTEM_UI_FLAG_FULLSCREEN
                | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
        }
    }

    private void setupImeLayoutAdjustment() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_NOTHING);
            View content = findViewById(android.R.id.content);
            content.setOnApplyWindowInsetsListener((v, insets) -> {
                int shift = 0;
                if (insets.isVisible(WindowInsets.Type.ime()) && mTextEdit != null) {
                    int imeBottom = insets.getInsets(WindowInsets.Type.ime()).bottom;
                    View dummyEdit = mTextEdit;
                    if (dummyEdit.getLayoutParams() instanceof RelativeLayout.LayoutParams) {
                        RelativeLayout.LayoutParams p = (RelativeLayout.LayoutParams) dummyEdit.getLayoutParams();
                        shift = Math.max(0, p.topMargin + p.height - (v.getHeight() - imeBottom));
                    }
                }
                mLayout.setTranslationY(-shift);
                return v.onApplyWindowInsets(insets);
            });
        } else {
            getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_PAN);
        }
    }

    @Override
    protected String[] getLibraries() {
        return new String[]{"main"};
    }

    @Override
    public void setRequestedOrientation(int requestedOrientation) {
        if (requestedOrientation == android.content.pm.ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE) {
            requestedOrientation = android.content.pm.ActivityInfo.SCREEN_ORIENTATION_USER_LANDSCAPE;
        }
        super.setRequestedOrientation(requestedOrientation);
    }
}
