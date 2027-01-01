#pragma once
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#include <windows.h>

namespace wallpaper {
void paint();  // reads the user's setting again; needs COM
void fit();   // the same if the screen has another size by now, for WM_DISPLAYCHANGE: several may wait, and the last one counts. The kernel shows nothing of that screen before (resize_screen)
}
