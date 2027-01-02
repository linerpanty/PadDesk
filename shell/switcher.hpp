#pragma once
#include "ui.hpp"

// Alt+Tab, and the same list to stay on the screen until a window is chosen.
namespace switcher {
void init();  // on the taskbar's thread
void step(bool back);  // Alt+Tab, once more
void toggle();
void fit();  // to the screen and the colours as they are now
}
