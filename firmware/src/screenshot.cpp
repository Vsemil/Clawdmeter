#include "screenshot.h"

#include <lvgl.h>
#include <esp_heap_caps.h>

#include "display_geometry.h"

#if LV_USE_SNAPSHOT
// LVGL snapshots a single object tree. Paint the top layer (face, peek,
// update panel) last, onto the same buffer, just as a display refresh does.
// During a rise or drop the meters must still show through the uncovered area.
static void draw_overlay(lv_event_t* e) {
    lv_obj_redraw(lv_event_get_layer(e), lv_layer_top());
}
#endif

bool screenshot_supported(void) {
#if !LV_USE_SNAPSHOT
    return false;
#elif defined(ARDUINO)
    // One image serves a whole chip family, so only the running board knows.
    return heap_caps_get_total_size(MALLOC_CAP_SPIRAM) != 0;
#else
    return true;   // simulator
#endif
}

Screenshot screenshot_take(void) {
    Screenshot s = { nullptr, 0, 0, false };
#if LV_USE_SNAPSHOT
    const DisplayGeometry g = display_geometry();
    const uint32_t row_bytes = (uint32_t)g.width * 2;
    const uint32_t size = row_bytes * g.height;
    uint8_t* buf = (uint8_t*)heap_caps_malloc(size, MALLOC_CAP_SPIRAM);
    if (!buf) {
        s.no_memory = true;
        return s;
    }
    lv_draw_buf_t draw_buf;
    lv_draw_buf_init(&draw_buf, g.width, g.height, LV_COLOR_FORMAT_RGB565, row_bytes, buf, size);
    lv_obj_t* screen = lv_screen_active();
    lv_obj_update_layout(lv_layer_top());
    lv_event_dsc_t* overlay = lv_obj_add_event_cb(screen, draw_overlay, LV_EVENT_DRAW_POST_END, nullptr);
    if (!overlay) {
        heap_caps_free(buf);
        s.no_memory = true;
        return s;
    }
    const lv_result_t result = lv_snapshot_take_to_draw_buf(screen, LV_COLOR_FORMAT_RGB565, &draw_buf);
    lv_obj_remove_event_dsc(screen, overlay);
    if (result != LV_RESULT_OK) {
        heap_caps_free(buf);
        return s;
    }
    s.pixels = buf;
    s.w = (uint16_t)g.width;
    s.h = (uint16_t)g.height;
#endif
    return s;
}

void screenshot_free(Screenshot& s) {
    if (s.pixels) heap_caps_free(s.pixels);
    s.pixels = nullptr;
}
