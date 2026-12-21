#pragma once

// Auto-sleep / idle screen-off configuration.
// All tunables live here so nothing is hard-coded in main.cpp / idle.cpp.

#define IDLE_TIMEOUT_MS             (30UL * 60UL * 1000UL)  // 30 min
#define IDLE_FADE_OUT_MS            400      // fade-to-black duration
#define IDLE_FADE_IN_MS             180      // wake fade-in (snappier)
#define IDLE_FADE_STEP_MS           20       // tick interval per fade step

#define DISPLAY_DEFAULT_BRIGHTNESS  200      // active-screen brightness

// Default display sleep on USB or battery. Use hook activity when available,
// otherwise the visible Codex meter and local input.
#define REST_SLEEP_MS        (5UL * 60UL * 1000UL)   // 5 min

// Apply the 30-minute battery timeout on USB as well. Display sleep is independent.
#define IDLE_SLEEP_WHEN_CHARGING    false

// When true, a touch on the dark panel wakes the device (first touch is
// consumed for wake only, second touch acts normally). When false, touch is
// fully ignored during sleep — useful if cats/sleeves brushing the panel
// overnight would be a problem.
#define IDLE_WAKE_ON_TOUCH          true

// Display sleep (display_sleep.h). While it keeps the panel dark, a touch or
// a button lights it for this long.
#define SLEEP_PEEK_MS               (30UL * 1000UL)
// "With computer": the link has to be down this long before the panel goes
// dark, so a reconnect or a restart of the computer doesn't blank it.
#define SLEEP_COMPUTER_GONE_MS      (2UL * 60UL * 1000UL)
