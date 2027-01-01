package com.pocketnt.app;

import java.util.Random;

/** Geometry shared by the device upload and the tests here. No Android runtime needed. */
public final class FramePatchTest {
    private static void check(int width, int height) {
        Random rng = new Random(width);
        int accepted = 0;
        for (int i = 0; i < 50000; i++) {
            int w = rng.nextInt(Math.min(width, 640)) + 1;
            int h = rng.nextInt(Math.min(height, 480)) + 1;
            int x = rng.nextInt(width - w + 1), y = rng.nextInt(height - h + 1);
            int l = Math.max(0, Math.min(width - 1, x + rng.nextInt(81) - 40));
            int t = Math.max(0, Math.min(height - 1, y + rng.nextInt(81) - 40));
            int r = Math.min(width, Math.max(l + 1, x + w + rng.nextInt(81) - 40));
            int b = Math.min(height, Math.max(t + 1, y + h + rng.nextInt(81) - 40));
            FramePatch p = FramePatch.start(width, height, l, t, r, b, x, y, x + w, y + h);
            if (p == null) continue;
            ++accepted;
            assert p.left >= 0 && p.top >= 0 && p.right <= width && p.bottom <= height;
            assert p.covers(width, height, x, y, x + w, y + h);
            assert p.covers(width, height, l, t, r, b);
            if (l != x || t != y || r != x + w || b != y + h)
                assert (long) (p.right - p.left) * (p.bottom - p.top) <= Math.min(262144, width * height / 8);
            if (p.left > 0) assert !p.covers(width, height, p.left + 1, y, x + w, y + h);
            if (p.top > 0) assert !p.covers(width, height, x, p.top + 1, x + w, y + h);
            if (p.right < width) assert !p.covers(width, height, x, y, p.right - 1, y + h);
            if (p.bottom < height) assert !p.covers(width, height, x, y, x + w, p.bottom - 1);
            p.planUpload(false, l, t, r, b);
            assert p.uploadX == 0 && p.uploadY == 0;
            assert p.uploadWidth == p.right - p.left && p.uploadHeight == p.bottom - p.top;
            p.planUpload(true, x, y, x + w, y + h);
            assert p.left + p.uploadX == Math.min(l, x) && p.top + p.uploadY == Math.min(t, y);
            assert p.left + p.uploadX + p.uploadWidth == Math.max(r, x + w);
            assert p.top + p.uploadY + p.uploadHeight == Math.max(b, y + h);
        }
        assert accepted > 0;
    }

    private static void repeatedWindow() {
        FramePatch.History history = new FramePatch.History();
        for (int[] wh : new int[][] {{640,480}, {1280,720}}) {
            int r = wh[0] + 20, b = wh[1] + 20;
            for (int i = 1; i <= 6; ++i) {
                boolean eligible = history.repeated(20, 20, r, b);
                assert eligible == (i >= 4);
                FramePatch p = FramePatch.start(2256, 1410, 20, 20, r, b, 20, 20, r, b, eligible);
                assert (p != null) == eligible;
                if (!eligible) continue;
                assert p.large && p.left == 18 && p.top == 18 && p.right == r + 2 && p.bottom == b + 2;
                for (int k = 0; k < 7; ++k) assert !p.retire(3, 19);
                assert !p.retire(wh[0], wh[1]);
                for (int k = 1; k <= 8; ++k) assert p.retire(3, 19) == (k == 8);
            }
            assert !history.repeated(21, 20, r + 1, b);
            assert !history.repeated(20, 20, r, b);
            assert !history.repeated(20, 20, r, b + 1);
            assert FramePatch.start(2256, 1410, 20, 20, r, b, 21, 20, r + 1, b, true) == null;
        }
        // Include the filtering guard in the limit. Equal area on a smaller
        // display or exceeding the extra bitmap budget must use the base.
        assert FramePatch.start(1920, 1200, 0, 0, 1280, 720, 0, 0, 1280, 720, true) == null;
        assert FramePatch.start(3008, 1880, 0, 0, 1022, 1022, 0, 0, 1022, 1022, true) != null;
        assert FramePatch.start(3008, 1880, 0, 0, 1023, 1022, 0, 0, 1023, 1022, true) == null;
        FramePatch small = FramePatch.start(2256, 1410, 0, 0, 240, 160, 0, 0, 240, 160, true);
        assert small != null && !small.large;
        for (int i = 0; i < 100; ++i) assert !small.retire(1, 1);
    }

    public static void main(String[] args) {
        repeatedWindow();
        check(2256, 1410);
        check(1410, 2256);
        check(3008, 1880);
        check(320, 240);
        int width = 2256, height = 1410;
        assert FramePatch.start(width, height, 0, 0, 0, 0, 1, 1, 2, 2) == null;
        assert FramePatch.start(width, height, 0, 0, 240, 160, 1000, 650, 1240, 810) == null;
        assert FramePatch.start(width, height, 0, 0, 512, 512, 0, 0, 512, 512) != null;
        assert FramePatch.start(width, height, 0, 0, 512, 512, 1, 0, 513, 512) == null;
        assert FramePatch.start(width, height, 0, 0, width, height, 0, 0, width, height) == null;
        FramePatch fixed = FramePatch.start(width, height, 10, 10, 250, 170, 10, 10, 250, 170);
        assert fixed != null && fixed.right - fixed.left == 244 && fixed.bottom - fixed.top == 164;
        FramePatch moving = FramePatch.start(width, height, 10, 10, 250, 170, 18, 10, 258, 170);
        assert moving != null;
        for (int x = 0; x <= 50; x++) assert moving.covers(width, height, x, 10, x + 240, 170);
        assert !moving.covers(width, height, 51, 10, 291, 170);

        FramePatch probe = FramePatch.start(width, height, 900, 500, 1140, 660, 908, 500, 1148, 660);
        assert probe != null;
        for (int i = 0; i < 900; i++) {
            int x = (i & 1) == 0 ? 908 : 900;
            probe.planUpload(i >= 2, x, 500, x + 240, 660);
            if (i < 2) {
                assert probe.uploadWidth == 316 && probe.uploadHeight == 164;
            } else {
                assert probe.uploadX == 34 && probe.uploadY == 2;
                assert probe.uploadWidth == 248 && probe.uploadHeight == 160;
            }
        }
        // An old large change must not be uploaded for every subsequent caret blink.
        probe.planUpload(true, 1000, 510, 1002, 528);
        probe.planUpload(true, 1000, 510, 1002, 528);
        assert probe.uploadWidth == 2 && probe.uploadHeight == 18;
    }
}
