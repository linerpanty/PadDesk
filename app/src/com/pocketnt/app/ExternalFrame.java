package com.pocketnt.app;

/** The actual destination of one frame on the external screen, including any letterboxing or stretching. */
final class ExternalFrame {
    float left, top, right, bottom;
    float scaleX, scaleY;

    /** Returns true for exact pixel mapping, which needs no filtering. All dimensions are positive. */
    boolean set(int width, int height, int screenWidth, int screenHeight, boolean fill) {
        boolean exact;
        if (fill) {
            left = top = 0;
            right = screenWidth;
            bottom = screenHeight;
            exact = width == screenWidth && height == screenHeight;
        } else {
            float scale = Math.min(screenWidth / (float) width, screenHeight / (float) height);
            float w = width * scale, h = height * scale;
            left = (screenWidth - w) / 2f;
            top = (screenHeight - h) / 2f;
            exact = Math.abs(scale - 1f) < 0.005f;
            if (exact) {
                left = Math.round(left);
                top = Math.round(top);
                w = width;
                h = height;
            }
            right = left + w;
            bottom = top + h;
        }
        scaleX = (right - left) / width;
        scaleY = (bottom - top) / height;
        return exact;
    }

    float x(float x) {
        return left + x * scaleX;
    }

    float y(float y) {
        return top + y * scaleY;
    }

    float composingX(float caret, float textWidth) {
        return Math.max(left, Math.min(x(caret), right - textWidth));
    }
}
