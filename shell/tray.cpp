#include "tray.hpp"

#include "taskbar.hpp"
#include "tray_layout.hpp"

#include <shellapi.h>
#include <windowsx.h>

#include <algorithm>
#include <string>
#include <vector>

using ui::px;

namespace tray {

// What Shell_NotifyIcon sends, whatever the size of the program's own structure: handles and all in
// 32 bits each.
struct Wire {
    DWORD signature, message;
    struct {
        DWORD size, window, id, flags, callback, icon;
        wchar_t tip[128];
        DWORD state, state_mask;
        wchar_t info[256];
        DWORD version;
        wchar_t title[64];
        DWORD info_flags;
        GUID guid;
        DWORD balloon_icon;
    } data;
};
static constexpr DWORD kSignature = 0x34753423;

// And Shell_NotifyIconGetRect, which asks for the size (2), then for the place (1).
struct Where {
    DWORD signature, what, size, unused, window, id;
    GUID guid;
};

struct Icon {
    HWND window;
    UINT id, callback, version;
    GUID guid;
    HICON icon;
    std::wstring tip;
    bool hidden;
    ULONGLONG registration;
};
static ULONGLONG g_serial;
static std::vector<Icon> g_icons;

struct Note {
    std::wstring title, text;
    SYSTEMTIME at;
    HICON icon;
    ULONGLONG registration, serial;
};
static std::vector<Note> g_notes;  // the newest last
static int g_unread;

static HWND g_toast, g_list, g_overflow;
static bool g_list_shown, g_overflow_shown;
static int g_shown_ms;
static ULONGLONG g_toast_opened;
static bool g_toast_there, g_toast_sliding;  // drawn at its place; the timer is the fast one
static constexpr UINT_PTR kTick = 1;

static std::vector<int> visible() {
    std::vector<int> out;
    for (size_t i = 0; i < g_icons.size(); i++)
        if (!g_icons[i].hidden && g_icons[i].icon) out.push_back(static_cast<int>(i));
    return out;
}

static bool same(const Icon &i, HWND window, UINT id, const GUID &guid) {
    if (!IsEqualGUID(guid, GUID{})) return IsEqualGUID(i.guid, guid);
    return i.window == window && i.id == id && IsEqualGUID(i.guid, GUID{});
}

// To the program, in the form its version of the interface wants.
static void tell(const Icon &i, UINT msg, POINT at) {
    if (!i.callback) return;
    if (i.version >= NOTIFYICON_VERSION_4) SendNotifyMessageW(i.window, i.callback, MAKEWPARAM(at.x, at.y), MAKELPARAM(msg, i.id));
    else SendNotifyMessageW(i.window, i.callback, i.id, msg);
}

static void tell_about(const Note &n, UINT msg) {
    for (const Icon &i : g_icons)
        if (i.registration == n.registration && i.callback && IsWindow(i.window)) {
            tell(i, msg, {0, 0});
            return;
        }
}

// ---- notifications ------------------------------------------------------------------------------

static int text_height(const wchar_t *text, int width) {
    HDC dc = GetDC(nullptr);
    HGDIOBJ old = SelectObject(dc, ui::font(12));
    RECT r{0, 0, width, 0};
    DrawTextW(dc, text, -1, &r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(dc, old);
    ReleaseDC(nullptr, dc);
    return std::min<int>(r.bottom, px(80));
}

static int note_height(const Note &n, int width) { return px(44) + text_height(n.text.c_str(), width - px(64)) + px(12); }

static void draw_note(Canvas &c, const Note &n, const RECT &r) {
    c.icon(n.icon, r.left + px(16), r.top + px(16), px(24));
    c.text(n.title.c_str(), {r.left + px(52), r.top + px(12), r.right - px(60), r.top + px(36)}, ui::kText, ui::font(13, true));
    c.text(n.text.c_str(), {r.left + px(52), r.top + px(40), r.right - px(12), r.bottom - px(8)}, ui::kFaint, ui::font(12), DT_WORDBREAK);
}

// How far a notification still is from its place, in steps: by the time, not by the ticks, so that it does not stop half way while the taskbar has other work.
static constexpr int kToastSteps = 4, kToastStep = 15;
static int toast_step() {
    return std::max(0, kToastSteps - static_cast<int>(std::min<ULONGLONG>((GetTickCount64() - g_toast_opened) / kToastStep, kToastSteps)));
}

static void draw_toast() {
    if (g_notes.empty()) return;
    const Note &n = g_notes.back();
    RECT work = ui::work_area();
    int w = std::max<int>(1, std::min<int>(px(360), work.right - work.left - px(24)));
    int h = std::max(note_height(n, w), px(64));
    Canvas c(w, h);
    c.fill({0, 0, w, h}, ui::kPanel);
    draw_note(c, n, {0, 0, w, h});
    c.symbol(0xE711, {w - px(36), px(8), w - px(8), px(36)}, ui::kFaint, 10);
    c.panel(px(8), ui::kBorder);
    const int step = toast_step();
    c.show(g_toast, work.right - px(12) - w + step * px(24), work.bottom - px(12) - h, 255 - step * 50);
    g_toast_there = !step;
}

static void end_toast() {
    KillTimer(g_toast, kTick);
    ShowWindow(g_toast, SW_HIDE);
}

static void dismiss(const Icon &i) {
    if (g_notes.empty()) return;
    const Note &n = g_notes.back();
    if (i.registration == n.registration) end_toast();
}

static LRESULT CALLBACK toast_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_TIMER:
            if (!g_toast_there) draw_toast();  // it comes in from the side
            if (!g_toast_there) return 0;
            if (g_toast_sliding) {
                g_toast_sliding = false;
                SetTimer(w, kTick, 250, nullptr);
            } else if ((g_shown_ms += 250) >= 6000) {
                end_toast();
                if (!g_notes.empty()) tell_about(g_notes.back(), NIN_BALLOONTIMEOUT);
            }
            return 0;
        case WM_MOUSEMOVE: g_shown_ms = 0; return 0;
        case WM_LBUTTONUP: {
            RECT r;
            GetClientRect(w, &r);
            const POINT p = Canvas::pointer(w, lp);
            bool closed = p.x > r.right - px(40) && p.y < px(40);
            end_toast();
            if (!g_notes.empty()) {
                Note n = std::move(g_notes.back());
                g_notes.pop_back();
                if (n.icon) DestroyIcon(n.icon);
                tell_about(n, closed ? NIN_BALLOONTIMEOUT : NIN_BALLOONUSERCLICK);
                if (g_unread > 0) --g_unread;
                taskbar::changed();
            }
            return 0;
        }
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_CLOSE: return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

static void notify(const Icon &i, const wchar_t *title, const wchar_t *text, DWORD flags, HICON balloon) {
    if (g_notes.size() >= NotificationList::limit) {
        DestroyIcon(g_notes.front().icon);
        g_notes.erase(g_notes.begin());
    }
    static const PCWSTR kinds[] = {nullptr, IDI_INFORMATION, IDI_WARNING, IDI_ERROR};
    UINT kind = flags & NIIF_ICON_MASK;
    HICON icon = kind == NIIF_USER && balloon ? balloon : kind >= 1 && kind <= 3 ? LoadIconW(nullptr, kinds[kind]) : i.icon;
    Note n{title, text, {}, CopyIcon(icon ? icon : i.icon), i.registration, ++g_serial};
    GetLocalTime(&n.at);
    g_notes.push_back(n);
    if (g_list_shown) return refresh_list();  // already in view
    g_unread = std::min(g_unread + 1, static_cast<int>(g_notes.size()));
    g_toast_opened = GetTickCount64();
    g_toast_sliding = true;
    g_shown_ms = 0;
    draw_toast();
    ShowWindow(g_toast, SW_SHOWNOACTIVATE);
    SetTimer(g_toast, kTick, kToastStep, nullptr);
    tell(i, NIN_BALLOONSHOW, {0, 0});
    taskbar::changed();
}

// ---- the list of them ---------------------------------------------------------------------------

static NotificationList g_cards;
static ULONGLONG g_pressed;

static Note &recent(int index) {
    return g_notes[g_notes.size() - 1 - index];
}

static void draw_list() {
    RECT work = ui::work_area();
    const int inset = std::min<int>({px(12), (work.right - work.left) / 10, (work.bottom - work.top) / 10});
    const int w = std::max<int>(1, std::min<int>(px(380), work.right - work.left - 2 * inset));
    const int most = std::max<int>(1, work.bottom - work.top - 2 * inset);
    g_cards = NotificationList(most, taskbar::has_status(), static_cast<int>(g_notes.size()), g_cards.page,
                               px, taskbar::touch_target(), [w](int i) { return note_height(recent(i), w - px(16)); });
    const int h = g_cards.height, header = g_cards.header, bottom = header + g_cards.status;
    Canvas c(w, h);
    c.fill({0, 0, w, h}, ui::kPanel);
    if (header) {
        c.text(ui::word(ui::Word::Notifications), {px(20), 0, w - header, header}, ui::kText, ui::font(13, true));
        if (!g_notes.empty()) c.symbol(0xE74D, {w - header, 0, w, header}, ui::kText, 14);
    }
    if (g_cards.status) taskbar::draw_status(c, {0, header, w, bottom});
    if (g_notes.empty() && h - bottom >= px(28))
        c.text(ui::word(ui::Word::NoNotifications), {0, bottom, w, h - px(8)}, ui::kFaint, ui::font(12), DT_CENTER);
    for (int i = g_cards.first; i < g_cards.last; ++i) {
        const Note &n = recent(i);
        RECT r{px(8), g_cards.top[i], w - px(8), g_cards.bottom[i]};
        c.round(r, px(6), ui::kHover);
        draw_note(c, n, r);
        wchar_t time[20];
        GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, &n.at, nullptr, time, 20);
        c.text(time, {r.right - px(64), r.top + px(12), r.right - px(12), r.top + px(36)}, ui::kFaint, ui::font(11), DT_RIGHT);
    }
    if (g_cards.pages > 1) {
        const int y = g_cards.footer;
        c.symbol(0xE70E, {0, y, w / 2, h}, g_cards.page ? ui::kText : ui::kFaint, 12);
        c.symbol(0xE70D, {w / 2, y, w, h}, g_cards.page + 1 < g_cards.pages ? ui::kText : ui::kFaint, 12);
    }
    c.panel(px(8), ui::kBorder);
    c.show(g_list, work.right - inset - w, work.bottom - inset - h);
}

static void turn_list(int direction) {
    const int next = g_cards.page + direction;
    if (!direction || next < 0 || next >= g_cards.pages) return;
    g_cards.page = next;
    g_pressed = 0;
    draw_list();
}

void refresh_list() {
    if (g_list_shown) draw_list();
}

static void hide_list() {
    g_list_shown = false;
    g_pressed = 0;
    ShowWindow(g_list, SW_HIDE);
}

static LRESULT CALLBACK list_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_ACTIVATE:
            if (LOWORD(wp) == WA_INACTIVE) hide_list();
            return 0;
        case WM_KEYDOWN:
            if (wp == VK_ESCAPE) hide_list();
            if (wp == VK_PRIOR || wp == VK_UP) turn_list(-1);
            if (wp == VK_NEXT || wp == VK_DOWN) turn_list(1);
            return 0;
        case WM_MOUSEWHEEL:
            turn_list(GET_WHEEL_DELTA_WPARAM(wp) > 0 ? -1 : 1);
            return 0;
        case WM_LBUTTONDOWN: {
            const POINT p = Canvas::pointer(w, lp);
            const int card = g_cards.card(p.y);
            g_pressed = card >= 0 ? recent(card).serial : 0;
            return 0;
        }
        case WM_LBUTTONUP: {
            RECT r;
            GetClientRect(w, &r);
            const POINT p = Canvas::pointer(w, lp);
            const ULONGLONG pressed = g_pressed;
            g_pressed = 0;
            if (pressed) {
                // A new message or a resize may have moved another card under the finger.
                const int card = g_cards.card(p.y);
                if (card < 0 || p.x < px(8) || p.x >= r.right - px(8) || recent(card).serial != pressed) return 0;
                Note note = std::move(recent(card));
                g_notes.erase(g_notes.end() - 1 - card);
                if (note.icon) DestroyIcon(note.icon);
                hide_list();
                tell_about(note, NIN_BALLOONUSERCLICK);
            } else if (p.y >= g_cards.header && p.y < g_cards.header + g_cards.status) {
                const int i = StatusRow(r.right, taskbar::status_count(), px, taskbar::touch_target()).at(p.x);
                if (i >= 0) {
                    taskbar::activate_status(i, Canvas::on_screen(w, p));
                    hide_list();
                }
            } else if (!g_notes.empty() && p.x >= r.right - g_cards.header && p.y < g_cards.header) {
                end_toast();
                g_unread = 0;
                for (Note &n : g_notes) DestroyIcon(n.icon);
                g_notes.clear();
                draw_list();
                taskbar::changed();
            } else {
                turn_list(g_cards.turn(p.x, p.y, r.right));
            }
            return 0;
        }
        case WM_CLOSE: hide_list(); return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

void toggle_list() {
    if (g_list_shown) return hide_list();
    g_list_shown = true;
    g_cards.page = 0;
    g_unread = 0;
    end_toast();
    draw_list();
    ShowWindow(g_list, SW_SHOW);
    SetForegroundWindow(g_list);
    taskbar::changed();
}

int unread() { return g_unread; }

// ---- the icons behind the arrow -----------------------------------------------------------------

static OverflowGrid g_grid;
static int g_hover = -1;  // among all icons
static bool g_clicked;    // as on the taskbar: no tip then
static DWORD g_clicked_at;

bool overflow_shown() { return g_overflow_shown; }

static RECT cell(int i) {
    const int x = g_grid.left(i), y = g_grid.top(i);
    return {x, y, x + g_grid.dx, y + g_grid.dy};
}

static void hide_overflow() {
    g_overflow_shown = false;
    g_hover = -1;
    taskbar::hide_tip();
    ShowWindow(g_overflow, SW_HIDE);
    taskbar::changed();
}

static void draw_overflow() {
    const auto all = visible();
    const int total = static_cast<int>(all.size()), bar = taskbar::tray_slots();
    if (total <= bar) return hide_overflow();
    const RECT work = ui::work_area();
    g_grid = OverflowGrid(work.right - work.left, work.bottom - work.top, bar, total, g_grid.page, px, taskbar::touch_target());
    const int w = g_grid.width, h = g_grid.height, side = std::min({std::clamp(taskbar::touch_target() * 3 / 8, px(16), px(24)), g_grid.dx, g_grid.dy});
    Canvas c(w, h);
    c.fill({0, 0, w, h}, ui::kPanel);
    for (int i = g_grid.first; i < g_grid.last; i++) {
        RECT r = cell(i);
        if (i == g_hover) c.round({r.left + px(2), r.top + px(2), r.right - px(2), r.bottom - px(2)}, px(4), ui::kHover);
        c.icon(g_icons[all[i]].icon, (r.left + r.right - side) / 2, (r.top + r.bottom - side) / 2, side);
    }
    if (g_grid.pages > 1) {
        const int y = g_grid.footer;
        c.fill({g_grid.pad, y, w - g_grid.pad, y + 1}, ui::kBorder);
        c.symbol(0xE70E, {0, y, w / 2, h}, g_grid.page ? ui::kText : ui::kFaint, 12);
        c.symbol(0xE70D, {w / 2, y, w, h}, g_grid.page + 1 < g_grid.pages ? ui::kText : ui::kFaint, 12);
    }
    c.panel(px(8), ui::kBorder);
    const int left = work.left + g_grid.inset, right = std::max<int>(left, work.right - g_grid.inset - w);
    c.show(g_overflow, std::clamp(taskbar::arrow() - w / 2, left, right), work.bottom - g_grid.inset - h);
}

static void turn_page(int delta) {
    if (!delta || g_grid.page + delta < 0 || g_grid.page + delta >= g_grid.pages) return;
    g_grid.page += delta;
    g_hover = -1;
    taskbar::hide_tip();
    draw_overflow();
}

static LRESULT CALLBACK overflow_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    const POINT p = Canvas::pointer(w, lp);
    switch (msg) {
        case WM_ACTIVATE:
            if (LOWORD(wp) == WA_INACTIVE && g_overflow_shown) hide_overflow();
            return 0;
        case WM_KEYDOWN:
            if (wp == VK_ESCAPE) hide_overflow();
            if (wp == VK_PRIOR || wp == VK_UP) turn_page(-1);
            if (wp == VK_NEXT || wp == VK_DOWN) turn_page(1);
            return 0;
        case WM_MOUSEWHEEL:
            turn_page(GET_WHEEL_DELTA_WPARAM(wp) > 0 ? -1 : 1);
            return 0;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN:
            taskbar::hide_tip();
            g_clicked = true;
            g_clicked_at = GetMessagePos();
            [[fallthrough]];
        case WM_LBUTTONUP:
        case WM_RBUTTONUP: {
            if (msg == WM_LBUTTONUP) {
                const int delta = g_grid.turn(p.x, p.y);
                if (delta) {
                    turn_page(delta);
                    return 0;
                }
            }
            mouse(g_grid.at(p.x, p.y), msg, Canvas::on_screen(w, p));
            return 0;
        }
        case WM_MOUSEMOVE: {
            const int at = g_grid.at(p.x, p.y);
            mouse(at, msg, Canvas::on_screen(w, p));
            if (at != g_hover) {
                g_hover = at;
                if (GetMessagePos() != g_clicked_at) g_clicked = false;
                taskbar::hide_tip();
                draw_overflow();
                TRACKMOUSEEVENT t{sizeof t, TME_LEAVE | TME_HOVER, w, 500};
                TrackMouseEvent(&t);
            }
            return 0;
        }
        case WM_MOUSEHOVER:
            if (!g_clicked && g_grid.shown(g_hover)) {
                const RECT r = cell(g_hover);
                const POINT at = Canvas::on_screen(w, {(r.left + r.right) / 2, r.top});
                taskbar::show_tip(tip(g_hover), at.x, at.y);
            }
            return 0;
        case WM_MOUSELEAVE:
            g_hover = -1;
            if (GetMessagePos() != g_clicked_at) g_clicked = false;
            taskbar::hide_tip();
            if (g_overflow_shown) draw_overflow();
            return 0;
        case WM_CLOSE: hide_overflow(); return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

void toggle_overflow() {
    if (g_overflow_shown) return hide_overflow();
    g_overflow_shown = true;
    g_grid.page = 0;
    draw_overflow();
    if (!g_overflow_shown) return;
    ShowWindow(g_overflow, SW_SHOW);
    SetForegroundWindow(g_overflow);
}

// On the screen; behind the arrow only while they are shown there.
static RECT place_of(int i) {
    if (!g_overflow_shown || !g_grid.shown(i)) return taskbar::tray_rect(i);
    RECT r = cell(i), all;
    GetClientRect(g_overflow, &all);
    if (Canvas::from_right) r = {all.right - r.right, r.top, all.right - r.left, r.bottom};
    MapWindowPoints(g_overflow, nullptr, reinterpret_cast<POINT *>(&r), 2);
    return r;
}

// ---- icons --------------------------------------------------------------------------------------

static HWND wide(DWORD h) { return reinterpret_cast<HWND>(static_cast<LONG_PTR>(static_cast<LONG>(h))); }
static HICON wide_icon(DWORD h) { return reinterpret_cast<HICON>(static_cast<LONG_PTR>(static_cast<LONG>(h))); }

static LRESULT change(const Wire &m) {
    const auto &d = m.data;
    GUID guid = d.flags & NIF_GUID ? d.guid : GUID{};
    auto it = std::find_if(g_icons.begin(), g_icons.end(), [&](const Icon &i) { return same(i, wide(d.window), d.id, guid); });
    const bool adding = m.message == NIM_ADD;
    if (adding ? it != g_icons.end() : it == g_icons.end()) return FALSE;
    // Copy before changing anything. A bad handle must not reserve the identifier or replace a good icon.
    HICON next = nullptr;
    if ((adding || m.message == NIM_MODIFY) && (d.flags & NIF_ICON) && d.icon) {
        next = CopyIcon(wide_icon(d.icon));
        if (!next) return FALSE;
    }
    if (adding) {
        g_icons.push_back({wide(d.window), d.id, 0, 0, guid, nullptr, L"", false, ++g_serial});
        it = g_icons.end() - 1;
    }
    switch (m.message) {
        case NIM_DELETE:
            dismiss(*it);
            if (it->icon) DestroyIcon(it->icon);
            g_icons.erase(it);
            break;
        case NIM_SETVERSION: it->version = d.version; return TRUE;
        case NIM_ADD:
        case NIM_MODIFY: {
            const bool was_visible = !it->hidden && it->icon;
            if (d.flags & NIF_MESSAGE) it->callback = d.callback;
            if (d.flags & NIF_ICON) {
                if (it->icon) DestroyIcon(it->icon);
                it->icon = next;
            }
            if (d.flags & NIF_TIP) it->tip.assign(d.tip, wcsnlen(d.tip, 128));
            if ((d.flags & NIF_STATE) && (d.state_mask & NIS_HIDDEN)) it->hidden = d.state & NIS_HIDDEN;
            const bool shown = !it->hidden && it->icon;
            // A new icon can have the same handle. Tips and callbacks never change its pixels.
            const bool redraw = adding || shown != was_visible || (shown && (d.flags & NIF_ICON));
            if (d.flags & NIF_INFO) {
                std::wstring title(d.title, wcsnlen(d.title, 64)), text(d.info, wcsnlen(d.info, 256));
                if (!text.empty()) notify(*it, title.c_str(), text.c_str(), d.info_flags, wide_icon(d.balloon_icon));
                else dismiss(*it);
            }
            if (!redraw) return TRUE;
            break;
        }
        case NIM_SETFOCUS: return TRUE;
        default: return FALSE;
    }
    if (g_overflow_shown) draw_overflow();
    taskbar::changed();
    return TRUE;
}

LRESULT message(const COPYDATASTRUCT &data) {
    if (!data.lpData) return FALSE;
    if (data.dwData == 1 && data.cbData >= sizeof(DWORD) * 8) {
        Wire m{};
        memcpy(&m, data.lpData, std::min<size_t>(data.cbData, sizeof m));
        return m.signature == kSignature ? change(m) : FALSE;
    }
    if (data.dwData == 3 && data.cbData >= sizeof(Where)) {
        const auto &q = *static_cast<const Where *>(data.lpData);
        std::vector<int> all = visible();
        for (size_t i = 0; i < all.size(); i++)
            if (same(g_icons[all[i]], wide(q.window), q.id, q.guid)) {
                RECT r = place_of(static_cast<int>(i));
                return q.what == 1 ? MAKELPARAM(r.left, r.top) : MAKELPARAM(r.right - r.left, r.bottom - r.top);
            }
    }
    return FALSE;
}

bool tidy() {
    size_t before = g_icons.size();
    std::erase_if(g_icons, [](const Icon &i) {
        if (IsWindow(i.window)) return false;
        dismiss(i);
        if (i.icon) DestroyIcon(i.icon);
        return true;
    });
    if (g_icons.size() == before) return false;
    if (g_overflow_shown) draw_overflow();
    return true;
}

int count() {
    return static_cast<int>(std::count_if(g_icons.begin(), g_icons.end(), [](const Icon &i) {
        return !i.hidden && i.icon;
    }));
}

// Mouse input can arrive after an icon has disappeared. Avoid allocating a list on every move.
static const Icon *visible_at(int n) {
    if (n < 0) return nullptr;
    for (const Icon &i : g_icons)
        if (!i.hidden && i.icon && n-- == 0) return &i;
    return nullptr;
}

HICON icon(int i) {
    const Icon *p = visible_at(i);
    return p ? p->icon : nullptr;
}

const wchar_t *tip(int i) {
    const Icon *p = visible_at(i);
    return p ? p->tip.c_str() : L"";
}

void mouse(int n, UINT msg, POINT at) {
    const Icon *p = visible_at(n);
    if (!p) return;
    const Icon i = *p;
    // Its menu may only come to the front if it is allowed to.
    if (msg == WM_RBUTTONUP || msg == WM_LBUTTONUP) AllowSetForegroundWindow(ASFW_ANY);
    tell(i, msg, at);
    if (i.version >= NOTIFYICON_VERSION) {
        if (msg == WM_LBUTTONUP) tell(i, NIN_SELECT, at);
        if (msg == WM_RBUTTONUP) tell(i, WM_CONTEXTMENU, at);
    }
}

void fit() {
    if (IsWindowVisible(g_toast)) draw_toast();
    refresh_list();
    if (!g_overflow_shown) return;
    g_hover = -1;  // another icon may be under the resting pointer, on another page
    g_clicked = true;
    g_clicked_at = GetMessagePos();
    taskbar::hide_tip();
    draw_overflow();  // or closes it, where the taskbar has room for all icons now
}

void init() {
    g_toast = ui::popup(L"PntToast", toast_proc, WS_EX_NOACTIVATE);
    g_list = ui::popup(L"PntNotifications", list_proc);
    g_overflow = ui::popup(L"PntHiddenIcons", overflow_proc);
    SetClassLongPtrW(g_overflow, GCL_STYLE, CS_DBLCLKS);  // many programs open at a double click
}

}
