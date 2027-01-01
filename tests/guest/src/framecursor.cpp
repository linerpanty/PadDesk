// The frame of a window shows which way it can be pulled, the caption and the rest of it the arrow, and the client area the class's own.
#define UNICODE
#include <windows.h>
#include <cstdio>
#include <initializer_list>

static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp) { return DefWindowProcW(w, m, wp, lp); }

int main() {
    WNDCLASSW c{};
    c.lpfnWndProc = proc;
    c.lpszClassName = L"framecursor";
    c.hCursor = LoadCursorW(nullptr, IDC_CROSS);
    RegisterClassW(&c);
    HWND top = CreateWindowW(c.lpszClassName, L"frame", WS_OVERLAPPEDWINDOW, 100, 100, 400, 300, nullptr, nullptr, nullptr, nullptr);
    HWND child = CreateWindowW(c.lpszClassName, L"", WS_CHILD | WS_VISIBLE, 0, 0, 100, 100, top, nullptr, nullptr, nullptr);
    const struct { LPCWSTR id; const char* name; } known[] = {{IDC_ARROW, "arrow"}, {IDC_CROSS, "cross"}, {IDC_SIZEWE, "left and right"},
        {IDC_SIZENS, "up and down"}, {IDC_SIZENWSE, "down to the right"}, {IDC_SIZENESW, "up to the right"}, {IDC_WAIT, "wait"}};
    const struct { int hit; const char* name; } at[] = {{HTLEFT, "left"}, {HTRIGHT, "right"}, {HTTOP, "top"}, {HTBOTTOM, "bottom"}, {HTTOPLEFT, "top left"},
        {HTTOPRIGHT, "top right"}, {HTBOTTOMLEFT, "bottom left"}, {HTBOTTOMRIGHT, "bottom right"}, {HTCAPTION, "caption"}, {HTCLOSE, "close"}, {HTCLIENT, "client"}};
    for (HWND w : {top, child})
        for (auto& a : at) {
            SetCursor(LoadCursorW(nullptr, IDC_WAIT));
            SendMessageW(w, WM_SETCURSOR, (WPARAM)w, MAKELPARAM(a.hit, WM_MOUSEMOVE));
            const char* got = "something else";
            for (auto& k : known) if (GetCursor() == LoadCursorW(nullptr, k.id)) got = k.name;
            printf("%s %s: %s\n", w == top ? "window" : "child", a.name, got);
        }
    DestroyWindow(top);
}
