package com.pocketnt.app;

import java.io.ByteArrayInputStream;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Comparator;
import java.util.stream.Stream;

/** File handoff checks using private temporary directories. Run with assertions enabled. */
public final class IncomingFileTest {
    private static void names() {
        assert IncomingFile.name(null).equals("file");
        assert IncomingFile.name("... ").equals("file");
        assert IncomingFile.name("folder/文書.txt ").equals("文書.txt");
        assert IncomingFile.name("a\\b:c\t.csv").equals("a_b_c_.csv");
        assert IncomingFile.name("文書\u202e.txt").equals("文書_.txt");
    }

    private static void storage(Path tmp) throws IOException {
        File drive = Files.createDirectory(tmp.resolve("drive")).toFile();
        File other = Files.createDirectory(tmp.resolve("drive2")).toFile();
        File text = Files.createFile(drive.toPath().resolve("notes.TXT")).toFile();
        File program = Files.createFile(drive.toPath().resolve("setup.exe")).toFile();
        File outside = Files.createFile(other.toPath().resolve("other.txt")).toFile();
        IncomingFile item = IncomingFile.onDrive(drive, text);
        assert item != null && !item.copy && item.harmless();
        assert item.windowsPath.equals("D:\\notes.TXT");
        assert !IncomingFile.onDrive(drive, program).harmless();
        assert IncomingFile.onDrive(drive, outside) == null;
        assert IncomingFile.onDrive(drive, drive) == null;
        assert IncomingFile.onDrive(drive, new File(drive, "missing")) == null;
    }

    private static void downloads(Path tmp) throws IOException {
        File drive = Files.createDirectory(tmp.resolve("root")).toFile();
        File dir = IncomingFile.downloads(drive);
        File dest = new File(dir, "setup (2).exe");
        IncomingFile item = IncomingFile.download(dir, dest);
        assert item.copy && !item.harmless();
        assert item.windowsPath.equals("C:\\Users\\user\\Downloads\\setup (2).exe");
        assert !dest.exists();  // nothing written before the user agrees
        try {
            IncomingFile.download(dir, new File(drive, "other.txt"));
            throw new AssertionError("unexpected destination");
        } catch (IOException expected) { }
        try {
            item.save(drive, new InputStream() {
                private int reads;
                @Override public int read() throws IOException {
                    if (++reads == 1) return 7;
                    throw new IOException("interrupted");
                }
            });
            throw new AssertionError("failed import reported success");
        } catch (IOException expected) {
            assert !dest.exists();
        }
        item.save(drive, new ByteArrayInputStream(new byte[]{1, 2}));
        try {
            item.save(drive, new ByteArrayInputStream(new byte[]{3}));
            throw new AssertionError("overwrote file");
        } catch (IOException expected) {
            assert java.util.Arrays.equals(Files.readAllBytes(dest.toPath()), new byte[]{1, 2});
        }
        if (File.separatorChar == '/') {
            Files.delete(dest.toPath());
            Files.delete(dir.toPath());
            Files.createSymbolicLink(dir.toPath(), tmp);
            try {
                item.save(drive, new ByteArrayInputStream(new byte[]{1}));
                throw new AssertionError("followed a changed destination");
            } catch (IOException expected) {
                assert !Files.exists(tmp.resolve(dest.getName()));
            }
        }
    }

    public static void main(String[] args) throws IOException {
        Path tmp = Files.createTempDirectory("incoming-file-test");
        try {
            names();
            storage(tmp);
            downloads(tmp);
        } finally {
            try (Stream<Path> paths = Files.walk(tmp)) {
                for (Path path : paths.sorted(Comparator.reverseOrder()).toArray(Path[]::new)) Files.delete(path);
            }
        }
    }
}
