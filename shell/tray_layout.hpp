#pragma once

#include <algorithm>

namespace tray {

// The notification list is also the way to reach the system buttons on a narrow taskbar.
struct StatusRow {
    int count, start, network, step;
    bool compact;

    StatusRow(int width, int statuses, auto px, int touch = 0) : count(statuses) {
        network = std::max(px(42), touch);
        step = std::max(px(82), touch);
        compact = width < network + (count - 1) * step;
        if (compact) network = step = std::min(std::max(px(56), touch), width / std::max(1, count));
        start = (width - network - (count - 1) * step) / 2;
    }

    int left(int i) const { return i ? start + network + (i - 1) * step : start; }
    int right(int i) const { return left(i + 1); }
    int at(int x) const {
        for (int i = 0; i < count; ++i)
            if (left(i) <= x && x < right(i)) return i;
        return -1;
    }
};

// Cards are ordered newest first. Use the same geometry for hit testing and drawing.
// Fit whole cards on each page whenever possible, even with a keyboard on screen.
struct NotificationList {
    static constexpr int limit = 20;
    int header = 0, status = 0, height = 0, footer = 0;
    int page = 0, pages = 1, first = 0, last = 0;
    int top[limit]{}, bottom[limit]{};

    NotificationList() = default;
    NotificationList(int available, bool hasStatus, int count, int requested, auto px, int touch, auto measure) {
        const int most = std::max(1, available);
        count = std::clamp(count, 0, limit);
        const int target = std::max(px(40), touch);
        status = hasStatus ? std::min(target, count ? most / 3 : most) : 0;
        header = std::min(std::max(px(44), touch), count ? (most - status) / 2 : most - status);
        int start = header + status;
        if (!count) {
            height = footer = std::min(most, start + px(68));
            return;
        }
        const int space = most - start;
        const int gap = std::min(px(8), space / 10);
        int sizes[limit]{}, total = 0;
        for (int i = 0; i < count; ++i) {
            sizes[i] = std::max(target, measure(i)) + gap;
            total += sizes[i];
        }
        const int arrows = total > space && count > 1 ? std::min(target, space / 3) : 0;
        const int room = space - arrows;
        int offsets[limit + 1]{}, used = 0;
        for (int i = 0; i < count; ++i) {
            const int size = std::min(room, sizes[i]);
            if (used + size > room) {
                offsets[pages++] = i;
                used = 0;
            }
            top[i] = start + used + gap / 2;
            used += size;
            bottom[i] = start + used - (gap - gap / 2);
        }
        offsets[pages] = count;
        page = std::clamp(requested, 0, pages - 1);
        first = offsets[page];
        last = offsets[page + 1];
        height = pages == 1 ? start + used : most;
        footer = pages == 1 ? height : height - arrows;
    }

    int card(int y) const {
        for (int i = first; i < last; ++i)
            if (y >= top[i] && y < bottom[i]) return i;
        return -1;
    }
    int turn(int x, int y, int width) const {
        return y >= footer && y < height && x >= 0 && x < width ? (x < width / 2 ? -1 : 1) : 0;
    }
};

// Indices include the icons already on the bar. Keep the last page the same size,
// so the two page buttons stay under the finger when moving through a long list.
struct OverflowGrid {
    int inset, pad, width, height, columns, dx, dy, footer, first, last, pages, page = 0;

    OverflowGrid() = default;
    OverflowGrid(int w, int h, int onBar, int total, int requested, auto px, int touch = 0) {
        const int n = total - onBar;  // only created when the popup has icons
        inset = std::min({px(12), w / 12, h / 12});
        pad = std::min({px(8), w / 10, h / 10});
        const int wide = std::max(1, w - 2 * (inset + pad)), tall = std::max(1, h - 2 * (inset + pad));
        const int target = std::max(px(40), touch);
        dx = std::min(target, wide);
        columns = std::min({n, 5, wide / dx});
        int rows = std::min(1 + (n - 1) / columns, std::max(1, tall / target));
        const int buttons = rows * columns < n ? std::min(std::max(px(36), touch), tall / 2) : 0;
        if (buttons) rows = std::max(1, (tall - buttons) / target);
        dy = std::min(target, tall - buttons);
        width = 2 * pad + columns * dx;
        footer = pad + rows * dy;
        height = footer + buttons + pad;
        const int capacity = rows * columns;
        pages = 1 + (n - 1) / capacity;
        page = std::clamp(requested, 0, pages - 1);
        first = onBar + page * capacity;
        last = first + std::min(capacity, total - first);
    }

    bool shown(int i) const { return first <= i && i < last; }
    int left(int i) const { return pad + (i - first) % columns * dx; }
    int top(int i) const { return pad + (i - first) / columns * dy; }
    int at(int x, int y) const {
        if (x < pad || x >= width - pad || y < pad || y >= footer) return -1;
        const int i = first + (y - pad) / dy * columns + (x - pad) / dx;
        return shown(i) ? i : -1;
    }
    int turn(int x, int y) const {
        if (pages <= 1 || y < footer || y >= height || x < 0 || x >= width) return 0;
        return x < width / 2 ? -1 : 1;
    }
};

}  // namespace tray
