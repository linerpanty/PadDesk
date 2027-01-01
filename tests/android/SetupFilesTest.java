package com.pocketnt.app;

import java.util.HashMap;
import java.util.Map;
import java.util.function.BiConsumer;

/** Host checks for download selection and Windows language changes. Run with assertions enabled. */
public final class SetupFilesTest {
    private static void images() {
        String app = "dev.linerpanty.paddesk", upstream = "com.pocketnt.app", stem = "Windows11-26H2-Arm64-Japanese";
        assert SetupFiles.ours(app, app, stem, stem + ".esd");
        assert SetupFiles.ours(app, app, stem, stem + " (1).esd");
        assert SetupFiles.ours(app, app, stem, stem + " (12).esd");
        assert SetupFiles.ours(upstream, upstream, stem, stem + ".esd");
        assert !SetupFiles.ours(app, upstream, stem, stem + ".esd");
        assert !SetupFiles.ours(app, null, stem, stem + ".esd");
        assert !SetupFiles.ours(app, app, stem, null);
        for (String suffix : new String[] {"", "-notes.txt", ".esd.backup", "-copy.esd", " (old).esd", " ().esd", " (1).esd.tmp"})
            assert !SetupFiles.ours(app, app, stem, stem + suffix) : suffix;
        assert !SetupFiles.ours(app, app, stem, "Windows11-26H2-Arm64-English.esd");

        long size = 6_563_094_951L;
        assert SetupFiles.better(false, size, size, -1);
        assert !SetupFiles.better(false, size - 1, size, -1);
        assert !SetupFiles.better(false, size + 1, size, -1);
        long most = -1;
        for (long bytes : new long[] {-1, 0, 5_000_000_000L, size + 1, 1024})
            if (SetupFiles.better(true, bytes, size, most)) most = bytes;
        assert most == 5_000_000_000L;
        assert SetupFiles.better(true, 0, size, -1);
        assert SetupFiles.better(true, size, size, most);  // interrupted just before verification
        assert !SetupFiles.better(true, size, size, size);
    }

    private static void language() {
        Map<String, String> prefs = new HashMap<>();
        BiConsumer<String, String> put = (key, value) -> {
            if (value == null) prefs.remove(key);
            else prefs.put(key, value);
        };
        put.accept(SetupFiles.SELECTED, "en"); // first download, before Windows is installed
        assert !prefs.containsKey("windows language");
        assert prefs.get(SetupFiles.SELECTED).equals("en");
        SetupFiles.installed("24H2", "en", put);
        assert !prefs.containsKey(SetupFiles.SELECTED);
        put.accept(SetupFiles.SELECTED, "ja"); // a reinstall was paused, failed or cancelled
        assert prefs.get("windows language").equals("en");
        assert prefs.get("windows version").equals("24H2");
        assert prefs.get(SetupFiles.SELECTED).equals("ja");
        SetupFiles.installed("26H2", "ja", put);
        assert prefs.get("windows language").equals("ja");
        assert prefs.get("windows version").equals("26H2");
        assert !prefs.containsKey(SetupFiles.SELECTED);
        put.accept(SetupFiles.SELECTED, "de"); // import from a PC, language unknown
        SetupFiles.installed("from rootfs.tar", null, put);
        assert prefs.get("windows version").equals("from rootfs.tar");
        assert !prefs.containsKey("windows language");
        assert !prefs.containsKey(SetupFiles.SELECTED);
    }

    public static void main(String[] args) {
        images();
        language();
    }
}
