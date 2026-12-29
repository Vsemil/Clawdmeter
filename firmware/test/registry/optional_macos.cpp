// Match the optional HAL defaults in board_registry.cpp for the Mach-O linker.
#include <sdkconfig.h>
#include <cstdint>

#define PRESET(chip, id, mb) namespace id { \
    void sound_hal_chime(); \
    __attribute__((weak)) const char* board_hal_rev() { return ""; } \
    __attribute__((weak)) bool board_serial_command(const char*) { return false; } \
    __attribute__((weak)) uint8_t imu_hal_fixed_quadrant(uint8_t q) { return q; } \
    __attribute__((weak)) void sound_hal_melody(uint8_t) { sound_hal_chime(); } \
    __attribute__((weak)) void sound_hal_set_level(uint8_t) {} \
}
#include "board_presets.def"
#undef PRESET
