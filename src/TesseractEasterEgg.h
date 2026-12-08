#pragma once
#include <common.h>
#include <windows.h>

namespace filespacer {

// The About page's tesseract, spinning large over the desktop, shown on a
// double-click on the page's logo. A press on it sets the speed from the
// horizontal drag; the speed eases back on release. A click elsewhere,
// Escape, deactivation or the owner's destruction ends it.
void showTesseractEasterEgg(HWND owner);

} // namespace filespacer
