package io.github.vmware001.pvzgodyt;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.util.Log;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.TextView;

import java.util.Locale;

/**
 * Launcher activity: makes sure the game payload exists in the app's data
 * directory (first launch copies it out of the APK assets) and then hands over
 * to {@link PvzActivity}.
 *
 * <p>Normally this activity is invisible: when the payload is already deployed
 * it immediately starts the game.  On first launch (or after the data was
 * cleared/partially deleted) it shows the copy progress with a real progress
 * bar and a stall watchdog, and reports failures with a retry dialog.
 */
public class DeployActivity extends Activity {
    private static final String TAG = AssetDeployer.TAG;
    private static final long WATCHDOG_TIMEOUT_MS = 75000L;

    private TextView mTitle;
    private TextView mStatus;
    private TextView mDetail;
    private TextView mHint;
    private ProgressBar mProgress;

    private volatile boolean mDeploying;
    private volatile boolean mStallReported;
    private volatile long mLastProgressAt;
    private volatile boolean[] mCancelFlag;
    private final Handler mHandler = new Handler(Looper.getMainLooper());

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setWindowFlags();

        if (AssetDeployer.isReady(this)) {
            Log.i(TAG, "game data already deployed, starting game");
            launchGame();
            return;
        }

        Log.i(TAG, "game data missing/incomplete: starting first-launch deployment");
        setContentView(buildUi());
        hideSystemUI();
        startDeployment();
    }

    private int dp(float theValue) {
        return (int) TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, theValue,
                getResources().getDisplayMetrics());
    }

    private View buildUi() {
        LinearLayout aRoot = new LinearLayout(this);
        aRoot.setOrientation(LinearLayout.VERTICAL);
        aRoot.setGravity(Gravity.CENTER);
        aRoot.setBackgroundColor(0xFF101418);
        int aPad = dp(32);
        aRoot.setPadding(aPad, aPad, aPad, aPad);

        mTitle = new TextView(this);
        mTitle.setText("Plants vs. Zombies GOTY");
        mTitle.setTextColor(0xFFFFFFFF);
        mTitle.setTextSize(TypedValue.COMPLEX_UNIT_SP, 26);
        mTitle.setGravity(Gravity.CENTER);
        aRoot.addView(mTitle);

        TextView aSubtitle = new TextView(this);
        aSubtitle.setText("Preparing game data (first launch only)");
        aSubtitle.setTextColor(0xFFB8C4D0);
        aSubtitle.setTextSize(TypedValue.COMPLEX_UNIT_SP, 16);
        aSubtitle.setGravity(Gravity.CENTER);
        aSubtitle.setPadding(0, dp(8), 0, dp(24));
        aRoot.addView(aSubtitle);

        mProgress = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        mProgress.setMax(1000);
        LinearLayout.LayoutParams aBarParams =
                new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, dp(12));
        aBarParams.setMargins(dp(16), 0, dp(16), dp(16));
        aRoot.addView(mProgress, aBarParams);

        mStatus = new TextView(this);
        mStatus.setTextColor(0xFFFFFFFF);
        mStatus.setTextSize(TypedValue.COMPLEX_UNIT_SP, 18);
        mStatus.setGravity(Gravity.CENTER);
        mStatus.setText("Checking game data…");
        aRoot.addView(mStatus);

        mDetail = new TextView(this);
        mDetail.setTextColor(0xFF8FA4B8);
        mDetail.setTextSize(TypedValue.COMPLEX_UNIT_SP, 13);
        mDetail.setGravity(Gravity.CENTER);
        mDetail.setPadding(0, dp(6), 0, dp(20));
        aRoot.addView(mDetail);

        mHint = new TextView(this);
        mHint.setText("One-time copy from the APK. Do not close the app.");
        mHint.setTextColor(0xFF6C7B8A);
        mHint.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        mHint.setGravity(Gravity.CENTER);
        aRoot.addView(mHint);

        return aRoot;
    }

    private void startDeployment() {
        mDeploying = true;
        mStallReported = false;
        mLastProgressAt = SystemClock.elapsedRealtime();
        final boolean[] aCancel = new boolean[]{false};
        mCancelFlag = aCancel;

        new Thread(new Runnable() {
            @Override
            public void run() {
                final String aError = AssetDeployer.deploy(DeployActivity.this,
                        new AssetDeployer.ProgressListener() {
                            @Override
                            public void onProgress(long done, long total, String path) {
                                mLastProgressAt = SystemClock.elapsedRealtime();
                                final long aDone = done;
                                final long aTotal = total;
                                final String aPath = path;
                                runOnUiThread(new Runnable() {
                                    @Override
                                    public void run() {
                                        updateProgress(aDone, aTotal, aPath);
                                    }
                                });
                            }
                        }, aCancel);
                runOnUiThread(new Runnable() {
                    @Override
                    public void run() {
                        mDeploying = false;
                        if (aError == null) {
                            launchGame();
                        } else if ("cancelled".equals(aError)) {
                            finish();
                        } else if (!mStallReported) {
                            showFailure(aError);
                        }
                    }
                });
            }
        }, "pvz-asset-deploy").start();

        mHandler.postDelayed(new Runnable() {
            @Override
            public void run() {
                if (!mDeploying) {
                    return;
                }
                if (SystemClock.elapsedRealtime() - mLastProgressAt > WATCHDOG_TIMEOUT_MS) {
                    mStallReported = true;
                    mCancelFlag[0] = true;
                    showFailure(String.format(Locale.US,
                            "The copy stopped making progress for %d seconds.",
                            WATCHDOG_TIMEOUT_MS / 1000));
                    return;
                }
                mHandler.postDelayed(this, 1000);
            }
        }, 1000);
    }

    private void updateProgress(long done, long total, String path) {
        if (total <= 0) {
            return;
        }
        int aPermille = (int) Math.min(1000L, done * 1000L / total);
        mProgress.setProgress(aPermille);
        mStatus.setText(String.format(Locale.US, "%d%%  (%.1f / %.1f MB)",
                aPermille / 10, done / 1048576.0, total / 1048576.0));
        mDetail.setText(path);
    }

    private void showFailure(String theMessage) {
        mHint.setText("Deployment failed - see the message below.");
        String aText = theMessage
                + "\n\nNothing is lost: already copied data is kept and the copy resumes on retry."
                + "\n\nThe details are also stored in "
                + AssetDeployer.ERROR_NAME + " next to the game data.";
        new AlertDialog.Builder(this)
                .setTitle("Game data deployment failed")
                .setMessage(aText)
                .setPositiveButton("Retry", (theDialog, theWhich) -> {
                    mProgress.setProgress(0);
                    mDetail.setText("");
                    mHint.setText("One-time copy from the APK. Do not close the app.");
                    startDeployment();
                })
                .setNegativeButton("Exit", (theDialog, theWhich) -> finish())
                .setCancelable(false)
                .show();
    }

    private void launchGame() {
        Intent aIntent = new Intent(this, PvzActivity.class);
        Intent aSource = getIntent();
        if (aSource != null) {
            String aExtraArgs = aSource.getStringExtra("pvzargs");
            if (aExtraArgs != null) {
                aIntent.putExtra("pvzargs", aExtraArgs);
            }
        }
        startActivity(aIntent);
        finish();
    }

    @Override
    public void onBackPressed() {
        if (!mDeploying) {
            finish();
            return;
        }
        new AlertDialog.Builder(this)
                .setTitle("Stop deployment?")
                .setMessage("The copy is resumable, but the game cannot start until it is complete.")
                .setPositiveButton("Stop", (theDialog, theWhich) -> {
                    if (mCancelFlag != null) {
                        mCancelFlag[0] = true;
                    }
                    finish();
                })
                .setNegativeButton("Continue", null)
                .show();
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            hideSystemUI();
        }
    }

    private void setWindowFlags() {
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    }

    private void hideSystemUI() {
        try {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
                Window aWindow = getWindow();
                aWindow.setDecorFitsSystemWindows(false);
                WindowInsetsController aController = aWindow.getInsetsController();
                if (aController != null) {
                    aController.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars());
                    aController.setSystemBarsBehavior(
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
        } catch (RuntimeException anError) {
            // The window is not ready yet (early onCreate); the focus callback
            // retries once the activity is visible.
            Log.w(TAG, "hideSystemUI: " + anError);
        }
    }
}
