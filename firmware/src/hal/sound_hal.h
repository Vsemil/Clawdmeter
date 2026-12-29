#pragma once
#include <stdint.h>

// Optional audio output: the ding (ding.h), played for an attention alert,
// when the session window resets and when a firmware update asks to be
// allowed ("Update firmware?"). ES8311 boards stream it through the
// shared chime engine (chime.h). Boards with a plain on/off buzzer play beeps
// instead (buzzer.h: three per chime). Boards without sound
// no-op on init/tick and ignore play requests.
//
// Playback is non-blocking: sound_hal_chime() only *queues* the sound and
// returns immediately, so the LVGL render loop never stalls.

void sound_hal_init(void);
void sound_hal_tick(void);
void sound_hal_chime(void);
// One alert melody (melody.h). The shared default plays the ding; boards on
// the chime engine play the melody itself.
void sound_hal_melody(uint8_t melody);
// Loudness as a share of the tuned level, 0..100 (the device's own volume
// scaled by `vo`, the app's quiet hours). The shared default ignores it; boards on the chime engine scale.
void sound_hal_set_level(uint8_t pct);
// Speaker tuning (`chime <gain> [volume]`): try a gain (0..1) and codec volume (0..100,
// < 0 keeps it) until reboot, and play the ding. Buzzer boards just beep (nothing
// to tune); no-op without sound.
void sound_hal_tune(float gain, int volume);
