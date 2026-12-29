#pragma once
// The screen as an RGB565 snapshot, for the serial `screenshot` command
// (main.cpp) and screenshots over Bluetooth (shot.cpp), so both send the
// same picture. It needs PSRAM: boards without it (the C6 ones, the Sunton
// CYDs) can't take one.
#include <stdint.h>

// Whether this board can take a snapshot at all.
bool screenshot_supported(void);

struct Screenshot {
    uint8_t* pixels;   // little-endian RGB565, rows top to bottom; NULL: failed
    uint16_t w, h;
    bool no_memory;    // failed for want of PSRAM rather than in LVGL
};

// Draw the shown screen into a new PSRAM buffer, which the caller frees with
// screenshot_free(). The snapshot includes the active screen and top layer
// (screensaver, peek and firmware updates). LVGL's task (the loop) only.
Screenshot screenshot_take(void);
void screenshot_free(Screenshot& s);
