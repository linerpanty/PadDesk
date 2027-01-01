package com.pocketnt.app;

import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Rect;
import android.graphics.RectF;

import java.nio.ByteBuffer;
import java.nio.IntBuffer;
import java.util.ArrayList;

/** A desktop picture with an optional independently updating region. */
final class DesktopFrame {
    // One store per mapped display. Views retain only the latest picture and pending
    // draws, never the mapped file or the reader's staging and back buffers.
    private static final class Display {
        final ArrayList<DesktopFrame> drawn = new ArrayList<>(2);
        DesktopFrame latest;
    }

    private final Display display;
    private final Bitmap base, detail;
    private final Rect area;
    // For a frame that a Surface shows (Link.surface): nothing is drawn here, only its size and pixels are known.
    private final ByteBuffer pixels;
    private final int width, height, stride;

    private DesktopFrame(Display display, Bitmap base, Bitmap detail, Rect area) {
        this.display = display;
        this.base = base;
        this.detail = detail;
        this.area = area;
        pixels = null;
        width = height = stride = 0;
    }

    private DesktopFrame(int width, int height, int stride, ByteBuffer pixels) {
        display = null;
        base = detail = null;
        area = null;
        this.width = width;
        this.height = height;
        this.stride = stride;
        this.pixels = pixels;
    }

    /** The frame as the shared memory has it, little-endian BGRX: a Surface shows it, not a view. */
    static DesktopFrame onSurface(int width, int height, int stride, ByteBuffer pixels) {
        return new DesktopFrame(width, height, stride, pixels);
    }

    boolean onSurface() {
        return base == null;
    }

    // The view may have picked up an old frame just before the reader swapped
    // the buffers. Always pin the latest pair for this display before drawing.
    DesktopFrame acquire() {
        if (base == null) return this;
        synchronized (display) {
            display.drawn.add(display.latest);
            return display.latest;
        }
    }

    void release() {
        if (base == null) return;
        synchronized (display) {
            display.drawn.remove(this);
            display.notifyAll();
        }
    }

    int getWidth() { return base != null ? base.getWidth() : width; }
    int getHeight() { return base != null ? base.getHeight() : height; }

    int getPixel(int x, int y) {
        if (base == null) return pixels.getInt(4 * (y * stride + x)) | 0xff000000;  // BGRX read as an int is XRGB
        if (detail != null && area.contains(x, y)) return detail.getPixel(x - area.left, y - area.top);
        return base.getPixel(x, y);
    }

    void draw(Canvas canvas, RectF to, Paint paint) {
        if (base == null) return;
        canvas.drawBitmap(base, null, to, paint);
        if (detail == null) return;
        int save = canvas.save();
        canvas.translate(to.left, to.top);
        canvas.scale(to.width() / getWidth(), to.height() / getHeight());
        // Leave an unchanged texel outside the clip for bilinear filtering.
        canvas.clipRect(area.left == 0 ? 0 : area.left + 1, area.top == 0 ? 0 : area.top + 1,
                area.right == getWidth() ? area.right : area.right - 1,
                area.bottom == getHeight() ? area.bottom : area.bottom - 1);
        canvas.drawBitmap(detail, null, area, paint);
        canvas.restoreToCount(save);
    }

    private static Bitmap blank(int w, int h) {
        Bitmap b = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
        b.setHasAlpha(false);
        return b;
    }

    /** The link reader is the only writer. It never modifies the front or a pending draw. */
    static final class Buffer {
        private final Display display = new Display();
        private final ByteBuffer source;
        private final int stride;
        private final boolean rgba;
        private final Rect last = new Rect();
        private final FramePatch.History history = new FramePatch.History();
        private Bitmap back, smallBack;
        private FramePatch patch;
        private ByteBuffer crop;
        private IntBuffer rows;
        private int[] scratch = new int[0];

        Buffer(int width, int height, int stride, ByteBuffer source) {
            this(width, height, stride, source, false);
        }

        Buffer(int width, int height, int stride, ByteBuffer source, boolean rgba) {
            this.rgba = rgba;
            this.source = source;
            this.stride = stride;
            back = blank(width, height);
            display.latest = new DesktopFrame(display, blank(width, height), null, null);
        }

        private boolean inUse(Bitmap target) {
            for (DesktopFrame shown : display.drawn) {
                if (shown.base == target || shown.detail == target) return true;
            }
            return false;
        }

        // A pending draw of an old base need not stall a detail upload, or vice versa.
        private void awaitWritable(Bitmap target) throws InterruptedException {
            synchronized (display) {
                while (inUse(target)) display.wait();
            }
        }

        private DesktopFrame publish(Bitmap base, Bitmap detail, Rect area) {
            synchronized (display) {
                return display.latest = new DesktopFrame(display, base, detail, area);
            }
        }

        DesktopFrame copy(int x, int y, int w, int h) throws InterruptedException {
            int width = back.getWidth(), height = back.getHeight();
            if (x < 0 || y < 0 || w <= 0 || h <= 0 || w > width - x || h > height - y) return null;
            DesktopFrame current;
            synchronized (display) {
                current = display.latest;
            }
            // No view can acquire a back buffer until publish(). Copy outside the
            // lock so the UI and other displays never wait for pixel conversion.
            // Android uploads the whole bitmap to the GPU after even one pixel changes.
            // Keep a stable background for repeated, localized updates (e.g. a caret or graph).
            if (!rgba && FramePixels.AVAILABLE && source.isDirect()) {
                boolean repeated = history.repeated(x, y, x + w, y + h);
                if (current.area == null)
                    patch = FramePatch.start(width, height, last.left, last.top, last.right, last.bottom,
                            x, y, x + w, y + h, repeated);
            }
            if (patch != null && patch.covers(width, height, x, y, x + w, y + h) && !patch.retire(w, h)) {
                Rect area = current.area;
                if (area == null) {
                    area = new Rect(patch.left, patch.top, patch.right, patch.bottom);
                    ByteBuffer view = source.duplicate();
                    view.position(4 * (area.top * stride + area.left));
                    crop = view.slice();
                }
                boolean reuse = current.detail != null && smallBack != null;
                if (smallBack == null || smallBack.getWidth() != area.width() || smallBack.getHeight() != area.height()) {
                    smallBack = blank(area.width(), area.height());
                    reuse = false;
                } else awaitWritable(smallBack);
                patch.planUpload(reuse, x, y, x + w, y + h);
                if (FramePixels.transfer(smallBack, crop, stride, patch.uploadX, patch.uploadY,
                        patch.uploadWidth, patch.uploadHeight)) {
                    // All changes since the last base swap must be restored together.
                    last.union(x, y, x + w, y + h);
                    Bitmap ready = smallBack;
                    smallBack = current.detail;
                    return publish(current.base, ready, area);
                }
            }
            // Readers and the render thread may still hold this bitmap. Release
            // our reference only, without recycling another view's pending draw.
            if (patch != null && patch.large) smallBack = null;
            patch = null;
            crop = null;
            awaitWritable(back);

            // Restore only the previous damage not covered by this update. On leaving
            // the detail path, the back buffer for the next swap also lacks that detail.
            if (!last.isEmpty() && (x > last.left || y > last.top || x + w < last.right || y + h < last.bottom)) {
                Canvas rest = new Canvas(back);
                rest.clipRect(last);
                rest.clipOutRect(x, y, x + w, y + h);
                if (current.detail == null) rest.drawBitmap(current.base, 0, 0, null);
                else rest.drawBitmap(current.detail, null, current.area, null);
            }
            if (rgba && w == width && h == height && stride == width && back.getRowBytes() == width * 4) {
                back.copyPixelsFromBuffer(source.duplicate());
            } else if (rgba || !FramePixels.AVAILABLE || !FramePixels.transfer(back, source, stride, x, y, w, h)) {
                if (rows == null) rows = source.asIntBuffer();
                int batch = FrameRows.rowsPerBatch(w);
                for (int offset = 0; offset < h; offset += batch) {
                    int count = Math.min(batch, h - offset);
                    scratch = FrameRows.copy(rows, stride, x, y + offset, w, count, scratch);
                    if (rgba) FrameRows.swapRedBlue(scratch, w * count);
                    else FrameRows.makeOpaque(scratch, w * count);
                    back.setPixels(scratch, 0, w, x, y + offset, w, count);
                }
            }
            if (current.detail == null) last.set(x, y, x + w, y + h);
            else last.union(x, y, x + w, y + h);
            Bitmap ready = back;
            back = current.base;
            return publish(ready, null, null);
        }
    }
}
