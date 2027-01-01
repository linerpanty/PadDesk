package com.pocketnt.app;

public final class ImeHistoryTest {
    public static void main(String[] args) {
        ImeHistory history = new ImeHistory();
        history.append("example.");
        assert "example.".equals(history.reopen(0, 8));
        history.append("example.com");
        assert history.reopen(0, 8) == null;
        history.clear();

        history.append("変換 日本語");
        assert history.reopen(0, 6) == null;
        assert "日本語".equals(history.reopen(6, 3));
        history.append("日本語入力");
        assert "入力".equals(history.reopen(6, 8));
        history.clear();
        assert history.reopen(3, 6) == null; // another window or tap

        history.append("A😀");
        assert history.reopen(2, 3) == null;
        assert history.remove(2) == 1;
        assert "A".equals(history.reopen(0, 1));
        history.append("B𠮷");
        history.backspace();
        assert "B".equals(history.reopen(0, 1));
        assert history.remove(2) == 2;

        history.append("𠮷" + "あ".repeat(399));
        assert history.reopen(1, 401) == null;
        assert history.reopen(399, 400) == null;
        assert "あ".equals(history.reopen(400, 401));
        assert history.reopen(-1, 400) == null;
        for (int i = 0; i < 10000; i++) history.append("い");
        assert history.reopen(0, 10400) == null;
        assert "いい".equals(history.reopen(10398, 10400));
    }
}
