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

    /** A Surface to write frames to; 0 if there is none. To be closed. */
    static native long open(android.view.Surface surface);

    static native void close(long window);

    /** Where the frame is in the Surface, and the part of the Surface that it may cover. */
    static native void place(long window, float left, float top, float right, float bottom,
                             int clipLeft, int clipTop, int clipRight, int clipBottom);

    /** Writes the changed rectangle of a frame of this size to the Surface and shows it. */
    static native boolean post(long window, ByteBuffer source, int stride, int frameWidth, int frameHeight,
                               int x, int y, int width, int height);
}
