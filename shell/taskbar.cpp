// The taskbar: Start, the task switcher, the app's menu, a button for each window, the notification area, and the
// clock. It also has the shell's keys.
#include "taskbar.hpp"
#include "taskbar_layout.hpp"
#include "files.hpp"
#include "programs.hpp"
#include "start.hpp"
#include "switcher.hpp"
#include "texts.hpp"
#include "tray.hpp"
#include "tray_layout.hpp"
#include "wallpaper.hpp"

#include <objbase.h>

#include <shellapi.h>
#include <shlobj.h>
#include <windowsx.h>

#include <algorithm>
#include <string>
#include <vector>

using ui::px;

namespace taskbar {

static constexpr UINT_PTR kClock = 1;

struct Button {
    HWND window;
    bool alert;  // it wants to be looked at
};
static HWND g_window, g_desktop, g_active, g_tip;
static std::vector<Button> g_buttons;
struct PutAway {
    HWND window;
    bool gone;  // seen minimized since: a program that hangs does it later, or never
};
static std::vector<PutAway> g_put_away;  // by Show desktop, to come back
static HANDLE g_ready;
static UINT g_shell_hook;
static int g_edge;  // left free at both sides
static int g_touch;  // preferred touch target, 0 for the compact layout

int touch_target() { return std::min(g_touch, px(84)); }

static Place g_hover;

static RECT bar() {
    RECT r{};
    GetClientRect(g_window, &r);
    return r;
}

// Where Windows keeps whether its own taskbar has the icons at the left (0, ours unless told otherwise) or in the middle (1).
static constexpr wchar_t kAdvanced[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", kAlign[] = L"TaskbarAl";
static bool g_middle;

bool in_the_middle() { return g_middle; }

static void read_align() {
    DWORD v = 0, size = sizeof v;
    g_middle = !RegGetValueW(HKEY_CURRENT_USER, kAdvanced, kAlign, RRF_RT_REG_DWORD, nullptr, &v, &size) && v == 1;
}

// Read the host snapshot on the existing clock tick. A desktop host may have no indicators.
static DWORD g_status;

static DWORD read_status() {
    static HANDLE device = CreateFileW(L"\\\\.\\PntAndroid", GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    DWORD value = 0, got = 0;
    if (device != INVALID_HANDLE_VALUE && DeviceIoControl(device, 0x222004, nullptr, 0,
            &value, sizeof value, &got, nullptr) && got == sizeof value) return value;
    return 0;
}

bool has_status() { return g_status & 0x04000000; }

int status_count() { return !has_status() ? 0 : g_status & 0x100 ? 3 : 2; }

void activate_status(int i, POINT at) {
    static constexpr const wchar_t *buttons[] = {L"network", L"volume", L"battery"};
    if (!has_status() || i < 0 || i >= status_count()) return;
    std::wstring request = buttons[i] + std::wstring(L" ") + std::to_wstring(at.x) + L" " + std::to_wstring(at.y);
    ui::to_android(L"tray", request.c_str());
}

int tray_slots() {
    const int w = bar().right;
    return Layout::capacity(w - 2 * std::clamp(g_edge, 0, w / 2), status_count(), px, touch_target());
}

static wchar_t network_symbol() {
    const int type = (g_status >> 24) & 3;
    return type == 2 ? 0xE701 : type == 1 ? 0xE968 : 0xE839;
}

static wchar_t volume_symbol() {
    const int volume = (g_status >> 16) & 255;
    return !volume ? 0xE74F : volume < 34 ? 0xE993 : volume < 67 ? 0xE994 : 0xE995;
}

void draw_status(Canvas &c, RECT r) {
    const tray::StatusRow row(r.right - r.left, status_count(), px, touch_target());
    for (int i = 0; i < row.count; ++i) {
        const int left = r.left + row.left(i), right = r.left + row.right(i);
        const wchar_t symbol = i == 0 ? network_symbol() : i == 1 ? volume_symbol() : (g_status & 0x400 ? 0xE945 : 0xE83F);
        if (i == 0 || row.compact) {
            c.symbol(symbol, {left, r.top, right, r.bottom}, ui::kText, 16);
        } else {
            const int x = (left + right) / 2 - px(35);
            wchar_t text[12];
            wsprintfW(text, L"%d%%", (i == 1 ? g_status >> 16 : g_status) & 255);
            c.symbol(symbol, {x, r.top, x + px(26), r.bottom}, ui::kText, 16);
            c.text(text, {x + px(26), r.top, x + px(70), r.bottom}, ui::kText, ui::font(13));
        }
    }
}

static Layout layout(int width) {
    const auto active = std::find_if(g_buttons.begin(), g_buttons.end(), [](const Button &b) { return b.window == g_active; });
    return {width, g_edge, status_count(), tray::count(), static_cast<int>(g_buttons.size()),
            static_cast<int>(active - g_buttons.begin()), g_middle, px, touch_target()};
}

static RECT rect_of(const Layout &row, int height, Place p) {
    const Span span = row.bounds(p);
    return {span.left, 0, span.right, height};
}

static Place place_at(int x) { return layout(bar().right).at(x); }

static RECT on_screen(Place p) {
    const RECT all = bar();
    const Layout row = layout(all.right);
    if (p.part == Part::Tray && p.index >= row.trayCount) p = {Part::Overflow};
    RECT r = rect_of(row, all.bottom, p);
    if (Canvas::from_right) r = {all.right - r.right, r.top, all.right - r.left, r.bottom};
    MapWindowPoints(g_window, nullptr, reinterpret_cast<POINT *>(&r), 2);
    return r;
}

int arrow() {
    const RECT all = bar(), r = rect_of(layout(all.right), all.bottom, {Part::Overflow});
    return (r.left + r.right) / 2;
}

RECT tray_rect(int i) { return on_screen({Part::Tray, i}); }

void changed() { InvalidateRect(g_window, nullptr, FALSE); }

bool on_taskbar(HWND w) {
    if (!IsWindowVisible(w) || w == g_window || w == g_desktop) return false;
    LONG_PTR ex = GetWindowLongPtrW(w, GWL_EXSTYLE);
    if (ex & WS_EX_APPWINDOW) return true;
    return !(ex & (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)) && !GetWindow(w, GW_OWNER) && GetWindowTextLengthW(w) > 0;
}

// A window that covers the whole screen, as a video or a game does, has it to itself.
static bool whole_screen(HWND w) {
    if (!w || w == g_desktop || !IsWindowVisible(w) || GetWindowThreadProcessId(w, nullptr) == GetCurrentThreadId()) return false;
    // Maximized framed windows can briefly cover the new screen during a rotation.
    if (IsZoomed(w) && (GetWindowLongPtrW(w, GWL_STYLE) & WS_CAPTION) == WS_CAPTION) return false;
    RECT r{};
    if (!GetWindowRect(w, &r)) return false;
    return r.left <= 0 && r.top <= 0 && r.right >= GetSystemMetrics(SM_CXSCREEN) && r.bottom >= GetSystemMetrics(SM_CYSCREEN);
}

static void place();

// Another shell with a taskbar of its own hides this one, as it does with Explorer's. It stays hidden then: showing it again
// and again would have the two flicker. It comes back when those that may have hidden it, who have a window on top, are gone.
static bool g_away;                    // hidden by ourselves
static std::vector<HANDLE> g_hiders;  // processes

static bool hidden_by_others() {
    static ULONGLONG since;  // when nobody was seen; one that starts gets a little time for its window
    if (g_away) return false;
    if (IsWindowVisible(g_window)) {
        since = 0;
        for (HANDLE h : g_hiders) CloseHandle(h);
        g_hiders.clear();
        const RECT work = ui::work_area();
        if (work.top || work.bottom < GetSystemMetrics(SM_CYSCREEN)) return false;
        place();  // who hid it has given back the whole screen
        return true;
    }
    if (g_hiders.empty()) {
        std::vector<DWORD> ids;
        EnumWindows([](HWND w, LPARAM p) -> BOOL {
            auto &ids = *reinterpret_cast<std::vector<DWORD> *>(p);
            DWORD id = 0;
            GetWindowThreadProcessId(w, &id);
            if (IsWindowVisible(w) && (GetWindowLongPtrW(w, GWL_EXSTYLE) & WS_EX_TOPMOST) && id != GetCurrentProcessId() && std::find(ids.begin(), ids.end(), id) == ids.end())
                ids.push_back(id);
            return TRUE;
        }, reinterpret_cast<LPARAM>(&ids));
        for (DWORD id : ids)
            if (HANDLE h = OpenProcess(SYNCHRONIZE, FALSE, id)) g_hiders.push_back(h);
    }
    if (std::any_of(g_hiders.begin(), g_hiders.end(), [](HANDLE h) { return WaitForSingleObject(h, 0) == WAIT_TIMEOUT; })) return true;
    for (HANDLE h : g_hiders) CloseHandle(h);
    g_hiders.clear();
    if (!since) since = GetTickCount64();
    if (GetTickCount64() - since < 3000) return true;
    place();
    return false;
}

// Brings the list up to date; windows keep their places and new ones go last.
static void refresh() {
    std::vector<HWND> now;
    EnumWindows([](HWND w, LPARAM p) -> BOOL {
        if (on_taskbar(w)) reinterpret_cast<std::vector<HWND> *>(p)->push_back(w);
        return TRUE;
    }, reinterpret_cast<LPARAM>(&now));
    std::erase_if(g_buttons, [&](const Button &b) { return std::find(now.begin(), now.end(), b.window) == now.end(); });
    for (size_t i = now.size(); i-- > 0;)
        if (std::none_of(g_buttons.begin(), g_buttons.end(), [&](const Button &b) { return b.window == now[i]; }))
            g_buttons.push_back({now[i], false});
    for (PutAway &p : g_put_away) p.gone |= IsIconic(p.window) != 0;
    HWND front = GetForegroundWindow();
    // The window in front stays marked under the shell's own popups.
    DWORD process = 0;
    GetWindowThreadProcessId(front, &process);
    if (front && on_taskbar(front)) g_active = front;  // an owned WS_EX_APPWINDOW has its own button
    else if (HWND top = front ? GetAncestor(front, GA_ROOTOWNER) : nullptr; top && on_taskbar(top)) g_active = top;
    else if (process != GetCurrentProcessId() || front == g_desktop) g_active = nullptr;
    for (Button &b : g_buttons)
        if (b.window == g_active) b.alert = false;
    const bool away = whole_screen(front ? GetAncestor(front, GA_ROOT) : nullptr);
    if (!hidden_by_others() && away != g_away) {
        g_away = away;
        ShowWindow(g_window, away ? SW_HIDE : SW_SHOWNOACTIVATE);
    }
}

// The app has a handle at the edge for the same menu as our button. It shows it only while the button cannot be reached: under a
// program with the whole screen, or another taskbar. What is told is where the button is, in thousandths of the screen's width.
static void tell_reach() {
    static int told = -1;
    int at = 0;
    if (IsWindowVisible(g_window)) {
        const RECT r = on_screen({Part::Menu});
        const POINT middle{(r.left + r.right) / 2, (r.top + r.bottom) / 2};
        DWORD process = 0;
        if (HWND there = WindowFromPoint(middle)) GetWindowThreadProcessId(there, &process);
        if (process == GetCurrentProcessId()) at = std::max(1, static_cast<int>(middle.x * 1000 / std::max(1, GetSystemMetrics(SM_CXSCREEN))));
    }
    if (at != told && ui::to_android(L"taskbar", std::to_wstring(at).c_str())) told = at;
}

HICON icon_of(HWND w) {
    DWORD_PTR icon = 0;
    static const WPARAM kinds[] = {ICON_SMALL2, ICON_SMALL, ICON_BIG};
    for (WPARAM kind : kinds)
        if (SendMessageTimeoutW(w, WM_GETICON, kind, 0, SMTO_ABORTIFHUNG, 50, &icon) && icon)
            return reinterpret_cast<HICON>(icon);
    if (ULONG_PTR c = GetClassLongPtrW(w, GCLP_HICONSM)) return reinterpret_cast<HICON>(c);
    if (ULONG_PTR c = GetClassLongPtrW(w, GCLP_HICON)) return reinterpret_cast<HICON>(c);
    return LoadIconW(nullptr, IDI_APPLICATION);
}

static void title_of(HWND w, wchar_t (&title)[128]) {
    title[0] = 0;
    InternalGetWindowText(w, title, 128);
}

// Once a second: draws again only if something looks different. Nothing else would let the phone rest.
static void look_again() {
    static std::wstring last;
    static int count;
    static std::vector<HICON> icons;
    refresh();
    const DWORD status = read_status();
    if (status != g_status) {
        const int before = status_count();
        g_status = status;
        if (before != status_count() && tray::overflow_shown()) tray::toggle_overflow();
        tray::refresh_list();
        changed();
    }
    wchar_t text[128];
    GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, nullptr, nullptr, text, 128);
    std::wstring now = text;
    GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, DATE_SHORTDATE, nullptr, nullptr, text, 128, nullptr);
    now += text;
    if (count++ % 5 == 0) {  // asks the programs
        // WM_GETICON may dispatch messages that change the button list while we wait.
        const auto buttons = g_buttons;
        std::vector<HICON> found;
        for (const Button &b : buttons) found.push_back(icon_of(b.window));
        icons.swap(found);
    }
    for (const Button &b : g_buttons) {
        title_of(b.window, text);
        now += L'\n';
        now += text;
        wsprintfW(text, L"\t%p %d %d %d", b.window, b.alert, b.window == g_active, IsIconic(b.window));
        now += text;
    }
    for (HICON i : icons) {
        wsprintfW(text, L" %p", i);
        now += text;
    }
    if (now == last) return;
    last = now;
    changed();
}

// ---- drawing ------------------------------------------------------------------------------------

static void draw(HDC to) {
    RECT all = bar();
    if (all.right <= 0 || all.bottom <= 0) return;
    const Layout row = layout(all.right);
    auto rect = [&](Place p) { return rect_of(row, all.bottom, p); };
    // Canvas::symbol draws unclipped. Shrink glyphs on extremely narrow, high-DPI displays.
    const int dpi = px(96);
    const int glyph = std::clamp(touch_target() * 36 / dpi, 16, 24);
    auto symbol_size = [&](int width, int size) { return std::clamp(std::min<int>(width, all.bottom) * 72 / dpi, 1, size); };
    Canvas c(all.right, all.bottom);
    c.fill(all, ui::kBar);
    c.fill({0, 0, all.right, 1}, ui::kBorder);
    auto back = [&](const RECT &r, COLORREF color) {
        c.round({r.left + px(2), r.top + px(3), r.right - px(2), r.bottom - px(3)}, px(4), color);
    };
    if (g_hover.part != Part::None && g_hover.part != Part::Desktop && g_hover.part != Part::Window) {
        const RECT r = rect(g_hover);
        if (r.right > r.left) back(r, ui::kHover);
    }

    RECT start = rect({Part::Start});
    if (start::shown()) back(start, ui::kActive);
    const int gap = std::min(px(1), row.button / 10), pane = std::min<int>(px(glyph / 2 + 1), std::min<int>(row.button, all.bottom) / 2 - gap);
    const int cx = (start.left + start.right) / 2, cy = all.bottom / 2;
    for (int line = 0; line < 2; line++)
        for (int col = 0; col < 2; col++) {
            int x = col ? cx + gap : cx - gap - pane, y = line ? cy + gap : cy - gap - pane;
            c.round({x, y, x + pane, y + pane}, px(1), ui::kAccent);
        }
    c.symbol(0xE7C4, rect({Part::Tasks}), ui::kText, symbol_size(row.button, glyph));
    c.symbol(0xE700, rect({Part::Menu}), ui::kText, symbol_size(row.button, glyph));

    for (int slot = 0; slot < row.shown; ++slot) {
        const int i = row.window(slot);
        // Asking another process for an icon can dispatch messages that change the button list.
        if (i >= static_cast<int>(g_buttons.size())) break;
        const Button b = g_buttons[i];
        RECT r = rect({Part::Window, i});
        bool active = b.window == g_active && !IsIconic(b.window), hover = g_hover == Place{Part::Window, i};
        if (active || hover || b.alert) back(r, b.alert ? ui::kAlert : active ? ui::kActive : ui::kHover);
        const bool compact = r.right - r.left < px(80);
        int side = std::min<int>(px(glyph), all.bottom), x = compact ? (r.left + r.right - side) / 2 : r.left + px(10);
        c.icon(icon_of(b.window), x, (r.bottom - side) / 2, side);
        if (!compact) {
            wchar_t title[128];
            title_of(b.window, title);
            c.text(title, {x + side + px(8), r.top, r.right - px(8), r.bottom - px(1)}, ui::kText, ui::font(12));
        }
        int len = active ? px(18) : px(6), mid = (r.left + r.right) / 2;
        c.round({mid - len / 2, r.bottom - px(6), mid + len / 2, r.bottom - px(3)}, px(1), active ? ui::kAccent : ui::kFaint);
    }

    if (row.arrow < row.trayLeft) {
        RECT r = rect({Part::Overflow});
        if (tray::overflow_shown()) back(r, ui::kActive);
        c.symbol(tray::overflow_shown() ? 0xE70D : 0xE70E, r, ui::kText, symbol_size(row.icon, glyph * 2 / 3));
    }
    const int icons = std::min(row.trayCount, tray::count());
    for (int i = 0; i < icons; i++) {
        RECT r = rect({Part::Tray, i});
        int side = std::min<int>({px(glyph), row.icon, all.bottom});
        c.icon(tray::icon(i), (r.left + r.right - side) / 2, (r.bottom - side) / 2, side);
    }

    if (row.statusCount) {
        auto slot = [&](int i) { return rect({Part::Status, i}); };
        c.symbol(network_symbol(), slot(0), ui::kText, glyph);
        c.symbol(volume_symbol(), slot(1), ui::kText, glyph);
        if (row.statusCount == 3) {
            const RECT r = slot(2);
            auto unit = [&](int v) { return MulDiv(px(v), glyph, 16); };
            const int x = (r.left + r.right) / 2 - unit(1), y = r.bottom / 2;
            const COLORREF color = g_status & 0x400 ? ui::kAccent : ui::kText;
            c.round({x - unit(10), y - unit(6), x + unit(10), y + unit(6)}, unit(2), color);
            c.fill({x + unit(11), y - unit(2), x + unit(13), y + unit(2)}, color);
            c.fill({x - unit(9), y - unit(5), x + unit(9), y + unit(5)}, ui::kBar);
            int fill = MulDiv(unit(16), g_status & 255, 100);
            if (fill) c.fill({x - unit(8), y - unit(4), x - unit(8) + fill, y + unit(4)}, color);
        }
    }

    wchar_t time[40], date[40];
    GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, nullptr, nullptr, time, 40);
    GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, DATE_SHORTDATE, nullptr, nullptr, date, 40, nullptr);
    RECT clock = rect({Part::Clock});
    if (clock.right - clock.left < px(52)) {
        c.symbol(0xE823, clock, ui::kText, symbol_size(clock.right - clock.left, 16));
    } else if (clock.right - clock.left < px(80)) {
        c.text(time, clock, ui::kText, ui::font(11), DT_CENTER);
    } else {
        c.text(time, {clock.left, px(4), clock.right - px(10), all.bottom / 2}, ui::kText, ui::font(12), DT_RIGHT);
        c.text(date, {clock.left, all.bottom / 2, clock.right - px(10), all.bottom - px(4)}, ui::kText, ui::font(12), DT_RIGHT);
    }
    if (tray::unread() && clock.right - clock.left >= px(16)) c.round({clock.right - px(8), px(8), clock.right - px(2), px(14)}, px(3), ui::kAccent);
    RECT edge = rect({Part::Desktop});
    c.fill({edge.left, px(10), edge.left + 1, all.bottom - px(10)}, g_hover.part == Part::Desktop ? ui::kText : ui::kBorder);
    BitBlt(to, 0, 0, all.right, all.bottom, c.dc, 0, 0, SRCCOPY);
}

// ---- tips ---------------------------------------------------------------------------------------

// No tip after a click or a change of the screen until the pointer leaves the button: with touch it rests where the finger was.
static bool g_clicked;
static DWORD g_clicked_at;

static void no_tip_here() {
    hide_tip();
    g_clicked = true;
    g_clicked_at = GetMessagePos();
}

static void show_tip_here() {
    if (g_clicked) return;
    wchar_t text[128] = L"";
    switch (g_hover.part) {
        case Part::Start: lstrcpynW(text, ui::word(ui::Word::Start), 128); break;
        case Part::Tasks: lstrcpynW(text, ui::word(ui::Word::TaskView), 128); break;
        case Part::Menu: lstrcpynW(text, ui::word(ui::Word::AppMenu), 128); break;
        case Part::Desktop: lstrcpynW(text, ui::word(ui::Word::ShowDesktop), 128); break;
        case Part::Window:
            if (g_hover.index < static_cast<int>(g_buttons.size())) title_of(g_buttons[g_hover.index].window, text);
            break;
        case Part::Overflow: lstrcpynW(text, ui::word(ui::Word::HiddenIcons), 128); break;
        case Part::Tray:
            if (g_hover.index < tray::count()) lstrcpynW(text, tray::tip(g_hover.index), 128);
            break;
        case Part::Status:
            if (g_hover.index == 1) wsprintfW(text, L"%u%%", (g_status >> 16) & 255);
            if (g_hover.index == 2) wsprintfW(text, L"%u%%", g_status & 255);
            break;
        case Part::Clock: GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, DATE_LONGDATE, nullptr, nullptr, text, 128, nullptr); break;
        default: break;
    }
    const RECT at = on_screen(g_hover);
    if (at.right > at.left) show_tip(text, (at.left + at.right) / 2, at.top);
}

void show_tip(const wchar_t *text, int middle, int bottom) {
    if (!text[0]) return;
    if (Canvas::from_right) middle = GetSystemMetrics(SM_CXSCREEN) - middle;
    HDC dc = GetDC(nullptr);
    HGDIOBJ old = SelectObject(dc, ui::font(12));
    RECT size{0, 0, px(360), 0};
    DrawTextW(dc, text, -1, &size, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(dc, old);
    ReleaseDC(nullptr, dc);
    int w = std::min<int>(size.right + px(20), bar().right - px(8)), h = size.bottom + px(12);
    Canvas c(w, h);
    c.fill({0, 0, w, h}, ui::kPanel);
    c.text(text, {px(10), px(6), w - px(10) + 1, h}, ui::kText, ui::font(12), DT_WORDBREAK);
    c.panel(px(4), ui::kBorder);
    RECT all;
    GetWindowRect(g_window, &all);
    c.show(g_tip, std::clamp<int>(middle - w / 2, all.left + px(4), all.right - w - px(4)), bottom - h - px(6));
    ShowWindow(g_tip, SW_SHOWNOACTIVATE);
}

void hide_tip() { ShowWindow(g_tip, SW_HIDE); }

// ---- windows ------------------------------------------------------------------------------------

// Along the bottom of the screen; maximized windows stay above it, and off the round corners.
static void place() {
    const int w = GetSystemMetrics(SM_CXSCREEN), h = GetSystemMetrics(SM_CYSCREEN);
    // Keep room for the desktop on short windows and while the software keyboard is open.
    const int tall = std::min(std::max(1, h / 4), std::max(px(44), std::min(touch_target(), h / 7)));
    const int edge = std::clamp(g_edge, 0, w / 2);
    RECT work{edge, 0, w - edge, h - tall};
    const bool theirs = !g_hiders.empty();  // the work area is, too
    if (!theirs) SystemParametersInfoW(SPI_SETWORKAREA, 0, &work, SPIF_SENDCHANGE);
    SetWindowPos(g_window, HWND_TOPMOST, 0, h - tall, w, tall, SWP_NOACTIVATE | (theirs || g_away ? 0 : SWP_SHOWWINDOW));
}

void set_metrics(int edge, int touch) {
    g_edge = edge;
    g_touch = std::clamp(touch, 0, 256);
}

UINT look_message() {
    static const UINT message = RegisterWindowMessageW(L"PntLook");
    return message;
}

void bring(HWND w) {
    if (IsIconic(w)) ShowWindowAsync(w, SW_RESTORE);
    SetForegroundWindow(GetLastActivePopup(w));
    g_active = w;
    for (Button &b : g_buttons)
        if (b.window == w) b.alert = false;
    changed();
}

static void show_desktop() {
    refresh();
    auto asked = [](HWND w) { return std::any_of(g_put_away.begin(), g_put_away.end(), [&](const PutAway &p) { return p.window == w && !p.gone; }); };
    std::vector<PutAway> open;
    for (const Button &b : g_buttons)
        if (!IsIconic(b.window) && !asked(b.window)) open.push_back({b.window, false});
    if (!open.empty()) {
        for (const PutAway &p : open) ShowWindowAsync(p.window, SW_SHOWMINNOACTIVE);  // each at its own time: none may bring the next one to the front
        g_put_away = open;
        g_active = nullptr;
        if (g_desktop) SetForegroundWindow(g_desktop);
    } else {
        for (const PutAway &p : g_put_away)
            if (IsIconic(p.window) || !p.gone) ShowWindowAsync(p.window, SW_RESTORE);
        g_put_away.clear();
    }
    changed();
}

// The window in front, to a half of the screen or all of it.
static void snap(int key) {
    HWND w = GetForegroundWindow();
    w = w ? GetAncestor(w, GA_ROOTOWNER) : nullptr;
    if (!w || !on_taskbar(w)) return;
    LONG_PTR style = GetWindowLongPtrW(w, GWL_STYLE);
    if (key == VK_DOWN) ShowWindowAsync(w, IsZoomed(w) ? SW_RESTORE : SW_MINIMIZE);
    if (key == VK_UP && (style & WS_MAXIMIZEBOX)) ShowWindowAsync(w, SW_MAXIMIZE);
    if ((key == VK_LEFT || key == VK_RIGHT) && (style & WS_THICKFRAME)) {
        if (IsZoomed(w)) ShowWindowAsync(w, SW_RESTORE);
        RECT r = ui::work_area();
        int half = (r.right - r.left) / 2, edge = 7;  // the frame's part that cannot be seen
        SetWindowPos(w, nullptr, (key == VK_LEFT ? r.left : r.left + half) - edge, r.top, half + 2 * edge, r.bottom - r.top + edge,
                     SWP_NOZORDER | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS);
    }
}

// ---- commands -----------------------------------------------------------------------------------

static void explorer() { ui::open(L"explorer.exe", L"C:\\"); }

static void menu(POINT at) {
    enum { kExplorer = 1, kTasks, kRun, kDesktop, kMiddle, kOff, kRestart };
    HMENU m = ui::popup_menu();
    AppendMenuW(m, MF_STRING, kExplorer, ui::word(ui::Word::FileExplorer));
    AppendMenuW(m, MF_STRING, kTasks, ui::word(ui::Word::TaskManager));
    AppendMenuW(m, MF_STRING, kRun, ui::word(ui::Word::Run));
    AppendMenuW(m, MF_STRING, kDesktop, ui::word(ui::Word::ShowDesktop));
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING | (g_middle ? MF_CHECKED : 0), kMiddle, text_of(Text::Middle));
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, kOff, ui::word(ui::Word::ShutDown));
    AppendMenuW(m, MF_STRING, kRestart, ui::word(ui::Word::Restart));
    SetForegroundWindow(g_window);
    UINT command = TrackPopupMenu(m, Canvas::menu(TPM_RETURNCMD | TPM_BOTTOMALIGN), at.x, at.y, 0, g_window, nullptr);
    DestroyMenu(m);
    switch (command) {
        case kExplorer: explorer(); break;
        case kTasks: ui::open(L"taskmgr.exe"); break;
        case kRun: ui::run_dialog(g_window); break;
        case kDesktop: show_desktop(); break;
        case kMiddle: {
            const DWORD v = !g_middle;
            RegSetKeyValueW(HKEY_CURRENT_USER, kAdvanced, kAlign, REG_DWORD, &v, sizeof v);
            read_align();
            changed();
            tell_reach();
            break;
        }
        case kOff: CloseHandle(ui::end_session(false)); break;
        case kRestart: CloseHandle(ui::end_session(true)); break;
    }
}

struct Key { UINT modifiers, vk; };
static const Key kKeys[] = {
    {MOD_ALT, VK_TAB}, {MOD_ALT | MOD_SHIFT, VK_TAB}, {MOD_WIN, VK_TAB}, {MOD_WIN, 'E'}, {MOD_WIN, 'R'}, {MOD_WIN, 'D'},
    {MOD_WIN, 'M'}, {MOD_WIN, 'S'}, {MOD_WIN, 'N'}, {MOD_WIN, VK_LEFT}, {MOD_WIN, VK_RIGHT}, {MOD_WIN, VK_UP},
    {MOD_WIN, VK_DOWN}, {MOD_CONTROL | MOD_SHIFT, VK_ESCAPE},
};

static void key(const Key &k) {
    if (k.vk == VK_TAB) return k.modifiers & MOD_WIN ? switcher::toggle() : switcher::step(k.modifiers & MOD_SHIFT);
    switch (k.vk) {
        case 'E': explorer(); break;
        case 'R': ui::run_dialog(g_window); break;
        case 'D':
        case 'M': show_desktop(); break;
        case 'S': start::toggle(); break;
        case 'N': tray::toggle_list(); break;
        case VK_ESCAPE: ui::open(L"taskmgr.exe"); break;
        default: snap(k.vk);
    }
}

static void click(Place p, POINT at) {
    switch (p.part) {
        case Part::Start: start::toggle(); break;
        case Part::Tasks: switcher::toggle(); break;
        case Part::Menu: ui::to_android(L"menu", L""); break;
        case Part::Desktop: show_desktop(); break;
        case Part::Status: activate_status(p.index, at); break;
        case Part::Clock: tray::toggle_list(); break;
        case Part::Overflow: tray::toggle_overflow(); break;
        case Part::Tray: tray::mouse(p.index, WM_LBUTTONUP, at); break;
        case Part::Window: {
            // The active window's button minimizes it.
            HWND w = g_buttons[p.index].window;
            if (w == g_active && !IsIconic(w)) {
                ShowWindowAsync(w, SW_MINIMIZE);
                g_active = nullptr;
            } else {
                bring(w);
            }
            break;
        }
        default: break;
    }
    changed();
}

// ---- messages -----------------------------------------------------------------------------------

// SHAppBarMessage: where the taskbar is. Docking other bars is not possible.
static LRESULT app_bar(const COPYDATASTRUCT &data) {
    struct Request {
        DWORD size, window;
        UINT callback, edge;
        RECT rect;
        LONGLONG param;
        DWORD message, above_message;  // a 32-bit program leaves what it had in memory above each of the three
        DWORD shared, above_shared;
        DWORD process, above_process;
    };
    if (data.cbData < sizeof(Request)) return FALSE;
    const auto &q = *static_cast<const Request *>(data.lpData);
    if (q.message != ABM_GETTASKBARPOS || !q.shared) return FALSE;
    // shlwapi exports these two without names.
    using Lock = void *(WINAPI *)(HANDLE, DWORD);
    using Unlock = BOOL(WINAPI *)(void *);
    HMODULE m = GetModuleHandleW(L"shlwapi.dll");
    auto lock = m ? reinterpret_cast<Lock>(reinterpret_cast<void *>(GetProcAddress(m, MAKEINTRESOURCEA(8)))) : nullptr;
    auto unlock = m ? reinterpret_cast<Unlock>(reinterpret_cast<void *>(GetProcAddress(m, MAKEINTRESOURCEA(9)))) : nullptr;
    if (!lock || !unlock) return FALSE;
    auto *out = static_cast<Request *>(lock(reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(q.shared)), q.process));
    if (!out) return FALSE;
    GetWindowRect(g_window, &out->rect);
    out->edge = ABE_BOTTOM;
    unlock(out);
    return TRUE;
}

// With another scale everything in a popup has another size. The one in front closes, as when another window comes to the front.
static void close_popup() {
    HWND front = GetForegroundWindow();
    if (GetWindowThreadProcessId(front, nullptr) == GetCurrentThreadId()) SendMessageW(front, WM_ACTIVATE, WA_INACTIVE, 0);
    start::hide();  // while the desktop starts, it would come to the front again
}

// The popups that are open go to their places on the screen as it is now. After place(): they go by the work area and the taskbar.
static void fit_popups() {
    GUITHREADINFO ours{sizeof ours};
    if (GetGUIThreadInfo(GetCurrentThreadId(), &ours) && ours.hwndMenuOwner) EndMenu();  // a menu of ours would stay where it is; EndMenu() ends anybody's
    start::fit();
    switcher::fit();
    tray::fit();
}

static LRESULT CALLBACK proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == g_shell_hook && msg) {
        if (wp == HSHELL_TASKMAN) {
            start::toggle();
        } else if (wp == HSHELL_FLASH) {
            for (Button &b : g_buttons)
                if (b.window == reinterpret_cast<HWND>(lp) && b.window != g_active) b.alert = true;
        }
        refresh();
        changed();
        return 0;
    }
    if (msg == look_message()) {
        ui::load_theme();
        if (g_edge != static_cast<int>(wp) || g_touch != static_cast<int>(lp)) {
            set_metrics(static_cast<int>(wp), static_cast<int>(lp));
            g_hover = {};
            no_tip_here();
            place();
        }
        fit_popups();
        changed();
        return 0;
    }
    POINT p = Canvas::pointer(w, lp);
    switch (msg) {
        case WM_PAINT: {
            PAINTSTRUCT ps;
            draw(BeginPaint(w, &ps));
            EndPaint(w, &ps);
            return 0;
        }
        case WM_ERASEBKGND: return 1;
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_TIMER:
            if (tray::tidy()) changed();
            look_again();
            tell_reach();
            files::look_at_drives();
            return 0;
        case WM_DISPLAYCHANGE: {
            const int before = px(96);
            g_hover = {};
            no_tip_here();  // the taskbar may come under the resting pointer
            ui::refresh_dpi();
            if (px(96) != before) close_popup();
            place();
            fit_popups();
            changed();
            wallpaper::fit(lp);
            return 0;
        }
        case WM_SETTINGCHANGE:
            // Programs started from now on get the variables an installer has added.
            if (lp && !lstrcmpiW(reinterpret_cast<const wchar_t*>(lp), L"Environment")) {
                using Regenerate = BOOL(WINAPI*)(void**, BOOL);
                void* env = nullptr;
                if (auto f = reinterpret_cast<Regenerate>(GetProcAddress(GetModuleHandleW(L"shell32.dll"), "RegenerateUserEnvironment")))
                    f(&env, TRUE);
            }
            if (wp == SPI_SETDESKWALLPAPER) wallpaper::paint();
            return 0;
        case WM_HOTKEY:
            if (wp < ARRAYSIZE(kKeys)) key(kKeys[wp]);
            return 0;
        case WM_COPYDATA: {
            const auto &data = *reinterpret_cast<COPYDATASTRUCT *>(lp);
            if (data.dwData == kStartProgram && data.lpData) {  // from the list in Android; does not wait for it
                programs::Program chosen{};
                chosen.path.assign(static_cast<const wchar_t *>(data.lpData), data.cbData / sizeof(wchar_t));
                programs::start(chosen);
                return TRUE;
            }
            return data.dwData == 0 ? app_bar(data) : tray::message(data);
        }
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN: {
            no_tip_here();
            Place at = place_at(p.x);
            p = Canvas::on_screen(w, p);
            if (at.part == Part::Tray) tray::mouse(at.index, msg, p);
            return 0;
        }
        case WM_LBUTTONUP: {
            Place at = place_at(p.x);
            p = Canvas::on_screen(w, p);
            click(at, p);
            return 0;
        }
        case WM_RBUTTONUP: {
            Place at = place_at(p.x);
            p = Canvas::on_screen(w, p);
            if (at.part == Part::Tray) tray::mouse(at.index, msg, p);
            else if (at.part == Part::Window) PostMessageW(g_buttons[at.index].window, 0x313, 0, MAKELPARAM(p.x, p.y));  // its own menu
            else menu(p);
            return 0;
        }
        case WM_MOUSEMOVE: {
            Place at = place_at(p.x);
            if (at.part == Part::Tray) {
                tray::mouse(at.index, msg, Canvas::on_screen(w, p));
            }
            if (!(at == g_hover)) {
                g_hover = at;
                if (GetMessagePos() != g_clicked_at) g_clicked = false;
                hide_tip();
                changed();
                TRACKMOUSEEVENT t{sizeof t, TME_LEAVE | TME_HOVER, w, 500};
                TrackMouseEvent(&t);
            }
            return 0;
        }
        case WM_MOUSEHOVER: show_tip_here(); return 0;
        case WM_MOUSELEAVE:
            g_hover = {};
            if (GetMessagePos() != g_clicked_at) g_clicked = false;
            hide_tip();
            changed();
            return 0;
        case WM_CLOSE: return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

static DWORD WINAPI run(void *) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    ui::init();
    Canvas::from_right = right_to_left();

    // Programs look for the taskbar by this class name.
    WNDCLASSEXW cls{};
    cls.cbSize = sizeof cls;
    cls.style = CS_DBLCLKS;
    cls.lpfnWndProc = proc;
    cls.hInstance = GetModuleHandleW(nullptr);
    cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    cls.lpszClassName = L"Shell_TrayWnd";
    RegisterClassExW(&cls);
    read_align();
    g_window = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, cls.lpszClassName, L"", WS_POPUP | WS_CLIPCHILDREN, 0,
                               0, 0, 0, nullptr, nullptr, cls.hInstance, nullptr);
    if (g_window) {
        // ITaskbarList::HrInit looks for this property, and installers with buttons on the taskbar end without it. The window takes their
        // messages and does nothing yet.
        cls.lpfnWndProc = DefWindowProcW;
        cls.lpszClassName = L"MSTaskListWClass";
        RegisterClassExW(&cls);
        SetPropW(g_window, L"TaskbandHWND", CreateWindowExW(0, cls.lpszClassName, L"", WS_CHILD, 0, 0, 0, 0, g_window, nullptr, cls.hInstance, nullptr));
        // The desktop asks on which screen the taskbar is. Without an answer Windows does not keep the places of the icons: they are lost with
        // Refresh, and go back when they are dragged.
        SetPropW(g_window, L"TaskbarMonitor", MonitorFromWindow(g_window, MONITOR_DEFAULTTOPRIMARY));
        g_tip = ui::popup(L"PntTip", DefWindowProcW, WS_EX_NOACTIVATE | WS_EX_TRANSPARENT);
        g_status = read_status();
        place();
        tray::init();
        switcher::init();
        start::init();
        g_shell_hook = RegisterWindowMessageW(L"SHELLHOOK");
        RegisterShellHookWindow(g_window);
        for (int i = 0; i < static_cast<int>(ARRAYSIZE(kKeys)); i++)
            RegisterHotKey(g_window, i, kKeys[i].modifiers | (kKeys[i].vk == VK_TAB ? 0 : MOD_NOREPEAT), kKeys[i].vk);
        SetTimer(g_window, kClock, 1000, nullptr);
        // Programs that run already put their icons here now.
        SendNotifyMessageW(HWND_BROADCAST, RegisterWindowMessageW(L"TaskbarCreated"), 0, 0);
    }
    SetEvent(g_ready);
    MSG msg;
    while (g_window && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}

bool start() {
    g_ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    HANDLE thread = CreateThread(nullptr, 0, run, nullptr, 0, nullptr);
    if (!thread) return false;
    CloseHandle(thread);
    WaitForSingleObject(g_ready, INFINITE);
    return g_window != nullptr;
}

HWND window() { return g_window; }

void set_desktop(HWND desktop) { g_desktop = desktop; }
HWND desktop() { return g_desktop; }

}
