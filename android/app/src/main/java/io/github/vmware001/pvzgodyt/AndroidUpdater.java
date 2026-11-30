package io.github.vmware001.pvzgodyt;

import android.content.Context;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.os.Build;
import android.util.Log;

import java.io.BufferedReader;
import java.io.Closeable;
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
import java.util.LinkedHashMap;
import java.util.Locale;
import java.util.Map;

/**
 * APK self-update support for the Android port.
 *
 * <p>The update feed is a small key=value text file published next to the APKs:
 *
 * <pre>
 * versionCode=1450
 * versionName=1.45
 * arm64-v8a=pvz-goty-android-arm64-v8a.apk
 * x86_64=pvz-goty-android-x86_64.apk
 * </pre>
 *
 * <p>The URL is fixed to the public release directory.  For local testing a
 * one-line {@code files/update_url.txt} may override it (e.g. a version file
 * served from a LAN HTTP server); this file is never created by the app itself.
 *
 * <p>All network work happens on a caller-supplied background thread.  The
 * update check is best-effort: any failure is logged and the caller continues
 * to start the game, exactly as before the update feature existed.
 */
public final class AndroidUpdater {
    public static final String TAG = AssetDeployer.TAG;

    /** Public release feed (published to the PC nginx /pvz/android/ share). */
    public static final String DEFAULT_VERSION_URL =
            "https://cf.a0x7fff.site/pvz/android/version.txt";
    /** Optional local override, read from the app's external files dir. */
    public static final String URL_OVERRIDE_NAME = "update_url.txt";

    public static final String UPDATE_DIR_NAME = "updates";
    public static final String DOWNLOAD_FILE_NAME = "pvz-goty-update.apk";

    private static final int CONNECT_TIMEOUT_MS = 6000;
    private static final int READ_TIMEOUT_MS = 8000;
    private static final int BUFFER_SIZE = 64 * 1024;
    private static final String USER_AGENT = "PvZ-GOTY-Android";

    private AndroidUpdater() {
    }

    /** Parsed update manifest. */
    public static final class UpdateInfo {
        public final int versionCode;
        public final String versionName;
        public final String apkFileName;
        public final String apkUrl;

        UpdateInfo(int versionCode, String versionName, String apkFileName, String apkUrl) {
            this.versionCode = versionCode;
            this.versionName = versionName;
            this.apkFileName = apkFileName;
            this.apkUrl = apkUrl;
        }
    }

    /** Result of one update check. {@code update == null} means "up to date". */
    public static final class CheckResult {
        public final UpdateInfo update;
        public final String error;
        public final String feedUrl;
        public final int currentVersionCode;
        public final String currentVersionName;

        CheckResult(UpdateInfo update, String error, String feedUrl,
                    int currentVersionCode, String currentVersionName) {
            this.update = update;
            this.error = error;
            this.feedUrl = feedUrl;
            this.currentVersionCode = currentVersionCode;
            this.currentVersionName = currentVersionName;
        }

        public boolean hasUpdate() {
            return update != null;
        }
    }

    public interface DownloadListener {
        void onProgress(long done, long total);
    }

    // ------------------------------------------------------------------
    // version info
    // ------------------------------------------------------------------

    private static String currentVersionName(Context context) {
        try {
            PackageInfo aInfo = context.getPackageManager()
                    .getPackageInfo(context.getPackageName(), 0);
            return aInfo.versionName != null ? aInfo.versionName : "?";
        } catch (PackageManager.NameNotFoundException anError) {
            return "?";
        }
    }

    @SuppressWarnings("deprecation")
    private static int currentVersionCode(Context context) {
        try {
            PackageInfo aInfo = context.getPackageManager()
                    .getPackageInfo(context.getPackageName(), 0);
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
                return (int) aInfo.getLongVersionCode();
            }
            return aInfo.versionCode;
        } catch (PackageManager.NameNotFoundException anError) {
            return 0;
        }
    }

    /** The feed URL, honouring the optional {@code files/update_url.txt} override. */
    public static String versionUrl(Context context) {
        try {
            File aBase = AssetDeployer.dataDir(context);
            if (aBase != null) {
                File aOverride = new File(aBase, URL_OVERRIDE_NAME);
                if (aOverride.isFile()) {
                    String aText = readSmallText(aOverride);
                    if (aText != null && !aText.trim().isEmpty()) {
                        String aUrl = aText.trim().split("\\s+")[0];
                        Log.i(TAG, "update check: using override URL " + aUrl);
                        return aUrl;
                    }
                }
            }
        } catch (Exception anError) {
            Log.w(TAG, "update check: cannot read URL override: " + anError);
        }
        return DEFAULT_VERSION_URL;
    }

    private static String readSmallText(File theFile) {
        if (!theFile.isFile()) {
            return null;
        }
        try {
            byte[] aData = new byte[(int) Math.min(theFile.length(), 8192)];
            FileInputStream aIn = new FileInputStream(theFile);
            try {
                int aRead = aIn.read(aData);
                return new String(aData, 0, Math.max(aRead, 0), StandardCharsets.UTF_8);
            } finally {
                aIn.close();
            }
        } catch (IOException anError) {
            return null;
        }
    }

    private static Map<String, String> parseKeyValue(String theText) {
        Map<String, String> aMap = new LinkedHashMap<String, String>();
        if (theText == null) {
            return aMap;
        }
        for (String aLine : theText.split("\\r?\\n")) {
            String aTrimmed = aLine.trim();
            if (aTrimmed.isEmpty() || aTrimmed.startsWith("#") || aTrimmed.startsWith(";")) {
                continue;
            }
            int aEqual = aTrimmed.indexOf('=');
            if (aEqual <= 0) {
                continue;
            }
            aMap.put(aTrimmed.substring(0, aEqual).trim(),
                    aTrimmed.substring(aEqual + 1).trim());
        }
        return aMap;
    }

    /** Pick the APK file name matching this device's primary ABI. */
    private static String pickApkName(Context context, Map<String, String> theMap) {
        // Prefer the ABI the installed APK was actually built for (on x86
        // emulators ro.product.cpu.abilist may still list arm64 first when the
        // native bridge is enabled).
        String aPrimaryAbi = null;
        try {
            // nativeLibraryDir ends with the ABI the APK was built for
            // (e.g. /data/app/.../lib/x86_64), which is what the feed keys use.
            String aLibDir = context.getApplicationInfo().nativeLibraryDir;
            if (aLibDir != null) {
                int aSlash = aLibDir.lastIndexOf('/');
                if (aSlash >= 0 && aSlash + 1 < aLibDir.length()) {
                    aPrimaryAbi = aLibDir.substring(aSlash + 1);
                }
            }
        } catch (RuntimeException ignored) {
        }
        if (aPrimaryAbi != null) {
            String aName = theMap.get(aPrimaryAbi);
            if (aName != null && !aName.isEmpty()) {
                return aName;
            }
        }
        for (String anAbi : Build.SUPPORTED_ABIS) {
            String aName = theMap.get(anAbi);
            if (aName != null && !aName.isEmpty()) {
                return aName;
            }
        }
        String aUniversal = theMap.get("universal");
        return (aUniversal != null && !aUniversal.isEmpty()) ? aUniversal : null;
    }

    /**
     * Best-effort update check.  Never throws; network/parse failures are
     * reported through {@link CheckResult#error} and treated as "no update".
     */
    public static CheckResult check(Context context) {
        String aFeedUrl = versionUrl(context);
        int aCurrentCode = currentVersionCode(context);
        String aCurrentName = currentVersionName(context);
        Log.i(TAG, String.format(Locale.US,
                "update check: current %s (%d), feed %s", aCurrentName, aCurrentCode, aFeedUrl));

        HttpURLConnection aConn = null;
        try {
            aConn = (HttpURLConnection) new URL(aFeedUrl).openConnection();
            aConn.setConnectTimeout(CONNECT_TIMEOUT_MS);
            aConn.setReadTimeout(READ_TIMEOUT_MS);
            aConn.setRequestProperty("User-Agent", USER_AGENT + "/" + aCurrentCode);
            aConn.setInstanceFollowRedirects(true);
            int aResponse = aConn.getResponseCode();
            if (aResponse != HttpURLConnection.HTTP_OK) {
                String aError = "HTTP " + aResponse;
                Log.i(TAG, "update check: no update (" + aError + ")");
                return new CheckResult(null, aError, aFeedUrl, aCurrentCode, aCurrentName);
            }
            String aText = readAll(aConn.getInputStream());
            Map<String, String> aMap = parseKeyValue(aText);
            String aCodeText = aMap.get("versionCode");
            if (aCodeText == null) {
                String aError = "versionCode missing in feed";
                Log.w(TAG, "update check: " + aError);
                return new CheckResult(null, aError, aFeedUrl, aCurrentCode, aCurrentName);
            }
            int aServerCode;
            try {
                aServerCode = Integer.parseInt(aCodeText);
            } catch (NumberFormatException anError) {
                Log.w(TAG, "update check: bad versionCode '" + aCodeText + "'");
                return new CheckResult(null, "bad versionCode", aFeedUrl, aCurrentCode, aCurrentName);
            }
            if (aServerCode <= aCurrentCode) {
                Log.i(TAG, String.format(Locale.US,
                        "update check: up to date (feed %d <= installed %d)",
                        aServerCode, aCurrentCode));
                return new CheckResult(null, null, aFeedUrl, aCurrentCode, aCurrentName);
            }
            String aApkName = pickApkName(context, aMap);
            if (aApkName == null) {
                String aError = "no APK for device ABIs " + String.join(",", Build.SUPPORTED_ABIS);
                Log.w(TAG, "update check: " + aError);
                return new CheckResult(null, aError, aFeedUrl, aCurrentCode, aCurrentName);
            }
            String aApkUrl = new URL(new URL(aFeedUrl), aApkName).toString();
            String aVersionName = aMap.get("versionName");
            if (aVersionName == null || aVersionName.isEmpty()) {
                aVersionName = Integer.toString(aServerCode);
            }
            UpdateInfo aUpdate =
                    new UpdateInfo(aServerCode, aVersionName, aApkName, aApkUrl);
            Log.i(TAG, "update check: update available " + aVersionName
                    + " (" + aServerCode + ") -> " + aApkUrl);
            return new CheckResult(aUpdate, null, aFeedUrl, aCurrentCode, aCurrentName);
        } catch (Exception anError) {
            Log.i(TAG, "update check: failed silently: " + anError);
            return new CheckResult(null, anError.toString(), aFeedUrl,
                    aCurrentCode, aCurrentName);
        } finally {
            if (aConn != null) {
                aConn.disconnect();
            }
        }
    }

    private static String readAll(InputStream theIn) throws IOException {
        BufferedReader aReader = new BufferedReader(
                new InputStreamReader(theIn, StandardCharsets.UTF_8));
        StringBuilder aBuilder = new StringBuilder();
        String aLine;
        while ((aLine = aReader.readLine()) != null) {
            aBuilder.append(aLine).append('\n');
            if (aBuilder.length() > 16 * 1024) {
                break;
            }
        }
        return aBuilder.toString();
    }

    // ------------------------------------------------------------------
    // download
    // ------------------------------------------------------------------

    public static File updateDir(Context context) {
        File aBase = context.getExternalFilesDir(UPDATE_DIR_NAME);
        if (aBase == null) {
            aBase = new File(context.getFilesDir(), UPDATE_DIR_NAME);
        }
        return aBase;
    }

    /**
     * Downloads the update APK to the app's external files dir.
     *
     * @param cancel one-element flag checked between chunks; when set the
     *               download aborts with an IOException("cancelled")
     */
    /**
     * Downloads the update APK to the app's external files dir.
     *
     * <p>The download is resumable: the partial file is kept in
     * {@code pvz-goty-update.apk.part} and a failed attempt (mobile networks
     * commonly reset long connections) is retried automatically with an HTTP
     * Range request, continuing where the previous attempt stopped.
     *
     * @param cancel one-element flag checked between chunks; when set the
     *               download aborts with an IOException("cancelled")
     */
    public static File download(Context context, UpdateInfo theInfo,
                                DownloadListener theListener, boolean[] cancel)
            throws IOException {
        File aDir = updateDir(context);
        if (!aDir.isDirectory() && !aDir.mkdirs()) {
            throw new IOException("cannot create update dir " + aDir);
        }
        File aTarget = new File(aDir, DOWNLOAD_FILE_NAME);
        File aPart = new File(aDir, DOWNLOAD_FILE_NAME + ".part");
        File[] aOld = aDir.listFiles();
        if (aOld != null) {
            for (File aFile : aOld) {
                if (aFile.equals(aTarget) || aFile.equals(aPart)) {
                    continue;
                }
                //noinspection ResultOfMethodCallIgnored
                aFile.delete();
            }
        }
        //noinspection ResultOfMethodCallIgnored
        aTarget.delete();

        final int aMaxAttempts = 30;
        final long aDeadline = System.currentTimeMillis() + 45 * 60 * 1000L;
        long aBase = aPart.isFile() ? aPart.length() : 0;
        IOException aLastError = null;
        int aNoProgressAttempts = 0;
        for (int aAttempt = 1; aAttempt <= aMaxAttempts; aAttempt++) {
            if (cancel != null && cancel[0]) {
                throw new IOException("cancelled");
            }
            if (System.currentTimeMillis() > aDeadline) {
                throw aLastError != null ? aLastError : new IOException("download timed out");
            }
            HttpURLConnection aConn = null;
            InputStream aIn = null;
            FileOutputStream aOut = null;
            boolean aResumed = aBase > 0;
            long aDone = aBase;
            long aBaseBeforeAttempt = aBase;
            long aTotal = -1;
            try {
                aConn = (HttpURLConnection) new URL(theInfo.apkUrl).openConnection();
                aConn.setConnectTimeout(CONNECT_TIMEOUT_MS);
                aConn.setReadTimeout(READ_TIMEOUT_MS);
                aConn.setRequestProperty("User-Agent", USER_AGENT);
                aConn.setInstanceFollowRedirects(true);
                if (aResumed) {
                    aConn.setRequestProperty("Range", "bytes=" + aBase + "-");
                }
                int aResponse = aConn.getResponseCode();
                if (aResumed && aResponse == HttpURLConnection.HTTP_OK) {
                    // Server ignored the range request: restart from zero.
                    aResumed = false;
                    aBase = 0;
                    aDone = 0;
                } else if (aResumed && aResponse == 416) {
                    // The partial file does not belong to this resource.
                    //noinspection ResultOfMethodCallIgnored
                    aPart.delete();
                    aBase = 0;
                    aDone = 0;
                    aResumed = false;
                    continue;
                } else if (aResponse != HttpURLConnection.HTTP_OK
                        && aResponse != HttpURLConnection.HTTP_PARTIAL) {
                    throw new IOException("HTTP " + aResponse + " for " + theInfo.apkUrl);
                }
                long aContentLength = aConn.getContentLengthLong();
                aTotal = aResumed ? aBase + aContentLength : aContentLength;
                if (aResumed) {
                    Log.i(TAG, String.format(Locale.US,
                            "update download: resuming at %.1f MB (attempt %d)",
                            aBase / 1048576.0, aAttempt));
                } else {
                    Log.i(TAG, String.format(Locale.US,
                            "update download: %s (%.1f MB, attempt %d)",
                            theInfo.apkUrl, aTotal / 1048576.0, aAttempt));
                }
                if (theListener != null) {
                    theListener.onProgress(aDone, aTotal);
                }
                aIn = aConn.getInputStream();
                aOut = new FileOutputStream(aPart, aResumed);
                byte[] aBuffer = new byte[BUFFER_SIZE];
                long aLastReportAt = System.currentTimeMillis();
                while (true) {
                    if (cancel != null && cancel[0]) {
                        throw new IOException("cancelled");
                    }
                    int aRead = aIn.read(aBuffer);
                    if (aRead < 0) {
                        break;
                    }
                    aOut.write(aBuffer, 0, aRead);
                    aDone += aRead;
                    long aNow = System.currentTimeMillis();
                    if (theListener != null && aNow - aLastReportAt >= 150) {
                        aLastReportAt = aNow;
                        theListener.onProgress(aDone, aTotal);
                    }
                }
                if (theListener != null) {
                    theListener.onProgress(aDone, aTotal);
                }
                aOut.flush();
                aOut.getFD().sync();
                aOut.close();
                aOut = null;
                aIn.close();
                aIn = null;
                if (aTotal > 0 && aDone != aTotal) {
                    throw new IOException("short download: " + aDone + "/" + aTotal + " bytes");
                }
                if (!aPart.renameTo(aTarget)) {
                    throw new IOException("cannot rename " + aPart + " to " + aTarget);
                }
                Log.i(TAG, "update download: complete " + aTarget.length()
                        + " bytes after " + aAttempt + " attempt(s)");
                return aTarget;
            } catch (IOException anError) {
                aLastError = anError;
                closeQuietly(aOut);
                closeQuietly(aIn);
                aBase = aPart.isFile() ? aPart.length() : 0;
                Log.w(TAG, "update download attempt " + aAttempt + " failed at "
                        + aBase + " bytes: " + anError);
                if (cancel != null && cancel[0]) {
                    throw anError;
                }
                if (aBase > aBaseBeforeAttempt) {
                    aNoProgressAttempts = 0;
                } else {
                    aNoProgressAttempts++;
                }
                // A server that answers the Range request but never sends the
                // body (seen on emulated NATs) would otherwise retry for
                // minutes without making any progress.
                if (aNoProgressAttempts >= 3) {
                    throw anError;
                }
                if (aAttempt >= aMaxAttempts) {
                    throw anError;
                }
                try {
                    Thread.sleep(1200L);
                } catch (InterruptedException anInterrupt) {
                    Thread.currentThread().interrupt();
                    throw new IOException("interrupted");
                }
            } finally {
                if (aConn != null) {
                    aConn.disconnect();
                }
            }
        }
        throw aLastError != null ? aLastError : new IOException("download failed");
    }

    private static void closeQuietly(Closeable theCloseable) {
        if (theCloseable != null) {
            try {
                theCloseable.close();
            } catch (IOException ignored) {
            }
        }
    }
}
