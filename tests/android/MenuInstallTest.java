package com.pocketnt.app;

import java.io.File;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Comparator;
import java.util.HashSet;
import java.util.Set;

public final class MenuInstallTest {
    // Optional read-only check against the drive produced by the real Windows
    // installer script, e.g. MenuInstallTest /path/to/rootfs chrome vlc.
    private static void verifyDrive(String[] args) throws IOException {
        File drive = new File(args[0]);
        Set<String> expected = new HashSet<>(java.util.Arrays.asList(args).subList(1, args.length));
        for (MenuInstall app : MenuInstall.values()) {
            if (!expected.remove(app.id)) continue;
            assert app.installed(drive) && app.managed(drive) : app.id;
            assert app.removeCommand(drive).equals("pntshell.exe\tremove\t" + app.id);
            if (!app.legacy(drive) && app != MenuInstall.SEVEN_ZIP) {
                Path program = drive.toPath().resolve(app.exe);
                Path inventory = program.resolveSibling(".paddesk-files");
                var files = Files.readAllLines(inventory, java.nio.charset.StandardCharsets.UTF_16LE);
                assert files.contains(program.getFileName().toString()) : app.id;
                for (String file : files) {
                    Path entry = program.resolveSibling(file.replace('\\', '/')).normalize();
                    assert entry.startsWith(program.getParent()) && Files.isRegularFile(entry) : entry;
                }
            }
            System.out.println("ok  " + app.id);
        }
        if (!expected.isEmpty()) throw new IllegalArgumentException("Unknown menu entries " + expected);
    }

    public static void main(String[] args) throws Exception {
        if (args.length > 0) {
            verifyDrive(args);
            return;
        }
        Path tmp = Files.createTempDirectory("menu-install");
        try {
            Path root = Files.createDirectory(tmp.resolve("C"));
            File drive = root.toFile();
            Path folder = MenuInstall.dataFolder(drive).toPath();
            Set<String> ids = new HashSet<>();
            for (MenuInstall app : MenuInstall.values()) {
                assert ids.add(app.id);
                assert !app.installed(drive);
                assert !app.managed(drive);
                assert app.removeCommand(drive).equals(MenuInstall.CONTROL);
                Path exe = root.resolve(app.exe);
                Files.createDirectories(exe.getParent());
                Files.createFile(exe);
                assert app.installed(drive);
                assert !app.managed(drive);
                Path receipt = folder.resolve(app.id + ".done");
                for (String other : new String[] {"", "error", "ok but failed", "menu:other", "ok\njunk", "ok\n\n", " ok", "ok\0", "x".repeat(32)}) {
                    Files.writeString(receipt, other);
                    assert !app.managed(drive);
                    assert app.removeCommand(drive).equals(MenuInstall.CONTROL);
                }
                Path uninstaller = exe.resolveSibling("Uninstall.exe");
                if (app == MenuInstall.SEVEN_ZIP) {
                    Files.writeString(receipt, "ok");
                    assert !app.managed(drive);
                    Files.createFile(uninstaller);
                }
                for (String marker : new String[] {"ok\r\n", "menu:" + app.id + "\r\n"}) {
                    Files.writeString(receipt, marker);
                    if (marker.startsWith("menu:") && app != MenuInstall.SEVEN_ZIP) {
                        assert !app.managed(drive);
                        Path tag = exe.resolveSibling(".paddesk-menu");
                        Files.writeString(tag, "menu:other");
                        assert !app.managed(drive);
                        Files.writeString(tag, marker);
                        assert !app.managed(drive);
                        Files.writeString(exe.resolveSibling(".paddesk-files"), exe.getFileName().toString() + "\n");
                        Files.writeString(receipt, "ok");
                        assert !app.managed(drive) : "never downgrade a new install to whole-folder removal";
                        Files.writeString(receipt, marker);
                        Files.createFile(uninstaller);
                        assert app.removeCommand(drive).equals(MenuInstall.CONTROL);
                        Files.delete(uninstaller);
                    }
                    assert app.managed(drive);
                    assert app.legacy(drive) == marker.startsWith("ok");
                    assert ("C:\\" + app.exe.replace('/', '\\')).startsWith(app.location() + "\\");
                    assert app.removeCommand(drive).equals("pntshell.exe\tremove\t" + app.id);
                }
                for (boolean tools : new boolean[] {false, true}) {
                    String line = app.installCommand(tools);
                    assert line.endsWith("get.cmd " + app.id + (tools && app != MenuInstall.SEVEN_ZIP ? " tools" : ""));
                    assert !line.contains("&");
                    assert line.contains("/k ") == (app == MenuInstall.OPENSSH);
                    assert line.contains("get.cmd 7zip") == (app == MenuInstall.SEVEN_ZIP);
                }
                Files.delete(exe);
                assert !app.managed(drive);
                Files.createSymbolicLink(exe, receipt);
                assert !app.managed(drive);
                Files.delete(exe);
                Files.createFile(exe);
                Files.delete(receipt);
                Files.createSymbolicLink(receipt, Files.writeString(tmp.resolve(app.id), "ok\r\n"));
                assert !app.managed(drive);
            }
            assert ids.equals(Set.of("chrome", "vlc", "notepadpp", "7zip", "everything", "openssh"));
            Path other = Files.createDirectory(tmp.resolve("other"));
            Files.createSymbolicLink(other.resolve("ProgramData"), root.resolve("ProgramData"));
            try {
                MenuInstall.dataFolder(other.toFile());
                throw new AssertionError("linked ProgramData");
            } catch (IOException expected) { }
        } finally {
            try (var paths = Files.walk(tmp)) {
                for (Path file : paths.sorted(Comparator.reverseOrder()).toList()) Files.delete(file);
            }
        }
    }
}
