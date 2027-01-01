// Manual smoke test for a signed APK. Open this executable from Android, tap and
// long-press the icons on the bar and behind its arrow, then close the window.
// Rename the executable to TrayMany.exe to exercise overflow paging. Each tooltip
// shows the icon ID. The window shows the four most recently used icons first.
// Rename to TrayNote.exe and tap its window to send a batch of notifications.
// zig c++ -target aarch64-windows-gnu -Os -s -fno-exceptions -fno-rtti tests/android/tray_probe.cpp -o build/TrayArm64.exe -luser32 -lshell32 -lgdi32 -Wl,--subsystem,windows
#include <windows.h>
#include <shellapi.h>
#include <wchar.h>

#if defined(__aarch64__)
#define ARCH L"ARM64"
#elif defined(__x86_64__)
#define ARCH L"x64"
#elif defined(__i386__)
#define ARCH L"x86"
#else
#error Unsupported target
#endif

static constexpr UINT kCallback = WM_APP + 1;
static const int resources[] = {32513, 32514, 32515, 32516};  // error, question, warning, information
static constexpr UINT normal = ARRAYSIZE(resources), many = 128;
static UINT count = normal;
static bool notes;
static UINT rows[normal] = {0, 1, 2, 3};

struct Item {
    HICON icon;
    bool added, version4;
    unsigned taps, holds;
    const wchar_t *last;
};
static Item items[many];
static unsigned added, located, versioned;

static void locate(HWND w) {
    located = 0;
    for (UINT i = 0; i < count; ++i) {
        NOTIFYICONIDENTIFIER id{};
        id.cbSize = sizeof id;
        id.hWnd = w;
        id.uID = i + 1;
        RECT r{};
        if (items[i].added && SUCCEEDED(Shell_NotifyIconGetRect(&id, &r)) && !IsRectEmpty(&r)) ++located;
    }
    InvalidateRect(w, nullptr, TRUE);
}

static void icons(HWND w, bool add) {
    for (UINT i = 0; i < count; ++i) {
        Item &item = items[i];
        NOTIFYICONDATAW n{};
        n.cbSize = sizeof n;
        n.hWnd = w;
        n.uID = i + 1;
        if (!add) {
            if (item.added) Shell_NotifyIconW(NIM_DELETE, &n);
            continue;
        }
        n.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_SHOWTIP;
        n.uCallbackMessage = kCallback;
        n.hIcon = item.icon = LoadIconW(nullptr, MAKEINTRESOURCEW(resources[i % normal]));
        wsprintfW(n.szTip, L"PadDesk " ARCH L" #%u", n.uID);
        item.added = n.hIcon && Shell_NotifyIconW(NIM_ADD, &n);
        if (!item.added) continue;
        ++added;
        n.uVersion = NOTIFYICON_VERSION_4;
        item.version4 = Shell_NotifyIconW(NIM_SETVERSION, &n) != FALSE;
        if (item.version4) ++versioned;
    }
    if (add) locate(w);
}

static void send_notes(HWND w) {
    for (UINT i = 0; i < 12; ++i) {
        NOTIFYICONDATAW n{};
        n.cbSize = sizeof n;
        n.hWnd = w;
        n.uID = i % normal + 1;
        n.uFlags = NIF_INFO;
        n.dwInfoFlags = NIIF_INFO | NIIF_NOSOUND;
        wsprintfW(n.szInfoTitle, L"PadDesk #%u", n.uID);
        wsprintfW(n.szInfo, L"Notification %u of 12", i + 1);
        Shell_NotifyIconW(NIM_MODIFY, &n);
    }
}

static void paint(HWND w) {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(w, &ps);
    RECT client;
    GetClientRect(w, &client);
    auto px = [&](int units) { return MulDiv(units, client.right, 460); };
    HFONT font = CreateFontW(-px(16), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HGDIOBJ old = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    auto text = [&](int x, int y, const wchar_t *s) {
        RECT r{px(x), px(y), client.right, px(y + 32)};
        DrawTextW(dc, s, -1, &r, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
    };
    wchar_t line[96];
    SetTextColor(dc, added == count && located == count && versioned == count ? RGB(0, 98, 74) : RGB(174, 44, 31));
    wsprintfW(line, ARCH L"   Added %u/%u   Located %u/%u   V4 %u/%u", added, count, located, count, versioned, count);
    text(16, 6, notes ? L"Tap here to send 12 notifications" : line);
    SetTextColor(dc, RGB(65, 81, 108));
    text(16, 40, L"Icon");
    text(90, 40, L"Tap");
    text(155, 40, L"Hold");
    text(220, 40, count == many ? L"Last event (newest first)" : L"Last event");
    for (UINT row = 0; row < normal; ++row) {
        const UINT i = rows[row];
        const Item &item = items[i];
        int y = 74 + row * 36;
        if (item.icon) DrawIconEx(dc, px(16), px(y + 5), item.icon, px(22), px(22), 0, nullptr, DI_NORMAL);
        SetTextColor(dc, RGB(26, 42, 65));
        wsprintfW(line, L"#%u", i + 1);
        text(47, y, line);
        wsprintfW(line, L"%u", item.taps);
        text(90, y, line);
        wsprintfW(line, L"%u", item.holds);
        text(155, y, line);
        if (item.last) SetTextColor(dc, RGB(0, 88, 174));
        text(220, y, item.last ? item.last : item.added ? L"-" : L"NIM_ADD failed");
    }
    SelectObject(dc, old);
    DeleteObject(font);
    EndPaint(w, &ps);
}

static LRESULT CALLBACK proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case kCallback: {
            UINT id = HIWORD(lp) ? HIWORD(lp) : static_cast<UINT>(wp);
            if (id < 1 || id > count) return 0;
            Item &item = items[id - 1];
            switch (LOWORD(lp)) {
                case WM_LBUTTONUP:
                    item.last = L"WM_LBUTTONUP";
                    if (!item.version4) ++item.taps;
                    break;
                case WM_RBUTTONUP:
                    item.last = L"WM_RBUTTONUP";
                    if (!item.version4) ++item.holds;
                    break;
                case NIN_BALLOONUSERCLICK: item.last = L"BALLOONUSERCLICK"; ++item.taps; break;
                case NIN_BALLOONTIMEOUT: item.last = L"BALLOONTIMEOUT"; break;
                case NIN_SELECT: item.last = L"NIN_SELECT"; ++item.taps; break;
                case WM_CONTEXTMENU: item.last = L"WM_CONTEXTMENU"; ++item.holds; break;
                default: return 0;
            }
            if (count == many) {
                UINT row = 0;
                while (row + 1 < normal && rows[row] != id - 1) ++row;
                for (; row > 0; --row) rows[row] = rows[row - 1];
                rows[0] = id - 1;
            }
            InvalidateRect(w, nullptr, TRUE);
            return 0;
        }
        case WM_LBUTTONUP: if (notes) send_notes(w); return 0;
        case WM_DISPLAYCHANGE: locate(w); return 0;
        case WM_PAINT: paint(w); return 0;
        case WM_DESTROY:
            icons(w, false);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

int main() {
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
    const wchar_t *slash = wcsrchr(path, L'\\');
    if (!_wcsnicmp(slash ? slash + 1 : path, L"TrayMany", 8)) count = many;
    notes = !_wcsnicmp(slash ? slash + 1 : path, L"TrayNote", 8);
    SetProcessDPIAware();
    WNDCLASSW c{};
    c.hInstance = GetModuleHandleW(nullptr);
    c.lpfnWndProc = proc;
    c.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    c.hbrBackground = static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
    c.lpszClassName = L"PadDeskTrayProbe";
    if (!RegisterClassW(&c)) return 1;
    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    int width = MulDiv(460, GetDpiForSystem(), 96);
    if (width > work.right - work.left - 24) width = work.right - work.left - 24;
    RECT bounds{0, 0, width, MulDiv(226, width, 460)};
    AdjustWindowRect(&bounds, style, FALSE);
    int cx = bounds.right - bounds.left, cy = bounds.bottom - bounds.top;
    HWND w = CreateWindowW(c.lpszClassName, L"PadDesk tray  /  " ARCH, style,
            (work.left + work.right - cx) / 2, (work.top + work.bottom - cy) / 2, cx, cy,
            nullptr, nullptr, c.hInstance, nullptr);
    if (!w) return 2;
    icons(w, true);
    ShowWindow(w, SW_SHOW);
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
}
