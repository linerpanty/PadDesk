package com.pocketnt.app;

/** Display settings and geometry shared by the desktop, its settings preview and a connected monitor. */
final class DisplayProfile {
    static final int AUTO = -1;
    static final String EXTERNAL = "external ";
    static final int[][] SHAPES = {{0, 0}, {16, 9}, {16, 10}, {4, 3}};
    private static final int MIN_W = 320, MIN_H = 240;
    private static final int MAX_DIM = 3840;  // win32k/host.hpp: kScreenMost

    private DisplayProfile() {}

    static String key(boolean external, boolean portrait) {
        if (external) return EXTERNAL;
        return portrait ? "portrait " : "landscape ";
    }

    interface Preferences {
        int getInt(String key, int fallback);
    }

    // Settings from before profiles existed are shared until overridden for this screen.
    static int value(Preferences prefs, String profile, String key, int fallback) {
        return prefs.getInt(profile + key, prefs.getInt(key, fallback));
    }

    static boolean tablet(int smallestWidthDp) {
        return smallestWidthDp >= 600;
    }

    static int defaultResolution(int smallestWidthDp, int width, int height,
                                 boolean external, boolean multiWindow, boolean software) {
        // Keep lower-resolution panels sharp and avoid downsampling the CPU renderer twice.
        if (!tablet(smallestWidthDp) || external || multiWindow || software) return 100;
        return (long) width * height >= 2560L * 1440 ? 75 : 100;
    }

    /** A desired touch target, converted from Android pixels to the fitted Windows desktop. */
    static int touchPixels(int target, int panelW, int panelH, int desktopW, int desktopH) {
        if (target <= 0 || panelW <= 0 || panelH <= 0 || desktopW <= 0 || desktopH <= 0) return 0;
        double ratio = Math.max((double) desktopW / panelW, (double) desktopH / panelH);
        return (int) Math.min(256, Math.ceil(target * ratio));
    }

    /** Keep a useful minimum height for non-resizable dialogs, then fit the frame above the IME. */
    static int typingArea(int height, int covered, int minimum) {
        if (height <= 0) return 0;
        int available = Math.max(1, height - Math.max(0, covered));
        return Math.min(height, Math.max(available, minimum));
    }

    static int resolution(int percent, int automatic) {
        if (percent == AUTO) return automatic;
        switch (percent) {
            case 0: case 25: case 35: case 50: case 75: case 100: return percent;
            default: return 100;
        }
    }

    static int monitorDpi(int width, boolean software) {
        if (software) return 96;
        if (width >= 3200) return 192;
        return width >= 2400 ? 120 : 96;
    }

    static int width(int w) {
        return Math.max(MIN_W, Math.min(MAX_DIM, w));
    }

    static int height(int h) {
        return Math.max(MIN_H, Math.min(MAX_DIM, h));
    }

    /** Keep the physical size of text when fewer pixels are drawn, unless the user picked a scale. */
    static int dpi(int scalePercent, int base, int resolution, int w, int h, int customW, int customH) {
        float dpi;
        if (scalePercent > 0) dpi = 96f * scalePercent / 100f;
        else if (resolution > 0) dpi = base * resolution / 100f;
        else dpi = base * Math.min(1f, Math.min(width(customW) / (float) Math.max(1, w),
                height(customH) / (float) Math.max(1, h)));
        return Math.max(96, Math.min(480, Math.round(dpi)));
    }

    static int[] scaledSize(int w, int h, int percent, float downsample, int shape, int typingHeight) {
        return scaledSize(w, h, percent, downsample, shape, typingHeight, 2);
    }

    static boolean opposite(int w, int h, int orientation) {
        return orientation == 1 && w > h || orientation == 0 && h > w;
    }

    /** Android can leave a tablet activity in its current orientation. Fit a fixed Windows
     * orientation inside that space. A monitor (2) always follows its own shape. */
    static int[] scaledSize(int w, int h, int percent, float downsample, int shape, int typingHeight, int orientation) {
        if (w <= 0 || h <= 0) return new int[] {0, 0};
        if (shape < 0 || shape >= SHAPES.length) shape = 0;
        // Fit before imposing the pixel limits. Clamping the axes independently can even
        // turn a small portrait window into a landscape one when the user selects 25%.
        int across = w, down = typingHeight > 0 ? typingHeight : h;
        double scale = percent / (100.0 * downsample);
        boolean swapped = opposite(w, h, orientation);
        if (shape != 0 || swapped) {
            boolean portrait = orientation == 1 || (orientation != 0 && h > w);
            across = shape == 0 ? h : SHAPES[shape][portrait ? 1 : 0];
            down = shape == 0 ? w : SHAPES[shape][portrait ? 0 : 1];
            scale *= Math.min((double) w / across, (double) h / down);
        }
        double minimum = Math.max((double) MIN_W / across, (double) MIN_H / down);
        double maximum = (double) MAX_DIM / Math.max(across, down);
        scale = Math.min(maximum, Math.max(minimum, scale));
        // Very thin windows can make the two bounds incompatible.
        return new int[] {width((int) Math.round(across * scale)), height((int) Math.round(down * scale))};
    }
}
