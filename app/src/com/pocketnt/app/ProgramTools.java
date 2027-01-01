package com.pocketnt.app;

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.StandardCopyOption;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.concurrent.TimeUnit;

/** Verify the helper before caching it and before every use. The guest can write to its own drive. */
final class ProgramTools {
    static final String DIRECTORY = "tools-2607";
    private static final String EXE = "7fc7a7f626dd8b62199d6dd7338627b1dec5e8957fb1e54941084bfb5dc71615";
    private static final String DLL = "30e70da4b8e297deeb2ae295dac98b0f5ba8d05d94e2e7402754f35bdb11bca8";

    private ProgramTools() { }

    static boolean ready(File dir) throws IOException {
        return Files.isDirectory(dir.toPath(), LinkOption.NOFOLLOW_LINKS)
                && matches(new File(dir, "7z.exe"), EXE) && matches(new File(dir, "7z.dll"), DLL);
    }

    private static boolean matches(File file, String expected) throws IOException {
        if (!Files.isRegularFile(file.toPath(), LinkOption.NOFOLLOW_LINKS) || file.length() > 4 * 1024 * 1024) return false;
        try (InputStream in = Files.newInputStream(file.toPath())) {
            MessageDigest hash = MessageDigest.getInstance("SHA-256");
            byte[] b = new byte[32768];
            for (int n; (n = in.read(b)) > 0; ) hash.update(b, 0, n);
            byte[] digest = hash.digest();
            for (int i = 0; i < digest.length; i++)
                if ((digest[i] & 255) != Integer.parseInt(expected.substring(2 * i, 2 * i + 2), 16)) return false;
            return true;
        } catch (NoSuchAlgorithmException e) {
            throw new IOException(e);
        }
    }

    static void extract(File setup, File work, File to) throws IOException {
        Process process = new ProcessBuilder(setup.getAbsolutePath(), "7z-tools").directory(work).start();
        try {
            if (!process.waitFor(45, TimeUnit.SECONDS) || process.exitValue() != 0 || !ready(work))
                throw new IOException("7z-tools");
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
            throw new IOException(e);
        } finally {
            if (process.isAlive()) process.destroyForcibly();
        }
        if (Files.notExists(to.toPath(), LinkOption.NOFOLLOW_LINKS)) Files.createDirectory(to.toPath());
        if (!Files.isDirectory(to.toPath(), LinkOption.NOFOLLOW_LINKS)) throw new IOException("Invalid tools directory");
        for (String name : new String[] {"7z.dll", "7z.exe"})
            Files.move(new File(work, name).toPath(), new File(to, name).toPath(), StandardCopyOption.REPLACE_EXISTING);
        if (!ready(to)) throw new IOException("7z-tools");
    }
}
