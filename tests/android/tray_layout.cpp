// c++ -std=c++20 tests/android/tray_layout.cpp -o build/tray_layout && build/tray_layout
#include "../../shell/tray_layout.hpp"

#include <cassert>

#ifdef NDEBUG
#error Run this test with assertions enabled.
#endif

using namespace tray;

static void check_grid(int width, int height, int bar, int hidden, auto px) {
    const int total = bar + hidden;
    const OverflowGrid first(width, height, bar, total, -1, px);
    assert(first.page == 0 && first.first == bar && first.pages >= 1);
    assert(first.width + 2 * first.inset <= width && first.height + 2 * first.inset <= height);
    assert(first.columns >= 1 && first.columns <= 5 && first.dx > 0 && first.dy > 0);
    int next = bar;
    for (int page = 0; page < first.pages; ++page) {
        const OverflowGrid g(width, height, bar, total, page, px);
        assert(g.page == page && g.first == next && g.last > next && g.last <= total);
        assert(g.width == first.width && g.height == first.height && g.footer == first.footer);
        assert(!g.shown(next - 1) && !g.shown(g.last));
        for (; next < g.last; ++next) {
            const int x = g.left(next), y = g.top(next);
            assert(g.shown(next) && x >= 0 && x + g.dx <= g.width && y >= 0 && y + g.dy <= g.footer);
            assert(g.at(x, y) == next && g.at(x + g.dx - 1, y + g.dy - 1) == next);
            assert(g.turn(x, y) == 0);
        }
        // Empty cells, the popup margin and the page controls never dispatch a click to an application.
        assert(g.at(g.left(next), g.top(next)) == -1);
        assert(g.at(g.width, g.pad) == -1 && g.at(g.pad, -1) == -1 && g.at(g.pad, g.footer) == -1);
        assert(g.turn(0, g.footer) == (g.pages > 1 ? -1 : 0));
        assert(g.turn(g.width - 1, g.footer) == (g.pages > 1 ? 1 : 0));
    }
    assert(next == total);
    const OverflowGrid removed(width, height, bar, bar + 1, first.pages - 1, px);
    assert(removed.page == 0 && removed.shown(bar));  // other icons disappeared while the last page was open
}

static void check_notes(int available, int n, int touch, bool status, auto px) {
    const auto measure = [&](int index) { return px(68 + (index * 23) % 64); };
    const NotificationList notes(available, status, n, -1, px, touch, measure);
    assert(notes.height > 0 && notes.height <= available && notes.page == 0 && notes.pages >= 1);
    assert(!n || notes.last > 0);
    int next = 0;
    for (int p = 0; p < notes.pages; ++p) {
        const NotificationList list(available, status, n, p, px, touch, measure);
        assert(list.height == notes.height && list.page == p && list.first == next && list.last <= n);
        assert(list.header >= 0 && list.status >= 0 && (status || !list.status));
        assert(list.card(-1) == -1 && list.card(list.footer) == -1 && list.card(list.height) == -1);
        int bottom = list.header + list.status;
        for (; next < list.last; ++next) {
            assert(list.top[next] >= bottom && list.bottom[next] > list.top[next]);
            assert(list.card(list.top[next]) == next && list.card(list.bottom[next] - 1) == next);
            assert(list.turn(0, list.top[next], 180) == 0);
            bottom = list.bottom[next];
        }
        assert(bottom <= list.footer && list.footer <= list.height);
        assert(list.turn(0, list.footer, 180) == (list.pages > 1 ? -1 : 0));
        assert(list.turn(179, list.footer, 180) == (list.pages > 1 ? 1 : 0));
        assert(list.turn(180, list.footer, 180) == 0);
    }
    assert(next == n && NotificationList(available, status, 0, 10, px, touch, measure).page == 0);
}

int main() {
    for (int dpi : {96, 120, 144, 168, 192, 213, 288, 336, 480}) {
        const auto px = [dpi](int v) { return (v * dpi + 48) / 96; };
        for (int height : {48, 72, 168, 240, 400, 720, 1280, 1550, 2400, 3840})
            for (int n = 0; n <= NotificationList::limit; ++n)
                for (int touch : {0, 48, 102, 256})
                    for (bool status : {false, true})
                        check_notes(height, n, touch, status, px);
        for (int width = 3; width <= px(380); ++width) {
            for (int n : {0, 2, 3}) {
                StatusRow row(width, n, px);
                assert(row.count == n && row.at(-1) == -1 && row.at(width) == -1);
                for (int i = 0; i < n; ++i) {
                    assert(row.left(i) >= 0 && row.right(i) <= width && row.right(i) > row.left(i));
                    assert(row.at(row.left(i)) == i && row.at(row.right(i) - 1) == i);
                    if (i && !row.compact) assert(row.right(i) - row.left(i) >= px(70));
                }
            }
        }
        for (int width : {72, 160, 319, 320, 321, 640, 800, 1280, 1504, 2560})
            for (int height : {48, 96, 150, 152, 240, 384, 800, 1600})
                for (int bar : {0, 2})
                    for (int hidden : {1, 2, 4, 5, 6, 9, 31, 87, 501})
                        check_grid(width, height, bar, hidden, px);
    }
    const auto px = [](int v) { return v; };
    const OverflowGrid normal(1504, 800, 2, 4, 0, px);
    assert(normal.width == 96 && normal.height == 56 && normal.pages == 1);
    const OverflowGrid narrow(160, 76, 0, 4, 0, px);
    assert(narrow.columns < 5 && narrow.pages > 1);
    const OverflowGrid touch(2256, 1308, 2, 128, 0, px, 102);
    assert(touch.dx == 102 && touch.dy == 102 && touch.pages > 1 && touch.height <= 1308);
    const StatusRow buttons(570, 3, px, 102);
    assert(!buttons.compact && buttons.step == 102 && buttons.network == 102);
    assert(StatusRow(136, 3, px).compact);
    assert(!StatusRow(380, 3, px).compact);
}
