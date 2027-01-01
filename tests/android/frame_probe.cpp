// Manual frame pacing probe. Launch maximized, tap Start and wait 15 seconds.
// Rename to SmallFrames.exe to update just the central 240 x 160 pixels.
// MovingFrames.exe alternates between two nearby rectangles, like a moving caret.
// Counts completed guest GDI submissions, not frames presented by Android.
// zig c++ -target aarch64-windows-gnu -Os -s -fno-exceptions -fno-rtti tests/android/frame_probe.cpp -o build/PadFrames.exe -luser32 -lgdi32 -Wl,--subsystem,windows
#include <windows.h>
#include <wchar.h>

static constexpr int hz = 60, seconds = 15, period = 384;
#if defined(__aarch64__)
#define ARCH L"ARM64"
#elif defined(__x86_64__)
#define ARCH L"x64"
#elif defined(__i386__)
#define ARCH L"x86"
#else
#error Unsupported target
#endif
static bool small, moving, running;
static HWND button;
static HFONT font;
static HANDLE timer;
static HDC chart;
static HGDIOBJ original;
static RECT area;
static int width, height, offset, frames, nextSlot;
static LONGLONG frequency, start;
static wchar_t result[128];

static LONGLONG now() {
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart;
}

// One extra period lets every frame, including wraparound, use a single blit.
static bool prepare(HWND w) {
    HDC dc = GetDC(w);
    chart = CreateCompatibleDC(dc);
    HBITMAP bitmap = CreateCompatibleBitmap(dc, width + period, height);
    ReleaseDC(w, dc);
    if (bitmap && chart) original = SelectObject(chart, bitmap);
    if (!original) {
        if (bitmap) DeleteObject(bitmap);
        return false;
    }
    SelectObject(chart, GetStockObject(DC_PEN));
    SelectObject(chart, GetStockObject(DC_BRUSH));
    RECT r{0, 0, width + period, height};
    FillRect(chart, &r, static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
    static constexpr int series[] = {41, 33, 38, 22, 17, 29, 25, 43, 49, 39, 24, 32, 20, 9, 16, 28};
    for (int y = 0; y < height; y += 80) {
        SetDCPenColor(chart, RGB(205, 228, 235));
        for (int row = 0; row < 80; row += 20) {
            MoveToEx(chart, 0, y + row, nullptr);
            LineTo(chart, width + period, y + row);
        }
        for (int x = -24; x < width + period; x += 24) {
            const int i = (x / 24 + y / 80 * 5 + 16) % 16;
            RECT bar{x + 3, y + 35 + series[(i + 4) % 16] / 2, x + 18, y + 76};
            SetDCBrushColor(chart, i % 2 ? RGB(158, 224, 211) : RGB(183, 220, 248));
            FillRect(chart, &bar, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
        }
        SetDCPenColor(chart, RGB(20, 97, 164));
        SetDCBrushColor(chart, RGB(8, 145, 137));
        for (int x = -24; x < width + period; x += 24) {
            const int i = (x / 24 + y / 80 * 5 + 16) % 16;
            MoveToEx(chart, x, y + series[i], nullptr);
            LineTo(chart, x + 24, y + series[(i + 1) % 16]);
            Ellipse(chart, x - 3, y + series[i] - 3, x + 4, y + series[i] + 4);
        }
    }
    return GdiFlush();
}

static void release_chart() {
    if (original) DeleteObject(SelectObject(chart, original));
    if (chart) DeleteDC(chart);
    chart = nullptr;
    original = nullptr;
}

static void finish(HWND w, const wchar_t *error = nullptr) {
    running = false;
    CancelWaitableTimer(timer);
    release_chart();
    if (error) lstrcpynW(result, error, ARRAYSIZE(result));
    ShowWindow(button, SW_SHOW);
    InvalidateRect(w, nullptr, FALSE);
}

static bool blit(HDC dc) {
    const int x = area.left + (moving && (offset & 2) ? 8 : 0);
    return BitBlt(dc, x, area.top, width, height, chart, offset, 0, SRCCOPY) && GdiFlush();
}

static void frame(HWND w) {
    const LONGLONG elapsed = now() - start;
    if (elapsed >= seconds * frequency) {
        const int ms = static_cast<int>(elapsed * 1000 / frequency);
        const int rate = static_cast<int>((frames * 10 * frequency + elapsed / 2) / elapsed);
        wsprintfW(result, L"%d frames   /   %d.%03d s   /   %d.%d fps", frames, ms / 1000, ms % 1000, rate / 10, rate % 10);
        return finish(w);
    }
    // Use absolute QPC slots. If late, skip missed slots instead of queuing them.
    const int slot = static_cast<int>(elapsed * hz / frequency);
    if (slot >= nextSlot) {  // An early timer wake must not double-count a frame.
        offset = slot * 2 % period;
        HDC dc = GetDC(w);
        const bool ok = blit(dc);
        ReleaseDC(w, dc);
        if (!ok) return finish(w, L"BitBlt failed");
        ++frames;
        nextSlot = slot + 1;
    }
    const LONGLONG next = start + (nextSlot * frequency + hz - 1) / hz;
    const LONGLONG remaining = next - now();
    LARGE_INTEGER due;
    due.QuadPart = remaining > 0 ? -(remaining * 10000000 / frequency + 1) : -1;
    if (!SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE)) finish(w, L"Timer unavailable");
}

static LRESULT CALLBACK proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_SIZE: {
            if (running) finish(w, L"Size changed. Tap Start to retry.");
            const int x = LOWORD(lp) / 2, y = HIWORD(lp) / 2;
            width = small ? 240 : LOWORD(lp);
            height = small ? 160 : HIWORD(lp);
            area = {x - width / 2, y - height / 2, x - width / 2 + width, y - height / 2 + height};
            if (button) MoveWindow(button, x - 96, y - 32, 192, 64, TRUE);
            InvalidateRect(w, nullptr, FALSE);
            return 0;
        }
        case WM_COMMAND:
            if (reinterpret_cast<HWND>(lp) == button && HIWORD(wp) == BN_CLICKED && !running) {
                if (!prepare(w)) {
                    finish(w, L"Cannot create chart");
                    return 0;
                }
                if (*result) {
                    result[0] = 0;
                    RedrawWindow(w, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW);
                }
                frames = offset = nextSlot = 0;
                running = true;
                ShowWindow(button, SW_HIDE);
                start = now();
                frame(w);
            }
            return 0;
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(w, &ps);
            if (!running || small) {
                RECT r;
                GetClientRect(w, &r);
                FillRect(dc, &r, static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
                const int y = r.bottom / 2;
                HGDIOBJ old = SelectObject(dc, font);
                SetBkMode(dc, TRANSPARENT);
                SetTextColor(dc, RGB(19, 66, 97));
                wchar_t label[128];
                wsprintfW(label, L"%s   /   %d x %d   /   15 s at 60 fps",
                        moving ? L"Moving" : small ? L"Small" : L"Full", width, height);
                r.top = y - 136;
                r.bottom = y - 84;
                DrawTextW(dc, label, -1, &r, DT_CENTER | DT_SINGLELINE | DT_VCENTER);
                r.top = y + 84;
                r.bottom = y + 136;
                DrawTextW(dc, result, -1, &r, DT_CENTER | DT_SINGLELINE | DT_VCENTER);
                SelectObject(dc, old);
            }
            if (running) blit(dc);
            EndPaint(w, &ps);
            return 0;
        }
        case WM_DESTROY:
            running = false;
            release_chart();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

int main() {
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, path, ARRAYSIZE(path) - 1);
    const wchar_t *slash = wcsrchr(path, L'\\');
    const wchar_t *name = slash ? slash + 1 : path;
    moving = !_wcsnicmp(name, L"MovingFrames", 12);
    small = moving || !_wcsnicmp(name, L"SmallFrames", 11);
    SetProcessDPIAware();
    LARGE_INTEGER f;
    if (!QueryPerformanceFrequency(&f)) return 1;
    frequency = f.QuadPart;
    timer = CreateWaitableTimerExW(nullptr, nullptr, 2 /* high resolution */, TIMER_MODIFY_STATE | SYNCHRONIZE);
    if (!timer) timer = CreateWaitableTimerW(nullptr, FALSE, nullptr);
    if (!timer) return 2;
    WNDCLASSW c{};
    c.hInstance = GetModuleHandleW(nullptr);
    c.lpfnWndProc = proc;
    c.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    c.lpszClassName = L"PadDeskFrameProbe";
    if (!RegisterClassW(&c)) return 3;
    HWND w = CreateWindowW(c.lpszClassName, L"PadDesk frame probe  /  " ARCH, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
            CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, nullptr, nullptr, c.hInstance, nullptr);
    if (!w) return 4;
    button = CreateWindowW(L"BUTTON", L"Start", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
            0, 0, 192, 64, w, nullptr, c.hInstance, nullptr);
    if (!button) return 5;
    font = CreateFontW(-24, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    SendMessageW(button, WM_SETFONT, reinterpret_cast<WPARAM>(font), FALSE);
    ShowWindow(w, SW_SHOWMAXIMIZED);
    MSG m;
    for (;;) {
        if (running) {
            const DWORD wake = MsgWaitForMultipleObjectsEx(1, &timer, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
            if (wake == WAIT_OBJECT_0) frame(w);
            if (wake == WAIT_FAILED) finish(w, L"Wait failed");
            if (!PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) continue;
            if (m.message == WM_QUIT) break;
        } else if (GetMessageW(&m, nullptr, 0, 0) <= 0) break;
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    DeleteObject(font);
    CloseHandle(timer);
}
