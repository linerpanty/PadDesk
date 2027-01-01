package com.pocketnt.app;

import java.io.File;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Comparator;

/** Optionally pass a host pntsetup and a 26.07 arm64 SFX for the full extraction check. */
public final class ProgramToolsTest {
    public static void main(String[] args) throws Exception {
        Path tmp = Files.createTempDirectory("program-tools");
        try {
            File work = Files.createDirectory(tmp.resolve("input")).toFile();
            File to = new File(tmp.toFile(), ProgramTools.DIRECTORY);
            assert !ProgramTools.ready(to);
            assert to.mkdir();
            Files.writeString(to.toPath().resolve("7z.exe"), "not an extractor");
            Files.writeString(to.toPath().resolve("7z.dll"), "not a library");
            assert !ProgramTools.ready(to);
            if (args.length == 2) {
                File setup = new File(args[0]);
                Files.copy(Path.of(args[1]), new File(work, "7zip.exe").toPath());
                ProgramTools.extract(setup, work, to);
                assert ProgramTools.ready(to);
                assert to.list().length == 2;
                assert work.list().length == 1;
                Path link = tmp.resolve("linked");
                Files.createSymbolicLink(link, to.toPath());
                assert !ProgramTools.ready(link.toFile());
                for (String name : new String[] {"7z.exe", "7z.dll"}) {
                    Path file = to.toPath().resolve(name);
                    Files.move(file, tmp.resolve(name));
                    Files.createSymbolicLink(file, tmp.resolve(name));
                    assert !ProgramTools.ready(to);
                    Files.delete(file);
                    Files.move(tmp.resolve(name), file);
                }
                Files.writeString(new File(work, "7zip.exe").toPath(), "truncated");
                try {
                    ProgramTools.extract(setup, work, to);
                    throw new AssertionError("accepted a broken archive");
                } catch (IOException expected) { }
                assert ProgramTools.ready(to);
            }
        } finally {
            try (var paths = Files.walk(tmp)) {
                for (Path file : paths.sorted(Comparator.reverseOrder()).toList()) Files.delete(file);
            }
        }
    }
}
