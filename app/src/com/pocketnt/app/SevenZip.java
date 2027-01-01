package com.pocketnt.app;

import android.content.Context;

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;

/** A normal 7-Zip install is offered explicitly. The other menu entries need only a private CLI. */
final class SevenZip {
    static final String ADDRESS = "https://www.7-zip.org/a/7z2607-arm64.exe";
    static final String SHA256 = "bec93af5b000d67803afe3190fff6d4194132fadd77aaf1719eeedbd86b54178";
    static final String FILE = "7zip.exe";

    private SevenZip() { }

    static boolean there(File root) {
        return MenuInstall.SEVEN_ZIP.installed(root) && new File(root, "Program Files/7-Zip/7z.dll").isFile();
    }

    static synchronized File folder(Context ctx, File root) throws IOException {
        File folder = MenuInstall.dataFolder(root);
        File part = File.createTempFile("get", ".tmp", folder);
        try (InputStream in = ctx.getResources().openRawResource(R.raw.get)) {
            Files.copy(in, part.toPath(), StandardCopyOption.REPLACE_EXISTING);
            Files.move(part.toPath(), new File(folder, "get.cmd").toPath(), StandardCopyOption.REPLACE_EXISTING);
        } finally {
            part.delete();
        }
        return folder;
    }

    // Do not install 7-Zip in Windows as a side effect of installing another program.
    static synchronized boolean tools(Context ctx, File root, File folder, Download.Progress progress) throws IOException {
        if (there(root)) return false;
        File to = new File(folder, ProgramTools.DIRECTORY);
        if (!ProgramTools.ready(to)) {
            File setup = new File(ctx.getApplicationInfo().nativeLibraryDir, "libpntsetup.so");
            File work = Files.createTempDirectory(ctx.getCacheDir().toPath(), "program-tools").toFile();
            File archive = new File(work, FILE);
            try {
                Download.get(ctx, ADDRESS, SHA256, archive, progress);
                ProgramTools.extract(setup, work, to);
            } catch (IOException e) {
                throw new IOException(ctx.getString(R.string.program_tools_failed), e);
            } finally {
                archive.delete();
                new File(work, "7z.exe").delete();
                new File(work, "7z.dll").delete();
                work.delete();
            }
        }
        return true;
    }
}
