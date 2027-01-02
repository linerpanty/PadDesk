#pragma once
#include "ui.hpp"

namespace taskbar {
bool start();       // makes the taskbar on its own thread; true once its window exists
HWND window();
void set_desktop(HWND desktop);
HWND desktop();     // null until shell32 has made it
void set_metrics(int edge, int touch);  // rounded corners and touch target, before start()
int touch_target();
UINT look_message();      // wParam: edge, lParam: touch. The theme may have changed too.
constexpr ULONG_PTR kStartProgram = 0x504E5453;  // to its window as WM_COPYDATA: the path of a program from the list

// For the shell's other windows, on the same thread.
bool on_taskbar(HWND w);  // whether it has a button
HICON icon_of(HWND w);
void bring(HWND w);       // to the front, from the taskbar too
bool in_the_middle();     // where the icons are
void changed();           // draws it again
int arrow();              // the middle of the arrow for hidden icons, from the side that the taskbar begins at
int tray_slots();
bool has_status();
int status_count();
void activate_status(int i, POINT at);
void draw_status(Canvas &c, RECT r);
RECT tray_rect(int i);    // where an icon of the notification area is, on the screen; the arrow, for one behind it
void show_tip(const wchar_t *text, int middle, int bottom);
void hide_tip();
}
