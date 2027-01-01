package com.pocketnt.app;

/** A guest can request a panel, but it cannot supply an Android intent or change a setting.
 * Match the request to a recent primary button release from the Android desktop view, once. */
final class TrayClick {
    private long released = -1;
    private int x, y;

    void buttons(int previous, int next, int x, int y, long now) {
        if (previous == next) return;
        released = previous == 1 && next == 0 ? now : -1;
        this.x = x;
        this.y = y;
    }

    void clear() {
        released = -1;
    }

    String consume(String request, long now) {
        if (released < 0 || now < released || now - released > 750) return null;
        clear();
        for (String verb : new String[]{"network", "volume", "battery"})
            if (request.equals(verb + " " + x + " " + y)) return verb;
        return null;
    }
}
