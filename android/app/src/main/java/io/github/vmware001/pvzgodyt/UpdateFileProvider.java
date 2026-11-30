package io.github.vmware001.pvzgodyt;

import android.content.ContentProvider;
import android.content.ContentValues;
import android.content.Context;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;

import java.io.File;
import java.io.FileNotFoundException;

/**
 * Minimal read-only content provider that shares the downloaded update APK with
 * the system package installer.
 *
 * <p>Since Android 7 (API 24) {@code file://} URIs may not be passed through an
 * {@link android.content.Intent} when targetSdk >= 24, so the installer gets a
 * {@code content://} URI instead.  This provider only exposes the single file
 * inside the app's external {@code updates/} directory and is not exported.
 */
public class UpdateFileProvider extends ContentProvider {
    /** Authority declared in AndroidManifest.xml ({@code ${applicationId}.updates}). */
    public static String authority(Context theContext) {
        return theContext.getPackageName() + ".updates";
    }

    /** Content URI for one file inside {@link AndroidUpdater#updateDir(Context)}. */
    public static Uri uriFor(Context theContext, File theFile) {
        return new Uri.Builder()
                .scheme("content")
                .authority(authority(theContext))
                .appendPath(theFile.getName())
                .build();
    }

    private File resolve(Uri theUri) {
        String aName = theUri.getLastPathSegment();
        if (aName == null || aName.isEmpty() || aName.contains("/") || aName.contains("\\")) {
            return null;
        }
        Context aContext = getContext();
        if (aContext == null) {
            return null;
        }
        return new File(AndroidUpdater.updateDir(aContext), aName);
    }

    @Override
    public boolean onCreate() {
        return true;
    }

    @Override
    public Cursor query(Uri theUri, String[] theProjection, String theSelection,
                        String[] theSelectionArgs, String theSortOrder) {
        File aFile = resolve(theUri);
        if (aFile == null || !aFile.isFile()) {
            return null;
        }
        String[] aColumns = theProjection != null ? theProjection
                : new String[]{OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE};
        MatrixCursor aCursor = new MatrixCursor(aColumns, 1);
        Object[] aRow = new Object[aColumns.length];
        for (int i = 0; i < aColumns.length; i++) {
            if (OpenableColumns.DISPLAY_NAME.equals(aColumns[i])) {
                aRow[i] = aFile.getName();
            } else if (OpenableColumns.SIZE.equals(aColumns[i])) {
                aRow[i] = aFile.length();
            } else {
                aRow[i] = null;
            }
        }
        aCursor.addRow(aRow);
        return aCursor;
    }

    @Override
    public String getType(Uri theUri) {
        return "application/vnd.android.package-archive";
    }

    @Override
    public ParcelFileDescriptor openFile(Uri theUri, String theMode)
            throws FileNotFoundException {
        File aFile = resolve(theUri);
        if (aFile == null || !aFile.isFile()) {
            throw new FileNotFoundException("update file not found: " + theUri);
        }
        return ParcelFileDescriptor.open(aFile, ParcelFileDescriptor.MODE_READ_ONLY);
    }

    @Override
    public Uri insert(Uri theUri, ContentValues theValues) {
        throw new UnsupportedOperationException("read-only provider");
    }

    @Override
    public int delete(Uri theUri, String theSelection, String[] theSelectionArgs) {
        throw new UnsupportedOperationException("read-only provider");
    }

    @Override
    public int update(Uri theUri, ContentValues theValues, String theSelection,
                      String[] theSelectionArgs) {
        throw new UnsupportedOperationException("read-only provider");
    }
}
