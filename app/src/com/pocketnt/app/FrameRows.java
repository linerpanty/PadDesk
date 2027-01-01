package com.pocketnt.app;

import java.io.IOException;
import java.nio.IntBuffer;

/** Packs a dirty rectangle from the shared frame for Bitmap.setPixels. Stride is in pixels. */
final class FrameRows {
    private FrameRows() {}

    // Keep the Java fallback's scratch array within 256 KiB, or one wide scanline.
    static int rowsPerBatch(int width) {
        return Math.max(1, (64 * 1024) / width);
    }

    // The original host sends width, height, row bytes and offset. A fifth
    // field can explicitly request BGRX (0) or describe an RGBA mapping (1).
    static int mappedBytes(int[] v, long available) throws IOException {
        if (v.length != 4 && !(v.length == 5 && (v[4] == 0 || v[4] == 1)))
            throw new IOException("Invalid display format");
        if (v[0] <= 0 || v[1] <= 0 || v[2] < 4L * v[0] || v[2] % 4 != 0 || v[3] < 0)
            throw new IOException("Invalid display dimensions");
        long size = v[3] + (long) v[2] * v[1];
        if (size > Integer.MAX_VALUE || size > available)
            throw new IOException("Invalid display mapping");
        return (int) size;
    }

    // BGRX has an unused high byte, even for a fully opaque desktop.
    static void makeOpaque(int[] pixels, int count) {
        for (int i = 0; i < count; ++i) pixels[i] |= 0xff000000;
    }

    // RGBA bytes read in little-endian order are ABGR. Bitmap.setPixels wants ARGB.
    static void swapRedBlue(int[] pixels, int count) {
        for (int i = 0; i < count; i++) {
            int v = pixels[i];
            pixels[i] = (v & 0xff00ff00) | ((v & 0xff) << 16) | ((v >>> 16) & 0xff);
        }
    }

    static int[] copy(IntBuffer shared, int stride, int x, int y, int w, int h, int[] pixels) {
        int needed = w * h;
        if (pixels.length < needed) pixels = new int[needed];
        if (x == 0 && w == stride) {
            // Full-width updates are contiguous, even when they start partway down the frame.
            shared.position(y * stride);
            shared.get(pixels, 0, needed);
        } else {
            for (int j = 0; j < h; j++) {
                shared.position((y + j) * stride + x);
                shared.get(pixels, j * w, w);
            }
        }
        return pixels;
    }
}
