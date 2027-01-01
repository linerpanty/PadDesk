package com.pocketnt.app;

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.StandardOpenOption;
import java.util.Locale;

/** The exact name checked before opening a file, including the suffix chosen for a duplicate. */
final class IncomingFile {
    final File file;
    final String windowsPath;
    final boolean copy;

    private IncomingFile(File file, String windowsPath, boolean copy) {
        this.file = file;
        this.windowsPath = windowsPath;
        this.copy = copy;
    }

    static String name(String raw) {
        if (raw == null) return "file";
        // Keep one Windows component. Directional formatting must not disguise an extension.
        String leaf = raw.substring(raw.lastIndexOf('/') + 1)
                .replaceAll("[\\\\/:*?\"<>|\\p{Cntrl}\u061C\u200E\u200F\u202A-\u202E\u2066-\u2069]", "_")
                .replaceAll("[. ]+$", "");
        return leaf.isEmpty() ? "file" : leaf;
    }

    /** Direct access is only possible beneath the mounted storage root, with a representable Windows path. */
    static IncomingFile onDrive(File root, File source) throws IOException {
        File file = source.getCanonicalFile();
        String base = root.getCanonicalPath() + File.separator;
        if (!file.getPath().startsWith(base) || !file.isFile() || !file.canRead()) return null;
        String relative = file.getPath().substring(base.length()).replace(File.separatorChar, '/');
        for (String part : relative.split("/")) if (!part.equals(name(part))) return null;
        return new IncomingFile(file, "D:\\" + relative.replace('/', '\\'), false);
    }

    static File downloads(File root) throws IOException {
        if (!Files.isDirectory(root.toPath(), LinkOption.NOFOLLOW_LINKS)) throw new IOException("Missing drive");
        File dir = root;
        for (String part : new String[]{"Users", "user", "Downloads"}) {
            dir = new File(dir, part);
            if (Files.notExists(dir.toPath(), LinkOption.NOFOLLOW_LINKS)) Files.createDirectory(dir.toPath());
            if (!Files.isDirectory(dir.toPath(), LinkOption.NOFOLLOW_LINKS)) throw new IOException("Invalid folder");
        }
        return dir;
    }

    static IncomingFile download(File dir, File target) throws IOException {
        if (!dir.equals(target.getParentFile()) || !target.getName().equals(name(target.getName())))
            throw new IOException("Invalid name");
        return new IncomingFile(target, "C:\\Users\\user\\Downloads\\" + target.getName(), true);
    }

    /** Do not overwrite a file that appeared while awaiting confirmation or leave a failed import behind. */
    void save(File root, InputStream in) throws IOException {
        if (in == null || !copy || !downloads(root).equals(file.getParentFile())) throw new IOException("Invalid import");
        boolean created = false;
        try (OutputStream out = Files.newOutputStream(file.toPath(), StandardOpenOption.CREATE_NEW)) {
            created = true;
            byte[] buffer = new byte[65536];
            for (int n; (n = in.read(buffer)) >= 0; ) out.write(buffer, 0, n);
        } catch (IOException | RuntimeException e) {
            if (created) Files.deleteIfExists(file.toPath());
            throw e;
        }
    }

    /** Preserve the existing list of data formats that can open without another prompt. */
    boolean harmless() {
        String name = file.getName();
        int dot = name.lastIndexOf('.');
        switch (dot < 0 ? "" : name.substring(dot + 1).toLowerCase(Locale.ROOT)) {
            case "txt": case "log": case "ini": case "csv": case "md": case "json": case "xml":
            case "png": case "jpg": case "jpeg": case "gif": case "bmp": case "webp": case "tif": case "tiff": case "ico":
            case "wav": case "mp3": case "mp4": case "zip": case "pdf": case "rtf":
                return true;
            default:
                return false;
        }
    }
}
