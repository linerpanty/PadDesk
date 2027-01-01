package com.pocketnt.app;

import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Comparator;
import java.util.stream.Stream;

/** Host checks for reinstall, interrupted swaps, name clashes and links. Run with assertions enabled. */
public final class UserFilesTest {
    private static Path windows(Path path) throws IOException {
        Files.createDirectories(path.resolve("Windows/System32"));
        Files.createFile(path.resolve("Windows/System32/ntdll.dll"));
        return path;
    }

    private static Path folder(Path root, String name) throws IOException {
        return Files.createDirectories(root.resolve("Users/user").resolve(name));
    }

    private static void reinstall(Path tmp) throws IOException {
        Path root = windows(tmp.resolve("root")), made = windows(tmp.resolve("made")), old = tmp.resolve("old");
        String[] folders = {"Desktop", "Documents", "Downloads", "Pictures", "Music", "Videos"};
        for (String name : folders) Files.writeString(folder(root, name).resolve("keep.txt"), name);
        Path before = folder(root, "Desktop"), after = folder(made, "Desktop");
        Files.writeString(before.resolve("file.txt"), "old");
        Files.writeString(after.resolve("file.txt"), "new");
        Files.writeString(before.resolve("ReadMe"), "old");
        Files.writeString(after.resolve("README"), "new");
        Files.writeString(Files.createDirectory(before.resolve("work")).resolve("notes"), "old");
        Files.writeString(Files.createDirectory(after.resolve("work")).resolve("notes"), "new");
        Files.createSymbolicLink(after.resolve("Recovered"), tmp.resolve("missing"));
        Files.createDirectory(after.resolve("recovered (2)"));
        Path external = Files.writeString(tmp.resolve("external"), "unrelated");
        Files.createSymbolicLink(before.resolve("link"), external);
        Files.createSymbolicLink(after.resolve("broken"), tmp.resolve("missing"));
        Files.writeString(before.resolve("broken"), "old");

        UserFiles.replace(made.toFile(), root.toFile(), old.toFile());
        assert UserFiles.recover(old.toFile(), root.toFile());
        assert UserFiles.recover(old.toFile(), root.toFile());  // interrupted before cleanup
        for (String name : folders)
            assert Files.readString(root.resolve("Users/user/" + name + "/keep.txt")).equals(name);
        Path desktop = root.resolve("Users/user/Desktop"), saved = desktop.resolve("Recovered (3)");
        assert Files.readString(desktop.resolve("file.txt")).equals("new");
        assert Files.readString(desktop.resolve("README")).equals("new");
        assert Files.readString(desktop.resolve("work/notes")).equals("new");
        assert Files.readString(saved.resolve("file.txt")).equals("old");
        assert Files.readString(saved.resolve("ReadMe")).equals("old");
        assert Files.readString(saved.resolve("work/notes")).equals("old");
        assert Files.isSymbolicLink(desktop.resolve("broken"));
        assert Files.readString(saved.resolve("broken")).equals("old");
        assert Files.readSymbolicLink(desktop.resolve("link")).equals(external);
        assert Files.readString(external).equals("unrelated");
        assert !Files.exists(desktop.resolve("Recovered (4)"));
    }

    private static void interrupted(Path tmp) throws IOException {
        Path root = tmp.resolve("root"), old = windows(tmp.resolve("old"));
        Files.writeString(folder(old, "Music").resolve("song"), "music");
        assert !UserFiles.recover(old.toFile(), root.toFile());
        assert Files.readString(root.resolve("Users/user/Music/song")).equals("music");
        assert !UserFiles.recover(old.toFile(), root.toFile());
    }

    private static void blocked(Path tmp) throws IOException {
        Path root = windows(tmp.resolve("root")), old = windows(tmp.resolve("old")), made = windows(tmp.resolve("made"));
        Files.writeString(folder(old, "Desktop").resolve("moved"), "first");
        Path documents = folder(old, "Documents");
        Files.writeString(documents.resolve("keep"), "second");
        Path outside = Files.createDirectory(tmp.resolve("outside"));
        Path link = Files.createSymbolicLink(folder(root, "Desktop").resolveSibling("Documents"), outside);
        try {
            UserFiles.recover(old.toFile(), root.toFile());
            throw new AssertionError("followed a destination link");
        } catch (IOException expected) {
            assert Files.readString(documents.resolve("keep")).equals("second");
            assert !Files.exists(outside.resolve("keep"));
        }
        try {
            UserFiles.replace(made.toFile(), root.toFile(), old.toFile());
            throw new AssertionError("overwrote an unfinished backup");
        } catch (IOException expected) {
            assert Files.readString(documents.resolve("keep")).equals("second");
            assert Files.readString(root.resolve("Users/user/Desktop/moved")).equals("first");
            assert Files.isDirectory(made);
        }
        Files.delete(link);
        assert UserFiles.recover(old.toFile(), root.toFile());
        assert Files.readString(root.resolve("Users/user/Documents/keep")).equals("second");
        assert !Files.exists(root.resolve("Users/user/Desktop/Recovered"));

        Files.createSymbolicLink(old.resolve("Users/user/Pictures"), outside);
        Files.writeString(outside.resolve("private"), "unrelated");
        try {
            UserFiles.recover(old.toFile(), root.toFile());
            throw new AssertionError("followed a source link");
        } catch (IOException expected) {
            assert Files.readString(outside.resolve("private")).equals("unrelated");
        }
    }

    public static void main(String[] args) throws IOException {
        Path tmp = Files.createTempDirectory("user-files-test");
        try {
            reinstall(tmp.resolve("replace"));
            interrupted(tmp.resolve("interrupted"));
            blocked(tmp.resolve("blocked"));
        } finally {
            try (Stream<Path> paths = Files.walk(tmp)) {
                for (Path path : paths.sorted(Comparator.reverseOrder()).toArray(Path[]::new)) Files.delete(path);
            }
        }
    }
}
