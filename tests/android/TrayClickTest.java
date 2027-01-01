package com.pocketnt.app;

public final class TrayClickTest {
    public static void main(String[] args) {
        TrayClick tap = new TrayClick();
        assert tap.consume("volume 0 0", 1) == null;
        for (String panel : new String[]{"volume", "battery", "network"}) {
            tap.buttons(0, 1, 22, 35, 10);
            assert tap.consume(panel + " 22 35", 11) == null;
            tap.buttons(1, 0, 22, 36, 20);
            assert panel.equals(tap.consume(panel + " 22 36", 24));
            assert tap.consume(panel + " 22 36", 25) == null;
        }
        for (String invalid : new String[]{"other 1 2", "volume 2 2", "network 1 1", "battery 1 2 "}) {
            tap.buttons(1, 0, 1, 2, 10);
            assert tap.consume(invalid, 20) == null;
        }
        tap.buttons(2, 0, 1, 2, 10);
        assert tap.consume("battery 1 2", 11) == null;
        tap.buttons(1, 0, 1, 2, 10);
        assert tap.consume("battery 1 2", 900) == null;
        tap.buttons(1, 0, 1, 2, 1000);
        tap.clear();
        assert tap.consume("network 1 2", 1001) == null;
    }
}
