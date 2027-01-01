package com.pocketnt.app;

import java.util.Arrays;
import java.util.HashMap;
import java.util.Map;

/** Run on the host JVM with assertions enabled. */
public final class DisplayProfileTest {
    private static void size(int w, int h, int[] actual) {
        assert actual[0] == w && actual[1] == h : Arrays.toString(actual);
    }

    private static void defaults() {
        assert DisplayProfile.defaultResolution(599, 3200, 1800, false, false, false) == 100;
        assert DisplayProfile.defaultResolution(600, 2560, 1440, false, false, false) == 75;
        assert DisplayProfile.defaultResolution(668, 1880, 3008, false, false, false) == 75;
        assert DisplayProfile.defaultResolution(800, 1920, 1200, false, false, false) == 100;
        assert DisplayProfile.defaultResolution(800, 2560, 1600, true, false, false) == 100;
        assert DisplayProfile.defaultResolution(800, 2560, 1600, false, true, false) == 100;
        assert DisplayProfile.defaultResolution(800, 2560, 1600, false, false, true) == 100;
        assert DisplayProfile.touchPixels(135, 3008, 1880, 2256, 1410) == 102;
        assert DisplayProfile.touchPixels(135, 1880, 3008, 1410, 2256) == 102;
        assert DisplayProfile.touchPixels(135, 3008, 1880, 2256, 760) == 102;
        assert DisplayProfile.touchPixels(96, 2560, 1600, 1024, 800) == 48;
        assert DisplayProfile.touchPixels(0, 2560, 1600, 1920, 1200) == 0;
        assert DisplayProfile.touchPixels(144, 0, 100, 1920, 1200) == 0;
        assert DisplayProfile.touchPixels(96, 1, 1, 3840, 2160) == 256;
        assert DisplayProfile.typingArea(1880, 0, 1013) == 1880;
        assert DisplayProfile.typingArea(1880, 1036, 1013) == 1013;
        assert DisplayProfile.typingArea(3008, 1036, 1013) == 1972;
        assert DisplayProfile.typingArea(400, 900, 600) == 400;
        assert DisplayProfile.typingArea(0, 0, 600) == 0;
        assert DisplayProfile.monitorDpi(3840, false) == 192;
        assert DisplayProfile.monitorDpi(3840, true) == 96;
        assert DisplayProfile.monitorDpi(2560, false) == 120;
        assert DisplayProfile.monitorDpi(1920, false) == 96;
    }

    private static void preferences() {
        Map<String, Integer> prefs = new HashMap<>();
        String landscape = DisplayProfile.key(false, false);
        String portrait = DisplayProfile.key(false, true);
        String monitor = DisplayProfile.key(true, false);
        assert monitor.equals(DisplayProfile.key(true, true));
        assert DisplayProfile.value(prefs::getOrDefault, landscape, "res", 75) == 75;
        prefs.put("res", 50);
        prefs.put("landscape res", DisplayProfile.AUTO);
        int auto = DisplayProfile.value(prefs::getOrDefault, landscape, "res", DisplayProfile.AUTO);
        assert DisplayProfile.resolution(auto, 75) == 75;
        assert DisplayProfile.resolution(auto, 100) == 100;
        prefs.put("landscape res", 100);
        prefs.put(monitor + "res", 0);
        prefs.put(monitor + "width", 1920);
        assert DisplayProfile.value(prefs::getOrDefault, landscape, "res", 75) == 100;
        assert DisplayProfile.value(prefs::getOrDefault, portrait, "res", 75) == 50;
        assert DisplayProfile.value(prefs::getOrDefault, DisplayProfile.EXTERNAL, "res", 100) == 0;
        assert DisplayProfile.value(prefs::getOrDefault, DisplayProfile.EXTERNAL, "width", 1280) == 1920;
        assert DisplayProfile.resolution(77, 75) == 100;
        for (int r : new int[]{0, 25, 35, 50, 75, 100}) assert DisplayProfile.resolution(r, 75) == r;
    }

    private static void geometry() {
        size(2256, 1410, DisplayProfile.scaledSize(3008, 1880, 75, 1, 0, 1880));
        size(1410, 2256, DisplayProfile.scaledSize(1880, 3008, 75, 1, 0, 3008));
        size(2256, 705, DisplayProfile.scaledSize(3008, 1880, 75, 1, 0, 940));
        size(2256, 1269, DisplayProfile.scaledSize(3008, 1880, 75, 1, 1, 940));
        size(1269, 2256, DisplayProfile.scaledSize(1880, 3008, 75, 1, 1, 3008));
        size(1504, 940, DisplayProfile.scaledSize(3008, 1880, 100, 2, 2, 1880));
        size(2880, 2160, DisplayProfile.scaledSize(3840, 2160, 100, 1, 3, 2160));
        size(3840, 2025, DisplayProfile.scaledSize(4096, 2160, 100, 1, 99, 2160));
        size(3840, 2160, DisplayProfile.scaledSize(5120, 2880, 100, 1, 0, 2880));
        size(2160, 3840, DisplayProfile.scaledSize(4320, 7680, 100, 1, 1, 7680));
        size(360, 240, DisplayProfile.scaledSize(600, 400, 25, 1, 0, 400));
        size(427, 240, DisplayProfile.scaledSize(1280, 720, 25, 1, 1, 720));
        size(320, 569, DisplayProfile.scaledSize(720, 1152, 25, 1, 1, 1152));
        size(320, 569, DisplayProfile.scaledSize(1504, 1880, 25, 1, 1, 1880));
        // A fixed guest orientation when a tablet OS does not rotate the window.
        size(881, 1410, DisplayProfile.scaledSize(3008, 1880, 75, 1, 0, 1880, 1));
        size(1410, 881, DisplayProfile.scaledSize(1880, 3008, 75, 1, 0, 3008, 0));
        size(2256, 1410, DisplayProfile.scaledSize(3008, 1880, 75, 1, 0, 1880, 2));
        size(900, 1200, DisplayProfile.scaledSize(1600, 1200, 100, 1, 3, 1200, 1));
        size(1600, 900, DisplayProfile.scaledSize(1600, 1600, 100, 1, 1, 1600, 0));
        size(900, 1600, DisplayProfile.scaledSize(1600, 1600, 100, 1, 1, 1600, 1));
        size(320, 512, DisplayProfile.scaledSize(940, 1504, 25, 1, 2, 1504));
        size(3840, 240, DisplayProfile.scaledSize(6000, 1, 100, 1, 0, 1));
        size(0, 0, DisplayProfile.scaledSize(0, 0, 75, 1, 0, 0));
        assert DisplayProfile.width(4096) == 3840 && DisplayProfile.height(4096) == 3840;
        assert DisplayProfile.dpi(0, 192, 75, 3008, 1880, 0, 0) == 144;
        assert DisplayProfile.dpi(0, 192, 0, 3840, 2160, 1920, 1080) == 96;
        assert DisplayProfile.dpi(0, 192, 0, 3840, 2160, 2880, 1620) == 144;
        assert DisplayProfile.dpi(0, 120, 50, 2400, 1080, 0, 0) == 96;
        assert DisplayProfile.dpi(150, 120, 50, 2400, 1080, 0, 0) == 144;
    }

    private static void aspectRatios() {
        for (int[] screen : new int[][]{{3008, 1880}, {1504, 1880}, {720, 1152}, {1280, 720}, {5120, 2880}, {4320, 7680}}) {
            int w = screen[0], h = screen[1];
            for (int shape = 1; shape < DisplayProfile.SHAPES.length; shape++) {
                int x = DisplayProfile.SHAPES[shape][w < h ? 1 : 0];
                int y = DisplayProfile.SHAPES[shape][w < h ? 0 : 1];
                for (int percent : new int[]{25, 35, 50, 75, 100}) {
                    for (float sample : new float[]{1, 1.5f, 2}) {
                        int[] size = DisplayProfile.scaledSize(w, h, percent, sample, shape, h / 2);
                        assert size[0] == DisplayProfile.width(size[0]) && size[1] == DisplayProfile.height(size[1]);
                        assert Math.abs(size[0] * y - size[1] * x) * 2 <= x + y : Arrays.toString(size);
                    }
                }
            }
        }
    }

    public static void main(String[] args) {
        defaults();
        preferences();
        geometry();
        aspectRatios();
    }
}
