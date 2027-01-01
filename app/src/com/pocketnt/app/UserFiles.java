package com.pocketnt.app;

import java.io.File;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.NoSuchFileException;
import java.nio.file.attribute.BasicFileAttributes;
import java.util.Collections;
import java.util.Set;
import java.util.TreeSet;

/** Carries the user's files across a Windows reinstall. All three roots are on the same volume. */
final class UserFiles {
    private UserFiles() { }

    /** Check each component before going any further. A missing folder is fine, an unreadable one is not. */
    private static boolean directory(File f, boolean create) throws IOException {
        try {
            if (!Files.readAttributes(f.toPath(), BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS).isDirectory())
                throw new IOException("not a directory: " + f);
        } catch (NoSuchFileException e) {
            if (!create) return false;
            Files.createDirectory(f.toPath());
        }
        return true;
    }

    private static void checkWindows(File root) throws IOException {
        File windows = new File(root, "Windows"), system = new File(windows, "System32");
        if (!directory(root, false) || !directory(windows, false) || !directory(system, false)
                || !Files.isRegularFile(new File(system, "ntdll.dll").toPath(), LinkOption.NOFOLLOW_LINKS))
            throw new IOException("ntdll.dll");
    }

    static void replace(File made, File root, File old) throws IOException {
        checkWindows(made);
        if (!Files.notExists(old.toPath(), LinkOption.NOFOLLOW_LINKS)) throw new IOException("still needed: " + old);
        boolean previous = directory(root, false);
        if (previous) Files.move(root.toPath(), old.toPath());
        try {
            Files.move(made.toPath(), root.toPath());
        } catch (IOException e) {
            if (previous) {
                try {
                    Files.move(old.toPath(), root.toPath());
                } catch (IOException restore) {
                    e.addSuppressed(restore);
                }
            }
            throw e;
        }
    }

    /** True only when the old root can be deleted. Already moved files are absent on a retry. */
    static boolean recover(File old, File root) throws IOException {
        if (!directory(old, false)) return false;
        if (!directory(root, false)) {  // interrupted between the two moves in replace()
            Files.move(old.toPath(), root.toPath());
            return false;
        }
        checkWindows(root);
        File from = old, to = root;
        for (String name : new String[] {"Users", "user"}) {
            from = new File(from, name);
            to = new File(to, name);
            if (!directory(from, false)) return true;
            directory(to, true);
        }
        for (String name : new String[] {"Desktop", "Documents", "Downloads", "Pictures", "Music", "Videos"}) {
            File folder = new File(from, name);
            if (directory(folder, false)) move(folder, new File(to, name));
        }
        return true;
    }

    private static void move(File from, File to) throws IOException {
        directory(to, true);
        String[] names = from.list(), present = to.list();
        if (names == null || present == null) throw new IOException("cannot list " + (names == null ? from : to));
        // Windows ignores case. Keep both versions, including whole directories, without changing extensions.
        Set<String> used = new TreeSet<>(String.CASE_INSENSITIVE_ORDER);
        Collections.addAll(used, present);
        File recovered = null;
        for (String name : names) {
            File destination = to;
            if (!used.add(name)) {
                if (recovered == null) {
                    String folder = "Recovered";
                    for (int n = 2; !used.add(folder); n++) folder = "Recovered (" + n + ")";
                    recovered = new File(to, folder);
                    Files.createDirectory(recovered.toPath());
                }
                destination = recovered;
            }
            // Move the entry itself, even for a dangling link. Never replace a destination.
            Files.move(new File(from, name).toPath(), new File(destination, name).toPath());
        }
    }
}
