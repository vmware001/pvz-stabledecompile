package io.github.vmware001.pvzgodyt;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.provider.Settings;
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

import java.io.File;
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

    // ---- self-update (see AndroidUpdater.java / UpdateFileProvider.java) ----
    private boolean mUpdateCheckStarted;
    private boolean mGameLaunched;
    private AlertDialog mCheckDialog;
    private AlertDialog mUpdateDialog;
    private AlertDialog mDownloadDialog;
    private ProgressBar mDownloadBar;
    private TextView mDownloadStatus;
    private volatile boolean mDownloading;
    private volatile boolean[] mDownloadCancel;
    private AndroidUpdater.UpdateInfo mUpdateInfo;
    private File mPendingInstallApk;
    private boolean mWaitingForInstaller;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setWindowFlags();

        if (AssetDeployer.isReady(this)) {
            Log.i(TAG, "game data already deployed, starting game");
            startUpdateCheckThenLaunch();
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
                            startUpdateCheckThenLaunch();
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

    // ------------------------------------------------------------------
    // self-update: check -> download -> install (never blocks the game)
    // ------------------------------------------------------------------

    private void launchGameOnce() {
        if (mGameLaunched) {
            return;
        }
        mGameLaunched = true;
        launchGame();
    }

    private void dismissQuietly(AlertDialog theDialog) {
        if (theDialog != null) {
            try {
                theDialog.dismiss();
            } catch (RuntimeException ignored) {
            }
        }
    }

    /**
     * Runs the update check once per launch on a background thread, then either
     * shows the Chinese update dialog or continues into the game.  Any failure
     * (offline, 404, parse error) silently goes straight to the game.
     */
    private void startUpdateCheckThenLaunch() {
        if (mUpdateCheckStarted) {
            launchGameOnce();
            return;
        }
        mUpdateCheckStarted = true;
        Log.i(TAG, "update check: starting");
        try {
            mCheckDialog = new AlertDialog.Builder(this)
                    .setTitle("检查更新")
                    .setMessage("正在检查游戏更新…")
                    .setNegativeButton("跳过", (theDialog, theWhich) -> {
                        dismissQuietly(mCheckDialog);
                        mCheckDialog = null;
                        launchGameOnce();
                    })
                    .setCancelable(false)
                    .show();
        } catch (RuntimeException anError) {
            Log.w(TAG, "update check: cannot show dialog: " + anError);
        }
        new Thread(new Runnable() {
            @Override
            public void run() {
                final AndroidUpdater.CheckResult aResult =
                        AndroidUpdater.check(DeployActivity.this);
                runOnUiThread(new Runnable() {
                    @Override
                    public void run() {
                        dismissQuietly(mCheckDialog);
                        mCheckDialog = null;
                        if (isFinishing() || isDestroyed()) {
                            return;
                        }
                        if (aResult != null && aResult.hasUpdate()) {
                            showUpdateDialog(aResult);
                        } else {
                            launchGameOnce();
                        }
                    }
                });
            }
        }, "pvz-update-check").start();
    }

    private void showUpdateDialog(final AndroidUpdater.CheckResult theResult) {
        final AndroidUpdater.UpdateInfo aInfo = theResult.update;
        if (aInfo == null) {
            launchGameOnce();
            return;
        }
        mUpdateInfo = aInfo;
        String aMessage = String.format(java.util.Locale.US,
                "当前版本：v%s（%d）\n最新版本：v%s（%d）\n\n是否现在更新？",
                theResult.currentVersionName, theResult.currentVersionCode,
                aInfo.versionName, aInfo.versionCode);
        dismissQuietly(mUpdateDialog);
        mUpdateDialog = new AlertDialog.Builder(this)
                .setTitle("发现新版本 v" + aInfo.versionName)
                .setMessage(aMessage)
                .setPositiveButton("立即更新", (theDialog, theWhich) -> {
                    dismissQuietly(mUpdateDialog);
                    mUpdateDialog = null;
                    startUpdateDownload(aInfo);
                })
                .setNegativeButton("稍后", (theDialog, theWhich) -> {
                    dismissQuietly(mUpdateDialog);
                    mUpdateDialog = null;
                    launchGameOnce();
                })
                .setCancelable(false)
                .show();
    }

    private void startUpdateDownload(final AndroidUpdater.UpdateInfo theInfo) {
        mUpdateInfo = theInfo;
        if (mDownloading) {
            return;
        }
        LinearLayout aBox = new LinearLayout(this);
        aBox.setOrientation(LinearLayout.VERTICAL);
        int aPad = dp(20);
        aBox.setPadding(aPad, aPad, aPad, aPad);

        mDownloadStatus = new TextView(this);
        mDownloadStatus.setText("正在连接下载服务器…");
        mDownloadStatus.setTextSize(TypedValue.COMPLEX_UNIT_SP, 16);
        aBox.addView(mDownloadStatus);

        mDownloadBar = new ProgressBar(this, null,
                android.R.attr.progressBarStyleHorizontal);
        mDownloadBar.setMax(1000);
        LinearLayout.LayoutParams aBarParams =
                new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, dp(10));
        aBarParams.setMargins(0, dp(14), 0, 0);
        aBox.addView(mDownloadBar, aBarParams);

        final boolean[] aCancel = new boolean[]{false};
        mDownloadCancel = aCancel;
        mDownloading = true;
        dismissQuietly(mDownloadDialog);
        mDownloadDialog = new AlertDialog.Builder(this)
                .setTitle("正在下载更新")
                .setView(aBox)
                .setNegativeButton("取消", (theDialog, theWhich) -> {
                    aCancel[0] = true;
                    dismissQuietly(mDownloadDialog);
                    mDownloadDialog = null;
                    launchGameOnce();
                })
                .setCancelable(false)
                .show();

        new Thread(new Runnable() {
            @Override
            public void run() {
                File aFile = null;
                String aError = null;
                try {
                    aFile = AndroidUpdater.download(DeployActivity.this, theInfo,
                            new AndroidUpdater.DownloadListener() {
                                @Override
                                public void onProgress(final long done, final long total) {
                                    runOnUiThread(new Runnable() {
                                        @Override
                                        public void run() {
                                            updateDownloadProgress(done, total);
                                        }
                                    });
                                }
                            }, aCancel);
                } catch (Exception anException) {
                    aError = anException.toString();
                }
                final File aDownloadedFile = aFile;
                final String aFinalError = aError;
                runOnUiThread(new Runnable() {
                    @Override
                    public void run() {
                        mDownloading = false;
                        dismissQuietly(mDownloadDialog);
                        mDownloadDialog = null;
                        if (isFinishing() || isDestroyed()) {
                            return;
                        }
                        if (aDownloadedFile != null) {
                            installUpdateApk(aDownloadedFile);
                        } else if (aCancel[0] || "java.io.IOException: cancelled".equals(aFinalError)) {
                            launchGameOnce();
                        } else {
                            showDownloadFailed(theInfo, aFinalError);
                        }
                    }
                });
            }
        }, "pvz-update-download").start();
    }

    private void updateDownloadProgress(long done, long total) {
        if (mDownloadStatus == null || mDownloadBar == null) {
            return;
        }
        if (total > 0) {
            int aPermille = (int) Math.min(1000L, done * 1000L / total);
            mDownloadBar.setProgress(aPermille);
            mDownloadStatus.setText(String.format(java.util.Locale.US,
                    "已下载 %d%%（%.1f / %.1f MB）", aPermille / 10,
                    done / 1048576.0, total / 1048576.0));
        } else {
            mDownloadStatus.setText(String.format(java.util.Locale.US,
                    "已下载 %.1f MB", done / 1048576.0));
        }
    }

    private void showDownloadFailed(final AndroidUpdater.UpdateInfo theInfo, String theError) {
        new AlertDialog.Builder(this)
                .setTitle("下载更新失败")
                .setMessage("无法下载新版本：" + theError + "\n\n可以重试，或先继续当前版本的游戏。")
                .setPositiveButton("重试", (theDialog, theWhich) -> startUpdateDownload(theInfo))
                .setNegativeButton("稍后", (theDialog, theWhich) -> launchGameOnce())
                .setCancelable(false)
                .show();
    }

    private void installUpdateApk(File theApk) {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O
                && !getPackageManager().canRequestPackageInstalls()) {
            mPendingInstallApk = theApk;
            new AlertDialog.Builder(this)
                    .setTitle("需要安装权限")
                    .setMessage("首次自动更新需要允许本应用安装未知应用：\n"
                            + "设置 → 应用 → 特殊应用权限 → 安装未知应用 → 本游戏 → 允许。\n\n"
                            + "打开设置并允许后返回即可继续安装。")
                    .setPositiveButton("打开设置", (theDialog, theWhich) -> {
                        theDialog.dismiss();
                        openUnknownSourcesSettings();
                    })
                    .setNegativeButton("稍后", (theDialog, theWhich) -> {
                        theDialog.dismiss();
                        launchGameOnce();
                    })
                    .setCancelable(false)
                    .show();
            return;
        }
        launchInstaller(theApk);
    }

    private void openUnknownSourcesSettings() {
        try {
            Intent aIntent = new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,
                    Uri.parse("package:" + getPackageName()));
            startActivity(aIntent);
        } catch (RuntimeException anError) {
            Log.w(TAG, "cannot open unknown-sources settings: " + anError);
            try {
                startActivity(new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES));
            } catch (RuntimeException anError2) {
                Log.w(TAG, "cannot open generic settings: " + anError2);
                launchGameOnce();
            }
        }
    }

    private void launchInstaller(File theApk) {
        try {
            Uri aUri = UpdateFileProvider.uriFor(this, theApk);
            Intent aIntent = new Intent(Intent.ACTION_VIEW);
            aIntent.setDataAndType(aUri, "application/vnd.android.package-archive");
            aIntent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            mWaitingForInstaller = true;
            startActivity(aIntent);
            Log.i(TAG, "update install: package installer launched for " + theApk);
        } catch (RuntimeException anError) {
            mWaitingForInstaller = false;
            Log.w(TAG, "update install: cannot launch installer: " + anError);
            new AlertDialog.Builder(this)
                    .setTitle("无法启动安装器")
                    .setMessage("系统安装器没有打开（" + anError
                            + "）。\n\n可以稍后重试，或先继续当前版本的游戏。")
                    .setPositiveButton("重试", (theDialog, theWhich) ->
                            installUpdateApk(theApk))
                    .setNegativeButton("稍后", (theDialog, theWhich) -> launchGameOnce())
                    .setCancelable(false)
                    .show();
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (mWaitingForInstaller) {
            // Returned from the package installer without the app being
            // replaced (install cancelled or failed): continue into the game.
            mWaitingForInstaller = false;
            Log.i(TAG, "update install: back from installer, starting game");
            mHandler.postDelayed(new Runnable() {
                @Override
                public void run() {
                    launchGameOnce();
                }
            }, 300);
            return;
        }
        if (mPendingInstallApk != null
                && (Build.VERSION.SDK_INT < Build.VERSION_CODES.O
                    || getPackageManager().canRequestPackageInstalls())) {
            File aApk = mPendingInstallApk;
            mPendingInstallApk = null;
            launchInstaller(aApk);
        }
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
