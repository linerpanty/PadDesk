package com.pocketnt.app;

import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.Arrays;
import java.util.Random;
import java.util.concurrent.FutureTask;
import java.util.concurrent.TimeUnit;

/** Device-only comparison of the native upload with the previous Bitmap.setPixels path. */
public final class FramePixelsTest {
    private static void require(boolean ok) {
        if (!ok) throw new AssertionError();
    }

    public static void main(String[] args) {
        try {
            check();
        } catch (Throwable error) {
            error.printStackTrace();
            System.exit(1);
        }
    }

    private static void checkUpdates(int stride, boolean rgba, boolean direct) throws InterruptedException {
        int w = 360, h = 240;
        int bytes = stride * h * 4;
        ByteBuffer src = (direct ? ByteBuffer.allocateDirect(bytes) : ByteBuffer.allocate(bytes)).order(ByteOrder.LITTLE_ENDIAN);
        DesktopFrame.Buffer buffers = new DesktopFrame.Buffer(w, h, stride, src.asReadOnlyBuffer().order(src.order()), rgba);
        int[] picture = new int[w * h], displayed = new int[w * h];
        Bitmap dest = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
        dest.setHasAlpha(false);
        Canvas canvas = new Canvas(dest);
        Paint paint = new Paint();
        RectF bounds = new RectF(0, 0, w, h);
        // 360 x 183 leaves one final row after a 182-row batch. Also split a padded subrectangle.
        int[][] areas = {{0, 0, w, h}, {0, 8, w, 183}, {5, 7, 345, 223},
                {0, 0, 18, 11}, {1, 1, 47, 29}, {325, 199, 35, 41},
                {308, 196, 33, 39}, {14, 40, 2, 2}, {0, 220, 360, 20}, {4, 4, 160, 165},
                {100, 190, 22, 40}, {359, 0, 1, 1}, {0, 239, 1, 1}, {31, 60, 73, 10},
                {0, 10, 3, 18}, {5, 10, 4, 18}, {9, 10, 3, 18}, {342, 230, 17, 8},
                {60, 65, 28, 16}, {212, 65, 28, 16}, {212, 65, 28, 16}};
        Random rng = new Random(21);
        for (int round = 0; round < 300; ++round) {
            int[] r = areas[round / 5 % areas.length].clone();
            // Move a caret within a patch, across its edge, and out to another corner.
            if (r[1] == 10) r[0] += 7 * (round % 5);
            if (r[1] == 230) r[1] -= 6 * (round % 5);
            // Both axes move, then another patch of the same size starts elsewhere.
            if (r[1] == 65 && (round & 1) != 0) {
                r[0] += 8;
                r[1] += 5;
            }
            for (int y = r[1]; y < r[1] + r[3]; ++y) {
                for (int x = r[0]; x < r[0] + r[2]; ++x) {
                    int raw = rng.nextInt();
                    int color = raw | 0xff000000;
                    picture[y * w + x] = color;
                    int value = rgba ? Integer.reverseBytes(Integer.rotateLeft(color, 8)) : raw;
                    src.putInt(4 * (y * stride + x), value);
                }
            }
            DesktopFrame frame = buffers.copy(r[0], r[1], r[2], r[3]);
            require(frame.getWidth() == w && frame.getHeight() == h);
            require(frame.getPixel(r[0], r[1]) == picture[r[1] * w + r[0]]);
            dest.eraseColor(0xffff3300);
            frame.draw(canvas, bounds, paint);
            dest.getPixels(displayed, 0, w, 0, 0, w, h);
            if (!Arrays.equals(displayed, picture)) throw new AssertionError("Residual pixels round " + round);
        }
        require(buffers.copy(-1, 0, 10, 10) == null);
        require(buffers.copy(0, 0, w + 1, h) == null);
        System.out.println("DesktopFrame: 300 partial, overlapping and full updates passed");
    }

    private static void checkWindow() throws InterruptedException {
        final int w = 1280, h = 800, stride = w + 7;
        ByteBuffer src = ByteBuffer.allocateDirect(4 * stride * h).order(ByteOrder.LITTLE_ENDIAN);
        DesktopFrame.Buffer buffers = new DesktopFrame.Buffer(w, h, stride, src);
        Bitmap bitmap = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
        Canvas canvas = new Canvas(bitmap);
        Paint paint = new Paint(Paint.FILTER_BITMAP_FLAG);
        RectF dst = new RectF(0, 0, w, h);
        int[] expected = new int[w * h], actual = new int[w * h];
        // A full background, a stationary window, the caret alone, another
        // window of the same size touching two edges, then an unrelated update.
        int[][] actions = {{0, 0, w, h, 1}, {73, 59, 640, 480, 9}, {90, 72, 2, 24, 14},
                {640, 320, 640, 480, 7}, {630, 300, 17, 27, 1}, {0, 0, w, h, 1}};
        int step = 0;
        for (int[] a : actions) {
            for (int n = 0; n < a[4]; ++n) {
                int raw = 0x00ffffff & ++step * 0x6db615;
                for (int y = a[1]; y < a[1] + a[3]; ++y) {
                    for (int x = a[0]; x < a[0] + a[2]; ++x) {
                        src.putInt(4 * (y * stride + x), raw);
                        expected[y * w + x] = raw | 0xff000000;
                    }
                }
                DesktopFrame frame = buffers.copy(a[0], a[1], a[2], a[3]);
                require(frame.getPixel(a[0], a[1]) == (raw | 0xff000000));
                bitmap.eraseColor(0xff0088ff);
                frame.draw(canvas, dst, paint);
                bitmap.getPixels(actual, 0, w, 0, 0, w, h);
                if (!Arrays.equals(actual, expected))
                    throw new AssertionError("Stale window pixels at step " + step);
            }
        }
        System.out.println("DesktopFrame: " + step + " stationary window, caret and restore checks passed");
    }

    private static Thread startWriter(FutureTask<DesktopFrame> pending) {
        Thread writer = new Thread(pending);
        writer.setDaemon(true);
        writer.start();
        return writer;
    }

    private static void expectBlocked(FutureTask<DesktopFrame> pending) {
        Thread writer = startWriter(pending);
        long limit = System.nanoTime() + TimeUnit.SECONDS.toNanos(3);
        while (writer.getState() != Thread.State.WAITING && !pending.isDone() && System.nanoTime() < limit)
            Thread.yield();
        require(writer.getState() == Thread.State.WAITING);
    }

    private static void checkDraws() throws Exception {
        final int w = 96, h = 64;
        ByteBuffer src = ByteBuffer.allocateDirect(w * h * 4).order(ByteOrder.LITTLE_ENDIAN);
        DesktopFrame.Buffer buffers = new DesktopFrame.Buffer(w, h, w, src);
        DesktopFrame first = buffers.copy(0, 0, w, h);
        DesktopFrame pinned = first.acquire(), secondView = first.acquire();
        DesktopFrame next = buffers.copy(10, 12, 6, 8);
        DesktopFrame latest = first.acquire();
        require(latest == next);
        latest.release();

        // A detail upload does not write the old base, even if two views hold it.
        FutureTask<DesktopFrame> detail = new FutureTask<>(() -> buffers.copy(10, 12, 6, 8));
        startWriter(detail);
        require(detail.get(3, TimeUnit.SECONDS) != null);

        // A full upload must wait for both views to release its target.
        FutureTask<DesktopFrame> pending = new FutureTask<>(() -> buffers.copy(0, 0, w, h));
        expectBlocked(pending);
        pinned.release();
        require(!pending.isDone());
        secondView.release();
        DesktopFrame complete = pending.get(3, TimeUnit.SECONDS);
        DesktopFrame acquired = first.acquire();
        require(acquired == complete);
        acquired.release();

        // Each patch bitmap has its own lifetime. A third update reuses the first.
        buffers.copy(10, 12, 6, 8);
        DesktopFrame one = buffers.copy(10, 12, 6, 8).acquire();
        DesktopFrame two = buffers.copy(10, 12, 6, 8).acquire();
        FutureTask<DesktopFrame> third = new FutureTask<>(() -> buffers.copy(10, 12, 6, 8));
        expectBlocked(third);
        one.release();
        require(third.get(3, TimeUnit.SECONDS) != null);
        // Retiring the patch writes a different base and does not touch the held detail.
        FutureTask<DesktopFrame> full = new FutureTask<>(() -> buffers.copy(0, 0, w, h));
        startWriter(full);
        require(full.get(3, TimeUnit.SECONDS) != null);
        two.release();

        // X may be zero. The desktop must still be opaque when enlarged or reduced.
        int[] data = new int[w * h];
        Arrays.fill(data, 0x00141414);
        src.asIntBuffer().put(data);
        buffers.copy(0, 0, w, h);
        buffers.copy(6, 12, 22, 18);
        for (int y = 12; y < 30; ++y) Arrays.fill(data, y * w + 6, y * w + 28, 0x00dd9c49);
        src.asIntBuffer().put(data);
        DesktopFrame patch = buffers.copy(6, 12, 22, 18);
        Bitmap reference = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
        reference.setHasAlpha(false);
        for (int i = 0; i < data.length; i++) data[i] |= 0xff000000;
        reference.setPixels(data, 0, w, 0, 0, w, h);
        Paint paint = new Paint(Paint.FILTER_BITMAP_FLAG);
        for (float scale : new float[]{0.75f, 1.5f, 2.0f}) {
            int width = (int) (w * scale), height = (int) (h * scale);
            Bitmap a = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);
            Bitmap b = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);
            RectF to = new RectF(0, 0, width, height);
            new Canvas(a).drawBitmap(reference, null, to, paint);
            patch.draw(new Canvas(b), to, paint);
            if (!a.sameAs(b)) throw new AssertionError("Filtered detail mismatch at " + scale);
        }
        System.out.println("DesktopFrame: stale views, held buffers and filtered scaling passed");
    }

    private static void check() throws Exception {
        require(FramePixels.AVAILABLE);
        Random random = new Random(201);
        int stride = 137, width = 129, height = 88;
        ByteBuffer storage = ByteBuffer.allocateDirect(4096 + stride * height * 4);
        storage.position(4096);
        ByteBuffer source = storage.slice().asReadOnlyBuffer().order(ByteOrder.LITTLE_ENDIAN);
        int[] pixels = new int[stride * height];
        int[] expected = new int[width * height];
        int[] actual = new int[expected.length];
        Bitmap bitmap = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);
        Bitmap standard = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);
        bitmap.setHasAlpha(false);
        standard.setHasAlpha(false);
        for (int n = 0; n < 512; ++n) {
            for (int i = 0; i < pixels.length; ++i) pixels[i] = random.nextInt();
            storage.slice().order(ByteOrder.LITTLE_ENDIAN).asIntBuffer().put(pixels);
            int w = n == 0 ? width : 1 + random.nextInt(width);
            int h = n == 0 ? height : 1 + random.nextInt(height);
            int x = random.nextInt(width - w + 1), y = random.nextInt(height - h + 1);
            for (int i = 0; i < pixels.length; ++i) pixels[i] |= 0xff000000;
            standard.setPixels(pixels, y * stride + x, stride, x, y, w, h);
            int generation = bitmap.getGenerationId();
            require(FramePixels.transfer(bitmap, source, stride, x, y, w, h));
            require(generation != bitmap.getGenerationId());
            bitmap.getPixels(actual, 0, width, 0, 0, width, height);
            standard.getPixels(expected, 0, width, 0, 0, width, height);
            if (!Arrays.equals(actual, expected)) {
                int i = 0;
                while (actual[i] == expected[i]) ++i;
                throw new AssertionError("Round " + n + " pixel " + i + " source "
                        + Integer.toHexString(pixels[i / width * stride + i % width]) + " expected "
                        + Integer.toHexString(expected[i]) + " actual " + Integer.toHexString(actual[i]));
            }
        }
        require(!FramePixels.transfer(bitmap, source, stride, 1, 0, width, 1));
        require(!FramePixels.transfer(bitmap, source, stride, 0, -1, 1, 1));
        require(!FramePixels.transfer(bitmap, source, 1, 0, 0, 2, 1));
        require(!FramePixels.transfer(bitmap, source, stride, 0, 0, 0, 1));
        require(!FramePixels.transfer(bitmap, ByteBuffer.allocateDirect(3), stride, 0, 0, 1, 1));
        require(!FramePixels.transfer(bitmap, ByteBuffer.allocate(64), 1, 0, 0, 1, 1));
        require(!FramePixels.transfer(bitmap, source, Integer.MAX_VALUE, 0, 1, 1, 1));
        require(!FramePixels.transfer(bitmap, source, stride, Integer.MAX_VALUE, 0, 1, 1));
        bitmap.recycle();
        standard.recycle();
        checkUpdates(384, false, true);
        checkUpdates(384, false, false);  // Heap source forces the BGRX Java fallback.
        checkUpdates(360, true, true);    // Packed host RGBA including the full-frame copy.
        checkUpdates(384, true, true);    // Row padding must never be drawn.
        checkWindow();
        checkDraws();
        System.out.println("FramePixels: 512 bitmap comparisons passed, invalid ranges rejected");
    }
}
