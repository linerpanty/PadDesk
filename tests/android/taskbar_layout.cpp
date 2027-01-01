// c++ -std=c++20 tests/android/taskbar_layout.cpp -o build/taskbar_layout && build/taskbar_layout
#include "../../shell/taskbar_layout.hpp"

#include <cassert>

#ifdef NDEBUG
#error Run this test with assertions enabled.
#endif

using namespace taskbar;

static void check(int width, int dpi, int margin, bool center, int icons, int windows, int active, int statuses, int touch = 0) {
    const auto px = [dpi](int v) { return (v * dpi + 48) / 96; };
    Layout row(width, margin, statuses, icons, windows, active, center, px, touch);
    assert(row.edge >= 0 && row.end <= width && row.edge <= row.end);
    const int usable = row.end - row.edge, target = std::min(touch, usable / 13);
    assert(row.trayCount == std::min(icons, Layout::capacity(usable, statuses, px, touch)));
    assert(row.button >= target && row.icon >= target && (!row.statusCount || row.step >= target));
    assert(row.end - row.desktopLeft >= std::min(px(12), usable / 24));
    if (touch && usable >= px(320) && windows) assert(row.shown >= 1);
    if (Layout::capacity(usable, statuses, px) == 2) assert(row.trayCount == std::min(2, icons));
    int right = row.edge;
    auto button = [&](Place p) {
        const auto s = row.bounds(p);
        assert(right <= s.left && s.left <= s.right && s.right <= row.end);
        if (s.left < s.right) {
            assert(row.at(s.left) == p);
            assert(row.at(s.right - 1) == p);
        }
        right = s.right;
    };
    button({Part::Start});
    button({Part::Tasks});
    button({Part::Menu});
    for (int slot = 0; slot < row.shown; ++slot) {
        const int i = row.window(slot);
        assert(i >= 0 && i < windows && row.each >= std::max(px(36), target));
        button({Part::Window, i});
    }
    if (row.shown && active >= row.shown && active < windows) {
        assert(row.window(row.shown - 1) == active);
        const auto hidden = row.bounds({Part::Window, row.shown - 1});
        assert(hidden.left == hidden.right);
    }
    button({Part::Overflow});
    assert(row.trayCount <= 2 && row.trayCount <= icons);
    if (row.end - row.edge >= 8) assert((row.arrow < row.trayLeft) == (icons > row.trayCount));
    for (int i = 0; i < row.trayCount; ++i) button({Part::Tray, i});
    for (int i = 0; i < row.statusCount; ++i) button({Part::Status, i});
    button({Part::Clock});
    button({Part::Desktop});
    assert(right == row.end);
    if (row.end - row.edge >= 24) {
        assert(row.at(0).part == (row.first == row.edge ? Part::Start : Part::None));
        assert(row.at(width - 1).part == Part::Desktop);
    }
}

int main() {
    // The original 1504-wide tablet desktop, with two icons on the bar and two in the popup.
    for (int dpi : {96, 144, 192}) {
        const auto px = [dpi](int v) { return (v * dpi + 48) / 96; };
        Layout row(px(1504), 0, 3, 4, 5, 1, false, px);
        assert(row.button == px(46) && row.windowsLeft == px(142) && row.each == px(172));
        assert(row.arrow == px(1152) && row.trayLeft == px(1192));
        assert(row.statusLeft == px(1272) && row.clockLeft == px(1404) && row.desktopLeft == px(1492));
        assert(row.statusCount == 3 && row.step == px(44));

        // The target arrives in guest pixels and must not be scaled a second time.
        Layout tablet(px(1504), 0, 3, 4, 80, 79, false, px, px(72));
        assert(tablet.button == px(72) && tablet.step == px(72) && tablet.icon == px(72));
        assert(tablet.desktopLeft == px(1472) && tablet.statusLeft == px(1168));
        assert(tablet.trayCount == 2 && tablet.arrow == px(952));
        assert(tablet.shown == 10 && tablet.window(9) == 79);
    }
    // The clock can drop the date to leave one task and the overflow button reachable.
    const auto unit = [](int v) { return v; };
    Layout portrait(460, 0, 3, 8, 12, 11, true, unit, 48);
    assert(portrait.trayCount == 1 && portrait.desktopLeft - portrait.clockLeft == 76);
    assert(portrait.shown == 1 && portrait.window(0) == 11);
    Layout compact(420, 0, 3, 8, 12, 11, false, unit, 96);
    assert(compact.trayCount == 0 && compact.arrow < compact.trayLeft && compact.shown == 1);
    // Every physical width across the thresholds, including fractional DPI and centered alignment.
    for (int dpi : {96, 120, 144, 168, 213, 240, 336, 480}) {
        for (int width = 0; width <= 3840; ++width) {
            for (bool center : {false, true}) {
                check(width, dpi, 0, center, 0, 0, -1, 0);
                check(width, dpi, 7, center, 1, 1, 0, 2);
                check(width, dpi, 0, center, 2, 7, 0, 3);
                check(width, dpi, 26, center, 12, 1000, 999, 3);
                check(width, dpi, 13, center, 3, 50, -1, 0);
                check(width, dpi, 0, center, 0, 2, 1, 3, 48);
                check(width, dpi, 13, center, 1, 4, -1, 2, 72);
                check(width, dpi, 7, center, 2, 5, 3, 3, 96);
                check(width, dpi, 26, center, 12, 1000, 999, 3, 144);
                check(width, dpi, 0, center, 3, 50, 20, 0, 4096);
            }
        }
    }
}
