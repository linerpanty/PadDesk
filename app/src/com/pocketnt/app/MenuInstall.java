package com.pocketnt.app;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.Path;

/** Only the six entries in Get programs can be managed by PadDesk. */
enum MenuInstall {
    CHROME("chrome", "Google Chrome", "Program Files/Google/Chrome/Application/chrome.exe"),
    VLC("vlc", "VLC", "Program Files/VideoLAN/VLC/vlc.exe"),
    NOTEPAD("notepadpp", "Notepad++", "Program Files/Notepad++/notepad++.exe"),
    SEVEN_ZIP("7zip", "7-Zip", "Program Files/7-Zip/7z.exe"),
    EVERYTHING("everything", "Everything", "Program Files/Everything/Everything.exe"),
    OPENSSH("openssh", "OpenSSH", "Windows/System32/OpenSSH/ssh.exe");

    final String id, title, exe;
    static final String CONTROL = "C:\\Windows\\System32\\control.exe\tappwiz.cpl";
    static final String DATA = "ProgramData/PocketNT";

    MenuInstall(String id, String title, String exe) {
        this.id = id;
        this.title = title;
        this.exe = exe;
    }

    boolean installed(File root) {
        return new File(root, exe).isFile();
    }

    // Old get.cmd left "<id>.done" with a single "ok" line. Never adopt an unrelated
    // installation just because the user picked the same directory as our installer.
    boolean managed(File root) {
        File program = new File(root, exe);
        try {
            if (!regular(root, program)) return false;
            String tag = readMarker(root, new File(new File(root, DATA), id + ".done"));
            File dir = program.getParentFile();
            if (this == SEVEN_ZIP)
                return (tag.equals("ok") || tag.equals("menu:" + id)) && regular(root, new File(dir, "Uninstall.exe"));
            for (String uninstaller : new String[] {"uninstall.exe", "Uninstall.exe", "unins000.exe", "uninst.exe"})
                if (new File(dir, uninstaller).isFile()) return false;
            File local = new File(dir, ".paddesk-menu"), inventory = new File(dir, ".paddesk-files");
            if (tag.equals("ok")) return Files.notExists(local.toPath(), LinkOption.NOFOLLOW_LINKS)
                    && Files.notExists(inventory.toPath(), LinkOption.NOFOLLOW_LINKS);
            return tag.equals("menu:" + id) && tag.equals(readMarker(root, local))
                    && regular(root, inventory) && inventory.length() > 0;
        } catch (IOException e) {
            return false;
        }
    }

    // Keep the new receipt in the installed directory too. If the directory is
    // replaced by a different installer, the old download record is insufficient.
    private static String readMarker(File root, File marker) throws IOException {
        if (!regular(root, marker) || marker.length() >= 32) return "";
        String s = new String(Files.readAllBytes(marker.toPath()), StandardCharsets.US_ASCII);
        if (s.endsWith("\r\n")) return s.substring(0, s.length() - 2);
        return s.endsWith("\n") ? s.substring(0, s.length() - 1) : s;
    }

    private static boolean regular(File root, File item) throws IOException {
        return Files.isRegularFile(item.toPath(), LinkOption.NOFOLLOW_LINKS)
                && item.getCanonicalFile().equals(new File(root.getCanonicalFile(), root.toPath().relativize(item.toPath()).toString()));
    }

    static File dataFolder(File root) throws IOException {
        Path dir = root.toPath();
        if (!Files.isDirectory(dir, LinkOption.NOFOLLOW_LINKS)) throw new IOException("Missing drive");
        for (String part : DATA.split("/")) {
            dir = dir.resolve(part);
            if (Files.notExists(dir, LinkOption.NOFOLLOW_LINKS)) Files.createDirectory(dir);
            if (!Files.isDirectory(dir, LinkOption.NOFOLLOW_LINKS)) throw new IOException("Invalid program directory");
        }
        return dir.toFile();
    }

    String installCommand(boolean tools) {
        String run = "C:\\ProgramData\\PocketNT\\get.cmd " + id + (tools && this != SEVEN_ZIP ? " tools" : "");
        // Run only the selected installer. OpenSSH keeps its console at the prompt.
        return this == OPENSSH ? "pntshell.exe\trun\tC:\\Windows\\System32\\cmd.exe\t/k " + run
                : "C:\\Windows\\System32\\cmd.exe\t/c\t" + run;
    }

    String location() {
        return "C:\\" + exe.substring(0, exe.lastIndexOf('/')).replace('/', '\\');
    }

    boolean legacy(File root) {
        try {
            return "ok".equals(readMarker(root, new File(new File(root, DATA), id + ".done")));
        } catch (IOException e) {
            return false;
        }
    }

    String removeCommand(File root) {
        return managed(root) ? "pntshell.exe\tremove\t" + id : CONTROL;
    }
}
