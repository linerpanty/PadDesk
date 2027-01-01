// Horizontal bounds in taskbar client pixels. Painting, tapping and Shell_NotifyIconGetRect
// use the same intervals. Canvas mirrors them at the screen boundary in RTL locales.
#pragma once

#include <algorithm>

namespace taskbar {

enum class Part { None, Start, Tasks, Menu, Window, Overflow, Tray, Status, Clock, Desktop };
struct Place {
    Part part = Part::None;
    int index = 0;
    bool operator==(const Place &) const = default;
};

struct Span {
    int left = 0, right = 0;
    bool contains(int x) const { return left <= x && x < right; }
};

struct Layout {
    int edge, end, first, button, windowsLeft, each, shown, last;
    int arrow, trayLeft, icon, trayCount, statusLeft, step, statusCount, clockLeft, desktopLeft;

    // The arrow gets its own slot even when no individual icons fit.
    static int capacity(int width, int statuses, auto px, int touch = 0) {
        return Sizes(width, statuses, px, touch).slots;
    }

    Layout(int total, int margin, int statuses, int icons, int windows, int active, bool center, auto px, int touch = 0) {
        edge = std::clamp(margin, 0, total / 2);
        end = total - edge;
        const int width = end - edge;
        const Sizes s(width, statuses, px, touch);
        button = s.button;
        icon = s.icon;
        step = s.step;
        statusCount = step ? statuses : 0;
        trayCount = std::min(icons, s.slots);
        const int trayWidth = (trayCount + (icons > trayCount)) * icon;
        int clock = std::min(px(88), width / 3);
        if (touch > 0) clock = std::min(clock, std::max(px(60), s.free - trayWidth));
        desktopLeft = end - s.desktop;
        clockLeft = desktopLeft - clock;
        statusLeft = clockLeft - statusCount * step;
        trayLeft = statusLeft - trayCount * icon;
        arrow = statusLeft - trayWidth;

        const int gap = px(4), room = std::max(0, arrow - edge - 3 * button - 2 * gap);
        shown = std::min(windows, room / s.task);
        each = shown ? std::min(std::max(px(172), s.task), room / shown) : 0;
        // Give the last visible slot to the active window when it would otherwise be hidden.
        last = shown && active >= shown && active < windows ? active : shown - 1;
        const int wide = 3 * button + (shown ? gap + shown * each : 0);
        first = center ? std::max(edge, std::min((total - wide) / 2, arrow - gap - wide)) : edge;
        windowsLeft = first + 3 * button + gap;
    }

    int window(int slot) const { return slot == shown - 1 ? last : slot; }

    Span bounds(Place p) const {
        auto cell = [](int left, int size, int index, int count) -> Span {
            if (index < 0 || index >= count) return {};
            return {left + index * size, left + (index + 1) * size};
        };
        switch (p.part) {
            case Part::Start: return {first, first + button};
            case Part::Tasks: return {first + button, first + 2 * button};
            case Part::Menu: return {first + 2 * button, first + 3 * button};
            case Part::Window:
                if (p.index == last) return cell(windowsLeft, each, shown - 1, shown);
                return cell(windowsLeft, each, p.index, shown - 1);
            case Part::Overflow: return {arrow, trayLeft};
            case Part::Tray: return cell(trayLeft, icon, p.index, trayCount);
            case Part::Status: return cell(statusLeft, step, p.index, statusCount);
            case Part::Clock: return {clockLeft, desktopLeft};
            case Part::Desktop: return {desktopLeft, end};
            default: return {};
        }
    }

    Place at(int x) const {
        if (end <= edge) return {};
        x = std::clamp(x, edge, end - 1);  // taps in the rounded corners count too
        for (Part p : {Part::Start, Part::Tasks, Part::Menu, Part::Desktop, Part::Clock, Part::Overflow})
            if (bounds({p}).contains(x)) return {p};
        for (int i = 0; i < statusCount; ++i)
            if (bounds({Part::Status, i}).contains(x)) return {Part::Status, i};
        for (int i = 0; i < trayCount; ++i)
            if (bounds({Part::Tray, i}).contains(x)) return {Part::Tray, i};
        if (each && x >= windowsLeft && x < windowsLeft + each * shown)
            return {Part::Window, window((x - windowsLeft) / each)};
        return {};
    }

private:
    struct Sizes {
        int button, icon, step, desktop, task, free, slots;

        Sizes(int width, int statuses, auto px, int touch) {
            // Android supplies guest pixels. Leave room for the clock and running apps in portrait.
            const int target = std::clamp(touch, 0, width / 13);
            button = std::min(std::max(px(46), target), width / 7);
            icon = std::min(std::max(px(40), target), width / 8);
            step = width < px(420) ? 0 : std::max(px(width >= px(540) ? 44 : 34), target);
            desktop = std::min(std::clamp(target / 2, px(12), px(32)), width / 24);
            task = std::max(px(36), target);
            // Before allocating direct icons, reserve one task, both gaps, a time-only clock and the arrow.
            free = width - statuses * step - desktop - 3 * button - 2 * px(4) - task;
            if (touch > 0) slots = std::clamp((free - px(60)) / std::max(1, icon) - 1, 0, 2);
            else slots = width - statuses * step >= px(400) ? 2 : 0;
        }
    };
};

}  // namespace taskbar
