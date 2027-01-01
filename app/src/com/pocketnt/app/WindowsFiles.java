package com.pocketnt.app;

import android.content.ContentProvider;
import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Context;
import android.content.Intent;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.Environment;
import android.os.ParcelFileDescriptor;
import android.provider.DocumentsContract;
import android.provider.MediaStore;
import android.provider.OpenableColumns;
import android.webkit.MimeTypeMap;

import java.io.File;
import java.io.FileNotFoundException;
import java.io.IOException;
import java.io.InputStream;
import java.util.Locale;

/**
 * Files on both sides. Other apps get single files of the Windows drives as content:// addresses, each only by a
 * grant that goes with an intent; what they give to Windows is found on drive D:, or copied to the Downloads folder.
 */
public final class WindowsFiles extends ContentProvider {

    static File storage() {
        return Environment.getExternalStorageDirectory();
    }

    private static File root(Context ctx) {
        return new File(ctx.getFilesDir(), "rootfs");
    }

    // ---- from Windows ----

    /** What opens or shares a file or a web address; the path is one of Android's. */
    static Intent intent(Context ctx, String verb, String what) throws IOException {
        boolean share = verb.equals("share");
        Intent i = new Intent(share ? Intent.ACTION_SEND : Intent.ACTION_VIEW);
        if (what.startsWith("http://") || what.startsWith("https://")) {
            if (share) i.setType("text/plain").putExtra(Intent.EXTRA_TEXT, what);
            else i.setData(Uri.parse(what));
            return i;
        }
        if (what.startsWith("mailto:")) return new Intent(Intent.ACTION_SENDTO, Uri.parse(what));
        File f = new File(what).getCanonicalFile();
        if (!f.isFile()) throw new IOException(ctx.getString(R.string.file_folder, f.getName()));
        Uri uri = address(ctx, f);
        String type = typeOf(f.getName());
        if (share) i.setType(type).putExtra(Intent.EXTRA_STREAM, uri).setClipData(
                android.content.ClipData.newRawUri(f.getName(), uri));
        else i.setDataAndType(uri, type);
        return i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
    }

    private static Uri address(Context ctx, File f) throws IOException {
        for (String drive : new String[] {"c", "d"}) {
            String base = (drive.equals("c") ? root(ctx) : storage()).getCanonicalPath() + "/";
            if (!f.getPath().startsWith(base)) continue;
            Uri.Builder b = new Uri.Builder().scheme(ContentResolver.SCHEME_CONTENT).authority(ctx.getPackageName() + ".files").appendPath(drive);
            for (String part : f.getPath().substring(base.length()).split("/")) b.appendPath(part);
            return b.build();
        }
        throw new IOException(ctx.getString(R.string.file_elsewhere, f));
    }

    private File file(Uri uri) throws FileNotFoundException {
        String path = uri.getPath();
        Context ctx = getContext();
        if (path == null || ctx == null || path.length() < 4) throw new FileNotFoundException(String.valueOf(uri));
        if (path.matches("/clip/clip-?[0-9]+\\.png")) return new File(ctx.getCacheDir(), path.substring(6));
        File base = path.startsWith("/c/") ? root(ctx) : path.startsWith("/d/") ? storage() : null;
        if (base == null) throw new FileNotFoundException(path);
        try {
            File f = new File(base, path.substring(3)).getCanonicalFile();
            if (!f.getPath().startsWith(base.getCanonicalPath() + "/")) throw new FileNotFoundException(path);
            return f;
        } catch (IOException e) {
            throw new FileNotFoundException(path);
        }
    }

    static String typeOf(String name) {
        int dot = name.lastIndexOf('.');
        String type = dot < 0 ? null : MimeTypeMap.getSingleton()
                .getMimeTypeFromExtension(name.substring(dot + 1).toLowerCase(Locale.ROOT));
        return type != null ? type : "application/octet-stream";
    }

    @Override
    public boolean onCreate() {
        return true;
    }

    @Override
    public ParcelFileDescriptor openFile(Uri uri, String mode) throws FileNotFoundException {
        // Both VIEW and SEND grant read access to a single file. Editing uses WindowsDocuments.
        if (!"r".equals(mode)) throw new FileNotFoundException("Read only");
        return ParcelFileDescriptor.open(file(uri), ParcelFileDescriptor.MODE_READ_ONLY);
    }

    @Override
    public String getType(Uri uri) {
        return typeOf(String.valueOf(uri.getLastPathSegment()));
    }

    @Override
    public Cursor query(Uri uri, String[] columns, String selection, String[] args, String order) {
        if (columns == null) columns = new String[] {OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE};
        MatrixCursor c = new MatrixCursor(columns, 1);
        try {
            File f = file(uri);
            MatrixCursor.RowBuilder row = c.newRow();
            for (String column : columns) {
                if (OpenableColumns.DISPLAY_NAME.equals(column)) row.add(f.getName());
                else if (OpenableColumns.SIZE.equals(column)) row.add(f.length());
                else row.add(null);
            }
        } catch (FileNotFoundException ignored) {
        }
        return c;
    }

    @Override
    public Uri insert(Uri uri, ContentValues values) {
        throw new UnsupportedOperationException();
    }

    @Override
    public int delete(Uri uri, String selection, String[] args) {
        throw new UnsupportedOperationException();
    }

    @Override
    public int update(Uri uri, ContentValues values, String selection, String[] args) {
        throw new UnsupportedOperationException();
    }

    // ---- to Windows ----

    static boolean accepts(Uri uri) {
        return uri != null && ContentResolver.SCHEME_CONTENT.equals(uri.getScheme())
                && uri.getAuthority() != null && !uri.getAuthority().isEmpty();
    }

    static String nameOf(Context ctx, Uri uri) {
        String name = null;
        try (Cursor c = ctx.getContentResolver().query(uri, new String[] {OpenableColumns.DISPLAY_NAME}, null, null, null)) {
            if (c != null && c.moveToFirst()) name = c.getString(0);
        } catch (RuntimeException ignored) {
            // Some providers do not implement the display-name column.
        }
        return IncomingFile.name(name == null ? uri.getLastPathSegment() : name);
    }

    /** Resolve once before asking. Reading the provider again must not change the name or drive. */
    static IncomingFile prepare(Context ctx, Uri uri, boolean driveD) throws IOException {
        if (!accepts(uri)) throw new IOException("Invalid file URI");
        IncomingFile direct = driveD ? path(ctx, uri) : null;
        if (direct != null) return direct;
        File dir = IncomingFile.downloads(root(ctx));
        return IncomingFile.download(dir, WindowsDocuments.free(dir, nameOf(ctx, uri), null));
    }

    static void bring(Context ctx, Uri uri, IncomingFile item) throws IOException {
        if (item.copy) {
            try (InputStream in = ctx.getContentResolver().openInputStream(uri)) {
                item.save(root(ctx), in);
            }
        } else {
            // A direct path is an optimization, not permission to skip checking the shared URI.
            try (ParcelFileDescriptor granted = ctx.getContentResolver().openFileDescriptor(uri, "r")) {
                IncomingFile current = IncomingFile.onDrive(storage(), item.file);
                if (granted == null || current == null || !current.windowsPath.equals(item.windowsPath))
                    throw new IOException("File changed");
            }
        }
    }

    /** Only system storage providers identify a path on drive D. All others supply a stream. */
    private static IncomingFile path(Context ctx, Uri uri) {
        String path = null;
        try {
            if ("com.android.externalstorage.documents".equals(uri.getAuthority())
                    && DocumentsContract.isDocumentUri(ctx, uri)) {
                String id = DocumentsContract.getDocumentId(uri);
                if (id.startsWith("primary:")) path = storage() + "/" + id.substring(8);
            } else if (MediaStore.AUTHORITY.equals(uri.getAuthority())) {
                try (Cursor c = ctx.getContentResolver().query(uri, new String[] {MediaStore.MediaColumns.DATA}, null, null, null)) {
                    if (c != null && c.moveToFirst()) path = c.getString(0);
                }
            }
            return path == null ? null : IncomingFile.onDrive(storage(), new File(path));
        } catch (IOException | RuntimeException e) {
            return null;
        }
    }
}
