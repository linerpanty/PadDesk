package com.pocketnt.app;

/** A short suffix already sent to Windows. Only reopen a region ending at the
 * current caret. A stale range must never turn into Backspaces in another field. */
final class ImeHistory {
    private static final int LIMIT = 400;
    private String tail = "";
    private long caret;

    void clear() {
        caret = 0;
        tail = "";
    }

    void append(String s) {
        caret += s.length();
        tail = s.length() >= LIMIT ? s : tail + s;
        int from = Math.max(0, tail.length() - LIMIT);
        if (from < tail.length() && Character.isLowSurrogate(tail.charAt(from))) from++;
        tail = tail.substring(from);
    }

    void backspace() {
        if (tail.isEmpty()) clear();
        else remove(tail.length() - tail.offsetByCodePoints(tail.length(), -1));
    }

    // Android measures text ranges in UTF-16 units. Windows receives key presses.
    int remove(int units) {
        if (units <= 0) return 0;
        int from = Math.max(0, tail.length() - units);
        if (from > 0 && Character.isLowSurrogate(tail.charAt(from))) from--;
        int keys = tail.codePointCount(from, tail.length()) + Math.max(0, units - tail.length());
        caret = Math.max(0, caret - Math.max(units, tail.length() - from));
        tail = tail.substring(0, from);
        return keys;
    }

    String reopen(int start, int end) {
        if (start < 0 || end < 0 || Math.max(start, end) != caret) return null;
        int length = Math.abs(end - start);
        if (length == 0 || length > tail.length()) return null;
        int from = tail.length() - length;
        if (Character.isLowSurrogate(tail.charAt(from))) return null;
        for (int i = from; i < tail.length(); i++)
            if (Character.isWhitespace(tail.charAt(i))) return null;
        String word = tail.substring(from);
        tail = tail.substring(0, from);
        caret -= length;
        return word;
    }
}
