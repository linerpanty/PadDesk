package com.pocketnt.app;

public final class ImeTextTest {
    public static void main(String[] args) {
        assert ImeText.normalize("").isEmpty();
        assert ImeText.normalize("A\r\nB").equals("A\nB");
        assert ImeText.normalize("A\rB").equals("A\nB");
        assert ImeText.normalize("\r\n").equals("\n");
        assert ImeText.normalize("A\r\n\r\nB\r\n").equals("A\n\nB\n");
        assert ImeText.normalize("甲😀\r\n乙").equals(ImeText.normalize("甲😀\n乙"));
        String plain = "6*7\t😀\n";
        assert ImeText.normalize(plain) == plain;
        assert ImeText.preview("6+7").equals("6+7");
        assert ImeText.preview("\n").isEmpty();
        assert ImeText.preview(ImeText.normalize("6+7\r\n8+9")).equals("6+7");
        assert ImeText.preview("甲😀\n乙").equals("甲😀");
    }
}
