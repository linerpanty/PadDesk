package com.pocketnt.app;

import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.HardwareRenderer;
import android.graphics.Paint;
import android.graphics.PixelFormat;
import android.graphics.RectF;
import android.graphics.RenderNode;
import android.media.Image;
import android.media.ImageReader;
import android.os.Looper;
import android.os.SystemClock;

import java.lang.reflect.Field;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.IntBuffer;
import java.util.Arrays;

/** Offscreen HWUI comparison of the desktop base and moving detail layer (API 29+). */
public final class FrameHwTest {
    static final int W = 640, H = 400, STRIDE = W + 8;
    static final int X = 140, Y = 100;
    // The guest has already composited the selection into little-endian BGRX.
    static final int WALL = 0x007898ad, BLUE = 0x0074a7d4;
    private static int mismatches;

    private static void fill(ByteBuffer buf, int x, int y, int w, int h, int bgrx) {
        for (int j = y; j < y + h; ++j)
            for (int i = x; i < x + w; ++i) buf.putInt(4 * (j * STRIDE + i), bgrx);
    }

    private static Image read(ImageReader reader) {
        long until = SystemClock.uptimeMillis() + 3000;
        do {
            Image result = reader.acquireNextImage();
            if (result != null) return result;
            SystemClock.sleep(5);
        } while (SystemClock.uptimeMillis() < until);
        throw new AssertionError("GPU frame timeout");
    }

    private static void check(Image.Plane p, float scale, int x, int y, int expected, String tag) {
        ByteBuffer bytes = p.getBuffer();
        int pos = bytes.position() + (int) (y * scale) * p.getRowStride() + (int) (x * scale) * p.getPixelStride();
        int r = bytes.get(pos) & 255, g = bytes.get(pos + 1) & 255, b = bytes.get(pos + 2) & 255;
        int error = Math.max(Math.abs(r - (expected >> 16 & 255)),
                Math.max(Math.abs(g - (expected >> 8 & 255)), Math.abs(b - (expected & 255))));
        if (error > 3) mismatches++;
        System.out.printf(" %s=%02x%02x%02x%s", tag, r, g, b, error > 3 ? "!" : "");
    }

    private static void run(float scale) throws Exception {
        int w = (int) (W * scale), h = (int) (H * scale);
        ByteBuffer src = ByteBuffer.allocateDirect(STRIDE * H * 4).order(ByteOrder.LITTLE_ENDIAN);
        DesktopFrame.Buffer store = new DesktopFrame.Buffer(W, H, STRIDE, src);
        Paint paint = new Paint(Paint.FILTER_BITMAP_FLAG);
        RectF to = new RectF(0, 0, w, h);
        RenderNode node = new RenderNode("desktop");
        node.setPosition(0, 0, w, h);
        try (ImageReader reader = ImageReader.newInstance(w, h, PixelFormat.RGBA_8888, 3)) {
            HardwareRenderer renderer = new HardwareRenderer();
            try {
                renderer.setOpaque(true);
                renderer.setSurface(reader.getSurface());
                renderer.setContentRoot(node);
                // First damage sets a baseline. The second starts a detail area
                // with 32 px of extra travel. The fourth reuses its first bitmap.
                for (int i = 0; i <= 5; ++i) {
                    boolean clear = i == 0 || i == 5;
                    int rw = 92 + i * 8, rh = 56 + i * 8;
                    if (clear) fill(src, 0, 0, W, H, WALL);
                    else fill(src, X, Y, rw, rh, BLUE);
                    DesktopFrame result = clear ? store.copy(0, 0, W, H) : store.copy(X, Y, rw, rh);
                    DesktopFrame frame = result.acquire();
                    try {
                        Canvas canvas = node.beginRecording(w, h);
                        try {
                            if (!canvas.isHardwareAccelerated()) throw new AssertionError("No HWUI canvas");
                            canvas.drawColor(0xff000000);
                            frame.draw(canvas, to, paint);
                        } finally {
                            node.endRecording();
                        }
                        int status = renderer.createRenderRequest().setWaitForPresent(true).syncAndDraw();
                        if ((status & ~HardwareRenderer.SYNC_REDRAW_REQUESTED) != 0)
                            throw new AssertionError("syncAndDraw returned " + status);
                        try (Image image = read(reader)) {
                            Image.Plane p = image.getPlanes()[0];
                            if (p.getPixelStride() < 3) throw new AssertionError("Not RGB");
                            System.out.printf("scale=%.2f frame=%d", scale, i);
                            check(p, scale, X + 36, Y + 22, clear ? WALL : BLUE, "center");
                            check(p, scale, X + rw - 4, Y + 24, clear ? WALL : BLUE, "edge");
                            check(p, scale, X - 16, Y + 22, WALL, "guard");
                            check(p, scale, X + 16, Y - 16, WALL, "above");
                            check(p, scale, X + rw + 8, Y + 22, WALL, "outside");
                            check(p, scale, W - 20, H - 20, WALL, "base");
                            System.out.println();
                        }
                    } finally {
                        frame.release();
                    }
                }
            } finally {
                renderer.destroy();
            }
        }
    }

    // Record only six 24-pixel tiles of the tablet desktop and an opaque reference
    // strip. Both go through the same GPU filter, without another full-size frame
    // or a queue of full-size ImageReader buffers.
    private static final class WindowCheck {
        static final int WIDTH = 2048, HEIGHT = 1536, ROW = WIDTH + 8;
        static final int TILE = 24, COUNT = 6, OUT_W = COUNT * TILE, OUT_H = 4 * TILE;
        final ByteBuffer source = ByteBuffer.allocateDirect(4 * ROW * HEIGHT).order(ByteOrder.LITTLE_ENDIAN);
        final IntBuffer pixels = source.asIntBuffer();
        final int[] line = new int[ROW], samples = new int[OUT_W * TILE];
        final DesktopFrame.Buffer store = new DesktopFrame.Buffer(WIDTH, HEIGHT, ROW, source);
        final Bitmap reference = Bitmap.createBitmap(OUT_W, TILE, Bitmap.Config.ARGB_8888);
        final RenderNode node = new RenderNode("window edges");
        final Paint paint = new Paint(Paint.FILTER_BITMAP_FLAG);
        final Field area;
        int checked;

        WindowCheck() throws Exception {
            // A correct-looking result on the base-only path would miss the regression.
            area = DesktopFrame.class.getDeclaredField("area");
            area.setAccessible(true);
            reference.setHasAlpha(false);
            node.setPosition(0, 0, OUT_W, OUT_H);
        }

        DesktopFrame update(int x, int y, int w, int h, int color) throws Exception {
            Arrays.fill(line, color);
            for (int j = y; j < y + h; ++j) {
                pixels.position(j * ROW + x);
                pixels.put(line, 0, w);
            }
            return store.copy(x, y, w, h);
        }

        void record(DesktopFrame frame, int[] points) {
            // Align each tile's origin to four texels to preserve the desktop's
            // subpixel phase at 75%, even at a non-aligned window boundary.
            for (int k = 0; k < COUNT; ++k) {
                int x = points[2 * k] = Math.max(0, Math.min(WIDTH - TILE, points[2 * k] - TILE / 2)) & ~3;
                int y = points[2 * k + 1] = Math.max(0, Math.min(HEIGHT - TILE, points[2 * k + 1] - TILE / 2)) & ~3;
                for (int j = 0; j < TILE; ++j)
                    for (int i = 0; i < TILE; ++i)
                        samples[j * OUT_W + k * TILE + i] = pixels.get((y + j) * ROW + x + i) | 0xff000000;
            }
            reference.setPixels(samples, 0, OUT_W, 0, 0, OUT_W, TILE);
            Canvas canvas = node.beginRecording(OUT_W, OUT_H);
            try {
                canvas.drawColor(0xff000000);
                for (int pass = 0; pass < 2; ++pass) {
                    float scale = pass == 0 ? 0.75f : 1f;
                    int top = pass * 2 * TILE, side = (int) (TILE * scale);
                    for (int k = 0; k < COUNT; ++k) {
                        int save = canvas.save();
                        canvas.clipRect(k * side, top, (k + 1) * side, top + side);
                        float l = k * side - points[2 * k] * scale, t = top - points[2 * k + 1] * scale;
                        frame.draw(canvas, new RectF(l, t, l + WIDTH * scale, t + HEIGHT * scale), paint);
                        canvas.restoreToCount(save);
                    }
                    canvas.drawBitmap(reference, null, new RectF(0, top + TILE, COUNT * side, top + TILE + side), paint);
                }
            } finally {
                node.endRecording();
            }
        }

        void verify(HardwareRenderer renderer, ImageReader reader, DesktopFrame result, boolean detail,
                    String tag, int x, int y, int w, int h, int extraX, int extraY) throws Exception {
            DesktopFrame frame = result.acquire();
            try {
                if ((area.get(frame) != null) != detail) throw new AssertionError(tag + " unexpected detail state");
                record(frame, new int[] {x, y, x + w, y, x, y + h, x + w, y + h, x + w / 2, y + h / 2, extraX, extraY});
                int status = renderer.createRenderRequest().setWaitForPresent(true).syncAndDraw();
                if ((status & ~HardwareRenderer.SYNC_REDRAW_REQUESTED) != 0)
                    throw new AssertionError(tag + " syncAndDraw returned " + status);
                try (Image image = read(reader)) {
                    Image.Plane plane = image.getPlanes()[0];
                    ByteBuffer bytes = plane.getBuffer();
                    int row = plane.getRowStride(), pixel = plane.getPixelStride();
                    if (pixel < 3) throw new AssertionError("Not RGB");
                    for (int pass = 0; pass < 2; ++pass) {
                        int top = pass * 2 * TILE, side = pass == 0 ? 18 : TILE;
                        for (int j = 0; j < side; ++j) {
                            for (int i = 0; i < COUNT * side; ++i) {
                                int pos = bytes.position() + (top + j) * row + i * pixel;
                                for (int c = 0; c < 3; ++c) {
                                    int got = bytes.get(pos + c) & 255, want = bytes.get(pos + TILE * row + c) & 255;
                                    if (Math.abs(got - want) > 3)
                                        throw new AssertionError(tag + " scale=" + (pass == 0 ? "0.75" : "1") +
                                                " tile=" + i / side + " at " + i % side + "," + j +
                                                " channel=" + c + " got=" + got + " expected=" + want);
                                }
                                ++checked;
                            }
                        }
                    }
                }
            } finally {
                frame.release();
            }
        }

        void run() throws Exception {
            update(0, 0, WIDTH, HEIGHT, WALL);
            try (ImageReader reader = ImageReader.newInstance(OUT_W, OUT_H, PixelFormat.RGBA_8888, 3)) {
                HardwareRenderer renderer = new HardwareRenderer();
                try {
                    renderer.setOpaque(true);
                    renderer.setSurface(reader.getSurface());
                    renderer.setContentRoot(node);
                    // Interior fractional edges, then the top-left and bottom-right screen edges.
                    int previousX = 12, previousY = 12;
                    // The sixth frame reuses frame four's bitmap. A two-color alternation
                    // could hide a missing upload to that buffer.
                    int[] colors = {0x00ca4d28, 0x003c8066, 0x00a75291, 0x00298c73, 0x00d66c39, BLUE};
                    for (int[] bounds : new int[][] {{137, 93, 640, 480}, {0, 0, 640, 480}, {768, 816, 1280, 720}}) {
                        int x = bounds[0], y = bounds[1], w = bounds[2], h = bounds[3];
                        for (int i = 1; i <= colors.length; ++i) {
                            DesktopFrame frame = update(x, y, w, h, colors[i - 1]);
                            // Check the handoff, the last base update, both fresh patches and first reuse.
                            if (i != 2) verify(renderer, reader, frame, i >= 4, w + "x" + h + " frame " + i,
                                    x, y, w, h, previousX, previousY);
                        }
                        previousX = x + w - 3;
                        previousY = y + h - 3;
                    }
                    // Retire the 720p crop after eight tiny changes, restore both bases, then start a small patch.
                    for (int i = 1; i <= 10; ++i) {
                        DesktopFrame frame = update(833, 855, 11, 9, colors[i % 3]);
                        if (i == 1 || i >= 7) verify(renderer, reader, frame, i < 8 || i == 10, "caret " + i,
                                768, 816, 1280, 720, 833, 855);
                    }
                    verify(renderer, reader, update(0, 0, WIDTH, HEIGHT, WALL), false, "clear",
                            768, 816, 1280, 720, 833, 855);
                } finally {
                    renderer.destroy();
                }
            }
            System.out.println("HWUI tablet windows passed at 75% and 100%, " + checked + " pixel comparisons");
        }
    }

    // Inspect the backing bytes as well. Bitmap.getPixel() can force opaque alpha.
    private static int nonOpaque() {
        Bitmap b = Bitmap.createBitmap(11, 3, Bitmap.Config.ARGB_8888);
        b.setHasAlpha(false);
        ByteBuffer source = ByteBuffer.allocateDirect(11 * 3 * 4).order(ByteOrder.LITTLE_ENDIAN);
        for (int i = 0; i < 33; ++i) source.putInt(4 * i, BLUE | ((i * 57 & 255) << 24));
        if (!FramePixels.transfer(b, source, 11, 0, 0, 11, 3)) throw new AssertionError("JNI transfer failed");
        ByteBuffer bytes = ByteBuffer.allocateDirect(b.getByteCount());
        b.copyPixelsToBuffer(bytes);
        int count = 0;
        for (int y = 0; y < 3; ++y)
            for (int x = 0; x < 11; ++x)
                if ((bytes.get(y * b.getRowBytes() + 4 * x + 3) & 255) != 255) count++;
        return count;
    }

    @SuppressWarnings("deprecation")
    public static void main(String[] args) {
        try {
            if (Looper.myLooper() == null) Looper.prepareMainLooper();
            if (!FramePixels.AVAILABLE) throw new AssertionError("Missing libpntframe.so");
            int badAlpha = nonOpaque();
            System.out.println("nonOpaque=" + badAlpha + "/33 expected center=74a7d4 wallpaper=7898ad");
            run(1.0f);
            run(0.75f);
            run(1.5f);
            System.out.println("HWUI channel errors >3 at " + mismatches + "/108 sample points");
            if (mismatches != 0 || badAlpha != 0) throw new AssertionError("Hardware frame regression");
            new WindowCheck().run();
            System.out.println("FrameHwTest PASS");
            System.exit(0);
        } catch (Throwable t) {
            t.printStackTrace();
            System.exit(1);
        }
    }
}
