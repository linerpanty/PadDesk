package com.pocketnt.app;

/** Bounds of a small texture that can be updated without changing the desktop bitmap. */
final class FramePatch {
    private static final int GUARD = 2; // One unchanged pixel for the clip and one for filtering.
    private static final int TRAVEL = 32;
    private static final int REPEATS = 4;
    private static final int WINDOW_LIMIT = 1024 * 1024; // At most two additional 4 MiB bitmaps.
    final int left, top, right, bottom;
    final boolean large;
    private int tinyUpdates;

    // Only the reader uses this plan. Keep it with the patch so a new patch
    // never inherits damage from another location of the same size.
    private int previousL, previousT, previousR, previousB;
    int uploadX, uploadY, uploadWidth, uploadHeight;

    private FramePatch(int left, int top, int right, int bottom, boolean large) {
        this.left = left;
        this.top = top;
        this.right = right;
        this.bottom = bottom;
        this.large = large;
    }

    /** Record raw damage separately from the union needed to restore the spare base. */
    static final class History {
        private int x, y, right, bottom, repeats;

        boolean repeated(int l, int t, int r, int b) {
            if (l == x && t == y && r == right && b == bottom) {
                if (repeats < REPEATS) ++repeats;
            } else {
                x = l;
                y = t;
                right = r;
                bottom = b;
                repeats = 1;
            }
            return repeats >= REPEATS;
        }
    }

    // The first patch includes the previous update too. The spare desktop buffer
    // does not have those pixels yet and will need them when the patch retires.
    static FramePatch start(int width, int height, int prevL, int prevT, int prevR, int prevB,
                            int x, int y, int right, int bottom) {
        return start(width, height, prevL, prevT, prevR, prevB, x, y, right, bottom, false);
    }

    static FramePatch start(int width, int height, int prevL, int prevT, int prevR, int prevB,
                            int x, int y, int right, int bottom, boolean repeated) {
        if (prevL >= prevR || prevT >= prevB) return null;
        int dx = Math.max(Math.abs(x - prevL), Math.abs(right - prevR));
        int dy = Math.max(Math.abs(y - prevT), Math.abs(bottom - prevB));
        if (dx > TRAVEL || dy > TRAVEL) return null;

        // Keep the fixed-size case tight. Reserve room only on axes that moved.
        int padX = GUARD + (dx == 0 ? 0 : TRAVEL);
        int padY = GUARD + (dy == 0 ? 0 : TRAVEL);
        int l = Math.max(0, Math.min(prevL, x) - padX);
        int t = Math.max(0, Math.min(prevT, y) - padY);
        int r = Math.min(width, Math.max(prevR, right) + padX);
        int b = Math.min(height, Math.max(prevB, bottom) + padY);
        long limit = Math.min(256 * 1024, (long) width * height / 8);
        // Retain the previous fixed-rectangle cutoff, which excludes filtering guards.
        long pixels = dx == 0 && dy == 0 ? (long) (right - x) * (bottom - y) : (long) (r - l) * (b - t);
        boolean large = pixels > limit;
        // A stationary app or game window can update at display speed. Wait for
        // repeated damage at exactly the same bounds before allocating its pair.
        if (large && (!repeated || dx != 0 || dy != 0
                || (long) (r - l) * (b - t) > Math.min(WINDOW_LIMIT, (long) width * height / 3))) return null;
        return new FramePatch(l, t, r, b, large);
    }

    boolean covers(int width, int height, int x, int y, int r, int b) {
        return (left == 0 || x >= left + GUARD) && (top == 0 || y >= top + GUARD)
                && (right == width || r <= right - GUARD) && (bottom == height || b <= bottom - GUARD);
    }

    // A paused video with only a caret blinking should not upload the whole
    // window forever. Allow occasional small updates such as a status label.
    boolean retire(int w, int h) {
        if (!large) return false;
        if ((long) w * h * 8 <= (long) (right - left) * (bottom - top)) return ++tinyUpdates >= 8;
        tinyUpdates = 0;
        return false;
    }

    // Prime both textures with the full crop, including the filtering border.
    // After that, the spare is just one update behind the front. Catch up with
    // both changes in a single transfer, relative to the cropped source.
    void planUpload(boolean reuse, int x, int y, int r, int b) {
        uploadX = reuse ? Math.min(previousL, x) - left : 0;
        uploadY = reuse ? Math.min(previousT, y) - top : 0;
        uploadWidth = (reuse ? Math.max(previousR, r) : right) - left - uploadX;
        uploadHeight = (reuse ? Math.max(previousB, b) : bottom) - top - uploadY;
        previousL = x;
        previousT = y;
        previousR = r;
        previousB = b;
    }
}
