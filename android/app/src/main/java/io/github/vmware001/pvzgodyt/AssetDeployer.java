package io.github.vmware001.pvzgodyt;

import android.content.Context;
import android.content.res.AssetManager;
import android.util.Log;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.RandomAccessFile;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/**
 * First-launch deployment of the game data (main.pak, dependency.pak and the
 * loose properties/extension/dependency files) from the APK assets into the
 * app-specific external storage directory.
 *
 * <p>The game reads its data with relative paths from
 * {@code /sdcard/Android/data/<pkg>/files}, so that directory has to contain
 * the payload before {@code libmain.so} starts.  The APK carries the payload
 * under {@code assets/pvz/data/} plus a build-generated manifest with sizes and
 * hashes.  Deployment is:
 *
 * <ul>
 *   <li>idempotent - every launch verifies the deployed files against the
 *       manifest (11 files, cheap) and only repairs what is missing/wrong;</li>
 *   <li>resumable - files are written as {@code <name>.part} and only renamed
 *       when their size matches, so a crash/reboot mid-copy does not lose the
 *       bytes already written;</li>
 *   <li>watchdogged - the copy aborts with a readable error if no bytes have
 *       been written for 60 seconds;</li>
 *   <li>verified - a marker file with the manifest version is written last and
 *       only then is the game started.</li>
 * </ul>
 */
public final class AssetDeployer {
    public static final String TAG = "PvzAndroid";

    private static final String ASSET_ROOT = "pvz/";
    private static final String DATA_ASSET_ROOT = "pvz/data/";
    private static final String MANIFEST_ASSET = "pvz/deploy_manifest.txt";

    /** Written when all payload files are in place and match the manifest. */
    static final String MARKER_NAME = ".pvz_assets.ok";
    /** Human readable reason of the last failed deployment (for adb pull). */
    static final String ERROR_NAME = ".pvz_deploy_error.txt";

    private static final int BUFFER_SIZE = 256 * 1024;
    private static final long STALL_TIMEOUT_MS = 60000L;

    private AssetDeployer() {
    }

    public interface ProgressListener {
        /**
         * Called from the deployment thread (not the UI thread).
         *
         * @param done  bytes already copied/verified
         * @param total total payload bytes from the manifest
         * @param path  payload-relative path currently being copied
         */
        void onProgress(long done, long total, String path);
    }

    public static final class Entry {
        final String path;
        final long size;
        final String sha256;

        Entry(String path, long size, String sha256) {
            this.path = path;
            this.size = size;
            this.sha256 = sha256;
        }
    }

    public static final class Plan {
        final String version;
        final long totalSize;
        final List<Entry> entries;

        Plan(String version, long totalSize, List<Entry> entries) {
            this.version = version;
            this.totalSize = totalSize;
            this.entries = entries;
        }
    }

    /** Where the game looks for its data (same rule as native AndroidEntry.cpp). */
    public static File dataDir(Context context) {
        File dir = context.getExternalFilesDir(null);
        if (dir == null) {
            dir = context.getFilesDir();
        }
        return dir;
    }

    static Plan readPlan(Context context) throws IOException {
        AssetManager aAssets = context.getAssets();
        List<Entry> aEntries = new ArrayList<Entry>();
        String aVersion = null;
        long aTotal = -1;
        boolean aHeaderSeen = false;

        BufferedReader aReader = new BufferedReader(
                new InputStreamReader(aAssets.open(MANIFEST_ASSET), StandardCharsets.UTF_8));
        try {
            String aLine;
            while ((aLine = aReader.readLine()) != null) {
                aLine = aLine.trim();
                if (aLine.isEmpty() || aLine.startsWith("#")) {
                    continue;
                }
                if (!aHeaderSeen) {
                    if (!aLine.startsWith("PVZASSETS")) {
                        throw new IOException("bad asset manifest header: " + aLine);
                    }
                    aHeaderSeen = true;
                    continue;
                }
                String[] aParts = aLine.split("\\|");
                if (aParts.length < 2) {
                    throw new IOException("bad asset manifest line: " + aLine);
                }
                String aKey = aParts[0];
                if ("version".equals(aKey)) {
                    aVersion = aParts[1].trim();
                    continue;
                }
                if ("total".equals(aKey)) {
                    aTotal = Long.parseLong(aParts[1].trim());
                    continue;
                }
                if ("file".equals(aKey)) {
                    if (aParts.length < 3) {
                        throw new IOException("bad asset manifest file line: " + aLine);
                    }
                    long aSize = Long.parseLong(aParts[2].trim());
                    String aSha = aParts.length >= 4 ? aParts[3].trim() : "";
                    aEntries.add(new Entry(aParts[1], aSize, aSha));
                }
            }
        } finally {
            aReader.close();
        }

        if (!aHeaderSeen || aVersion == null || aEntries.isEmpty()) {
            throw new IOException("asset manifest is incomplete");
        }
        if (aTotal < 0) {
            long aSum = 0;
            for (Entry aEntry : aEntries) {
                aSum += aEntry.size;
            }
            aTotal = aSum;
        }
        return new Plan(aVersion, aTotal, aEntries);
    }

    private static String readSmallFile(File theFile) {
        if (!theFile.isFile()) {
            return null;
        }
        try {
            byte[] aData = new byte[(int) Math.min(theFile.length(), 4096)];
            FileInputStream aIn = new FileInputStream(theFile);
            try {
                int aRead = aIn.read(aData);
                return new String(aData, 0, Math.max(aRead, 0), StandardCharsets.UTF_8).trim();
            } finally {
                aIn.close();
            }
        } catch (IOException anError) {
            return null;
        }
    }

    private static void writeSmallFile(File theFile, String theText) throws IOException {
        FileOutputStream aOut = new FileOutputStream(theFile, false);
        try {
            aOut.write(theText.getBytes(StandardCharsets.UTF_8));
            aOut.getFD().sync();
        } finally {
            aOut.close();
        }
    }

    private static boolean payloadMatches(File theDir, Plan thePlan) {
        for (Entry aEntry : thePlan.entries) {
            File aFile = new File(theDir, aEntry.path);
            if (!aFile.isFile() || aFile.length() != aEntry.size) {
                return false;
            }
        }
        return true;
    }

    /** True when the data directory is complete (no copy needed). */
    public static boolean isReady(Context context) {
        try {
            Plan aPlan = readPlan(context);
            File aDir = dataDir(context);
            if (!payloadMatches(aDir, aPlan)) {
                return false;
            }
            String aMarker = readSmallFile(new File(aDir, MARKER_NAME));
            if (aMarker == null || !aMarker.equals(aPlan.version)) {
                return false;
            }
            return true;
        } catch (Exception anError) {
            Log.w(TAG, "asset check failed: " + anError);
            return false;
        }
    }

    private static void skipFully(InputStream theIn, long theBytes) throws IOException {
        long aRemaining = theBytes;
        byte[] aScratch = new byte[BUFFER_SIZE];
        while (aRemaining > 0) {
            long aSkipped = theIn.skip(aRemaining);
            if (aSkipped <= 0) {
                int aRead = theIn.read(aScratch, 0, (int) Math.min(aScratch.length, aRemaining));
                if (aRead < 0) {
                    throw new IOException("asset ended while resuming a partial copy");
                }
                aSkipped = aRead;
            }
            aRemaining -= aSkipped;
        }
    }

    /**
     * Deploys/repairs the payload.  Returns {@code null} on success or a
     * human-readable error message (also stored in {@link #ERROR_NAME}).
     *
     * @param cancel a one-element flag that the UI thread can set to abort
     */
    public static String deploy(Context context, ProgressListener theListener, boolean[] cancel) {
        File aDir = dataDir(context);
        if (aDir == null) {
            return "No writable data directory available";
        }
        if (!aDir.isDirectory() && !aDir.mkdirs()) {
            return "Cannot create data directory " + aDir;
        }
        File anErrorFile = new File(aDir, ERROR_NAME);
        //noinspection ResultOfMethodCallIgnored
        anErrorFile.delete();

        try {
            Plan aPlan = readPlan(context);
            if (payloadMatches(aDir, aPlan)) {
                writeSmallFile(new File(aDir, MARKER_NAME), aPlan.version);
                return null;
            }

            Log.i(TAG, String.format(Locale.US,
                    "deploying game data: %d files, %.1f MB, version %s",
                    aPlan.entries.size(), aPlan.totalSize / 1048576.0, aPlan.version));

            long aCompleted = 0;
            long aLastProgressAt = System.currentTimeMillis();
            byte[] aBuffer = new byte[BUFFER_SIZE];

            for (Entry aEntry : aPlan.entries) {
                if (cancel[0]) {
                    return "cancelled";
                }
                File anOut = new File(aDir, aEntry.path);
                if (anOut.isFile() && anOut.length() == aEntry.size) {
                    aCompleted += aEntry.size;
                    theListener.onProgress(aCompleted, aPlan.totalSize, aEntry.path);
                    aLastProgressAt = System.currentTimeMillis();
                    continue;
                }

                File aPart = new File(aDir, aEntry.path + ".part");
                long anOffset = aPart.isFile() ? aPart.length() : 0L;
                if (anOffset > aEntry.size) {
                    //noinspection ResultOfMethodCallIgnored
                    aPart.delete();
                    anOffset = 0L;
                }

                File aParent = anOut.getParentFile();
                if (aParent != null && !aParent.isDirectory() && !aParent.mkdirs()) {
                    throw new IOException("cannot create directory " + aParent);
                }

                InputStream aIn = context.getAssets().open(DATA_ASSET_ROOT + aEntry.path);
                RandomAccessFile aOut = null;
                try {
                    skipFully(aIn, anOffset);
                    aOut = new RandomAccessFile(aPart, "rw");
                    aOut.seek(anOffset);
                    long aWritten = anOffset;
                    while (true) {
                        if (cancel[0]) {
                            return "cancelled";
                        }
                        int aRead = aIn.read(aBuffer);
                        if (aRead < 0) {
                            break;
                        }
                        aOut.write(aBuffer, 0, aRead);
                        aWritten += aRead;
                        long aNow = System.currentTimeMillis();
                        if (aNow - aLastProgressAt > STALL_TIMEOUT_MS) {
                            throw new IOException("copy stalled on " + aEntry.path);
                        }
                        aLastProgressAt = aNow;
                        theListener.onProgress(aCompleted + aWritten, aPlan.totalSize, aEntry.path);
                    }
                    aOut.getFD().sync();
                    aOut.close();
                    aOut = null;
                    if (aWritten != aEntry.size) {
                        throw new IOException(String.format(Locale.US,
                                "short copy for %s: %d/%d bytes",
                                aEntry.path, aWritten, aEntry.size));
                    }
                    if (anOut.exists() && !anOut.delete()) {
                        throw new IOException("cannot replace " + anOut);
                    }
                    if (!aPart.renameTo(anOut)) {
                        throw new IOException("cannot rename " + aPart + " to " + anOut);
                    }
                    aCompleted += aEntry.size;
                    theListener.onProgress(aCompleted, aPlan.totalSize, aEntry.path);
                } finally {
                    if (aOut != null) {
                        try {
                            aOut.close();
                        } catch (IOException ignored) {
                        }
                    }
                    aIn.close();
                }
            }

            if (!payloadMatches(aDir, aPlan)) {
                throw new IOException("payload verification failed after copy");
            }
            writeSmallFile(new File(aDir, MARKER_NAME), aPlan.version);
            Log.i(TAG, "game data deployment complete");
            return null;
        } catch (Exception anError) {
            String aMessage = anError.getClass().getSimpleName() + ": " + anError.getMessage();
            Log.e(TAG, "game data deployment failed: " + aMessage, anError);
            try {
                writeSmallFile(anErrorFile,
                        "time=" + System.currentTimeMillis() + "\n" + aMessage + "\n");
            } catch (IOException ignored) {
            }
            return aMessage;
        }
    }

    /** Deletes the deployment marker (used by the debug "force deploy" path). */
    public static void clearMarker(Context context) {
        File aMarker = new File(dataDir(context), MARKER_NAME);
        //noinspection ResultOfMethodCallIgnored
        aMarker.delete();
    }
}
