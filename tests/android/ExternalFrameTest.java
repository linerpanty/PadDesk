package com.pocketnt.app;

/** The IME and cursor must follow the same bitmap after a resize, a rotation or a change of fill mode. */
public final class ExternalFrameTest {
    private static void near(float actual, float expected) {
        assert Math.abs(actual - expected) < 0.001f : actual + " != " + expected;
    }

    public static void main(String[] args) {
        ExternalFrame frame = new ExternalFrame();
        // Filling a taller display moves the top of this composition down 100 pixels.
        assert !frame.set(1920, 1080, 1920, 1200, true);
        near(frame.composingX(1000, 300), 1000);
        near(frame.y(900), 1000);
        near(frame.y(927), 1030);
        near(frame.scaleY * 27, 30);
        near(frame.scaleX * 300, 300);

        // Filling a wider display changes the horizontal coordinates and horizontal text size.
        assert !frame.set(1920, 1080, 2560, 1080, true);
        near(frame.composingX(900, 100), 1200);
        near(frame.y(900), 900);
        near(frame.scaleX * 120, 160);
        near(frame.composingX(1910, 200), 2360);
        near(frame.composingX(100, 3000), 0);

        // Keep the old destination and 1:1 filtering when letterboxed.
        assert frame.set(1920, 1080, 1920, 1200, false);
        near(frame.composingX(900, 100), 900);
        near(frame.y(900), 960);
        assert frame.set(1920, 1080, 1924, 1084, false);
        near(frame.x(900), 900);
        near(frame.y(900), 901);
        assert frame.set(1920, 1080, 1920, 1080, true);
        near(frame.x(900), 900);
        near(frame.y(900), 900);

        // Rotate to portrait and fit into a wide monitor, including both pillarbox offsets.
        assert !frame.set(1410, 2256, 1920, 1080, false);
        near(frame.x(0), 622.5f);
        near(frame.x(705), 960);
        near(frame.y(1128), 540);
        near(frame.composingX(1410, 100), 1197.5f);
        near(frame.composingX(-10, 20), 622.5f);
    }
}
