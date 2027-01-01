package com.pocketnt.app;

import android.graphics.Bitmap;

import java.nio.ByteBuffer;

/** Writes one dirty rectangle directly to an opaque back buffer, where supported. */
final class FramePixels {
    private FramePixels() {}

    static final boolean AVAILABLE = load();

    private static boolean load() {
        try {
            System.loadLibrary("pntframe");
            return true;
        } catch (UnsatisfiedLinkError unavailable) {
            return false;  // A build without the optional bridge still uses the Java copy.
        }
    }

    static native boolean transfer(Bitmap target, ByteBuffer source, int stride,
                                   int x, int y, int width, int height);
}
