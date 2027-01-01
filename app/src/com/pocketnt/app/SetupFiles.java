package com.pocketnt.app;

import java.util.function.BiConsumer;

/** Which Windows image belongs to this app and which installation it describes. */
final class SetupFiles {
    private SetupFiles() { }

    // The current download can have a different language from the Windows that is still running.
    static final String SELECTED = "setup language", INSTALLED = "windows language";

    /** Use one preferences edit for all three changes. Putting null removes a key. */
    static void installed(String version, String language, BiConsumer<String, String> put) {
        put.accept("windows version", version);
        put.accept(INSTALLED, language);
        put.accept(SELECTED, null);
    }

    /** MediaStore can add a number when there is another file with this name. */
    static boolean ours(String app, String owner, String stem, String name) {
        if (!app.equals(owner) || name == null || !name.startsWith(stem)) return false;
        String suffix = name.substring(stem.length());
        return suffix.equals(".esd") || suffix.matches(" \\([0-9]+\\)\\.esd");
    }

    /** Prefer the longest usable partial file. A complete image must have exactly the expected size. */
    static boolean better(boolean pending, long bytes, long expected, long most) {
        return bytes > most && (pending ? bytes >= 0 && bytes <= expected : bytes == expected);
    }
}
