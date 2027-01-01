// Lines whose ends are far outside the bitmap, and SetDIBitsToDevice with no lines or fewer. A line to 2,000,000,000 takes no
// longer than the part of it that is seen, and that part has the same pixels as a short line with the same slope from the same
// start. A count of lines that is 0 or below sets none.
#include <windows.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <initializer_list>

constexpr int kWidth = 256, kHeight = 192;

struct Picture {
    HDC dc;
    HBITMAP bitmap;
    HGDIOBJ old;
    DWORD* bits = nullptr;
    Picture() {
        BITMAPINFO info{};
        info.bmiHeader = {sizeof(BITMAPINFOHEADER), kWidth, -kHeight, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
        dc = CreateCompatibleDC(nullptr);
        bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, reinterpret_cast<void**>(&bits), nullptr, 0);
        old = SelectObject(dc, bitmap);
        clear();
    }
    ~Picture() {
        SelectObject(dc, old);
        DeleteObject(bitmap);
        DeleteDC(dc);
    }
    void clear() { memset(bits, 0xFF, size_t(kWidth) * kHeight * 4); }
    void line(int x0, int y0, int x1, int y1) {
        MoveToEx(dc, x0, y0, nullptr);
        LineTo(dc, x1, y1);
    }
    bool drawn(int x, int y) const { return (bits[y * kWidth + x] & 0xFFFFFF) == 0; }
    int count() const {
        int n = 0;
        for (int y = 0; y < kHeight; ++y)
            for (int x = 0; x < kWidth; ++x) n += drawn(x, y);
        return n;
    }
    int changed() const {
        int n = 0;
        for (int i = 0; i < kWidth * kHeight; ++i) n += (bits[i] & 0xFFFFFF) != 0xFFFFFF;
        return n;
    }
    bool same(const Picture& o) const {
        for (int i = 0; i < kWidth * kHeight; ++i)
            if ((bits[i] ^ o.bits[i]) & 0xFFFFFF) return false;
        return true;
    }
};

static void compare(const char* what, Picture& distant, Picture& close, int x0, int y0, int x1, int y1, int fx0, int fy0, int fx1, int fy1) {
    distant.clear();
    close.clear();
    close.line(x0, y0, x1, y1);
    distant.line(fx0, fy0, fx1, fy1);
    printf("%s: %d pixels, %s\n", what, distant.count(), distant.same(close) ? "the same as the short line" : "NOT the same as the short line");
}

int main() {
    Picture distant, close;
    GdiFlush();

    // (a) There and back, in time.
    LARGE_INTEGER rate, before, after;
    QueryPerformanceFrequency(&rate);
    QueryPerformanceCounter(&before);
    distant.line(10, 10, 2000000000, 1500000000);
    LineTo(distant.dc, 10, 10);
    GdiFlush();
    QueryPerformanceCounter(&after);
    const double seconds = double(after.QuadPart - before.QuadPart) / double(rate.QuadPart);
    printf("a line to 2000000000,1500000000 and back: %s\n", seconds <= 1.0 ? "in time" : "TOO SLOW");
    printf("its start: %s\n", distant.drawn(10, 10) && distant.drawn(11, 11) ? "drawn" : "NOT drawn");

    // (b) The part that is seen. 4 across and 3 down, 1000 times and 250,000,000 times: the same slope from the same start.
    constexpr int k = 250000000;
    compare("from inside", distant, close, 10, 10, 10 + 4 * 1000, 10 + 3 * 1000, 10, 10, 10 + 4 * k, 10 + 3 * k);
    compare("through", distant, close, 10 - 4 * 1000, 10 - 3 * 1000, 10 + 4 * 1000, 10 + 3 * 1000, 10 - 4 * k, 10 - 3 * k, 10 + 4 * k, 10 + 3 * k);
    compare("steep and back", distant, close, 10 + 3 * 1000, 10 - 4 * 1000, 10 - 3 * 1000, 10 + 4 * 1000, 10 + 3 * k, 10 - 4 * k, 10 - 3 * k, 10 + 4 * k);
    distant.clear();
    distant.line(-1073741824, 5, 1073741824, 5);
    printf("level: %d pixels, %s\n", distant.count(), distant.drawn(0, 5) && distant.drawn(kWidth - 1, 5) ? "from side to side" : "NOT from side to side");
    distant.clear();
    distant.line(7, 1073741824, 7, -1073741824);
    printf("upright: %d pixels, %s\n", distant.count(), distant.drawn(7, 0) && distant.drawn(7, kHeight - 1) ? "from top to bottom" : "NOT from top to bottom");

    // (c) No lines, and fewer. gdi32 may make all the lines of a count below 0, as it is not signed there.
    BITMAPINFO info{};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), 8, 8, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    static DWORD red[64];
    for (DWORD& v : red) v = 0xFF0000;
    distant.clear();
    printf("no lines: %d\n", SetDIBitsToDevice(distant.dc, 0, 0, 8, 8, 0, 0, 0, 0, red, &info, DIB_RGB_COLORS));
    printf("after it: %d pixels changed\n", distant.changed());
    const int below = SetDIBitsToDevice(distant.dc, 0, 0, 8, 8, 0, 0, 0, static_cast<UINT>(-5), red, &info, DIB_RGB_COLORS);
    printf("-5 lines: %s\n", below == 0 || below == 8 ? "none or all" : "NEITHER none nor all");
    // The service itself, which is what a program that does without gdi32 calls.
    using Service = int(WINAPI*)(HDC, int, int, DWORD, DWORD, int, int, DWORD, DWORD, const void*, const BITMAPINFO*, DWORD, UINT, UINT, BOOL, HANDLE);
    HMODULE win32u = LoadLibraryW(L"win32u.dll");
    auto service = win32u ? reinterpret_cast<Service>(reinterpret_cast<void*>(GetProcAddress(win32u, "NtGdiSetDIBitsToDeviceInternal"))) : nullptr;
    if (!service) {
        printf("no win32u.dll with the service\n");
        return 1;
    }
    distant.clear();
    for (int lines : {0, -1, -5, INT_MIN})
        printf("the service with %d lines: %d\n", lines,
               service(distant.dc, 0, 0, 8, 8, 0, 0, 0, static_cast<DWORD>(lines), red, &info, DIB_RGB_COLORS, sizeof red, sizeof info, TRUE, nullptr));
    printf("after them: %d pixels changed\n", distant.changed());
    return 0;
}
