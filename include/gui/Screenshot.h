#ifndef GUI_SCREENSHOT_H
#define GUI_SCREENSHOT_H

#include <string>

namespace gui {

// Reads the OpenGL back buffer and writes a 24-bit BMP.
//
// BMP stores rows bottom-up, which is exactly the order glReadPixels returns,
// so no vertical flip is needed. Used by --screenshot for headless smoke tests
// and for producing README images.
bool writeFramebufferBmp(const std::string& path, int width, int height);

} // namespace gui

#endif
