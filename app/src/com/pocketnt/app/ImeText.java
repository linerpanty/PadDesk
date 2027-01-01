package com.pocketnt.app;

final class ImeText {
    private ImeText() {}

    // A composing IME may still cancel or replace the text. Backspace cannot
    // undo an Enter that has already submitted a command in a terminal.
    static String preview(String text) {
        int end = text.indexOf('\n');
        return end < 0 ? text : text.substring(0, end);
    }

    // The guest treats CR as Enter. PanelView already sends Enter for LF.
    // Normalize before comparing preedit text so a commit cannot retype a line break.
    static String normalize(String text) {
        return text.indexOf('\r') < 0 ? text : text.replace("\r\n", "\n").replace('\r', '\n');
    }
}
