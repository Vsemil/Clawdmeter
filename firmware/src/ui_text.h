#pragma once
#include "alert_kind.h"
#include <stddef.h>

// Every phrase the device shows, one table per language (lang.cpp). The app
// picks the language with the payload's `lg` key; the device keeps it in NVS
// and restarts to apply it (clawd_prefs.cpp), so ui.cpp and layout.cpp only
// ever see one table: `S`, fixed for the life of the program.
//
// The copy on the meters decides the layout: layout.cpp sizes the screen for
// the widest of the strings marked "widest" below, so a rewording in either
// language is checked by test_layout on every panel size.

struct UiText {
    const char* code;              // "en", "ru": the `lg` value that picks it

    const char* title;             // usage view header while there's no clock

    // Pairing hint: heading, two steps, and a note line, per board kind /
    // state (ui.cpp apply_pair_text).
    const char* pair_pwr[3];
    const char* pair_boot[3];
    const char* pair_touch[3];
    const char* pair_cleared[3];
    const char* pair_holding;

// Fable's number at the right end of the weekly reset line, after a dot in
// the strip's colour (layout.cpp layout_fable_fits). `wf` runs 0-999, so the
// layout sizes it for three digits.
#define FABLE_LABEL "%d%%"

    // Card pills: session, weekly, then the spend-capped account's spending
    // and period, then the Codex main meter. The short set is for panels too narrow for the long one.
    const char* pill[5];
    const char* pill_short[5];
    const char* codex_window[2];   // five-hour and weekly, when the full label fits
    const char* account_auto;

    // Codex reset credits. Shorter phrases are used on narrow panels.
    const char* resets_title[3];
    const char* resets_empty[3];
    const char* resets_undated[3];
    const char* resets_more;
    const char* resets_chip_widest[5];

    // Durations, then the countdown (full and compact) and clock formats.
    const char* duration[3];
    const char* countdown[2];
    const char* reset_at;
    const char* reset_day;
    const char* reset_both;
    const char* reset_both_day;
    const char* not_started;

    // Firmware update confirmation, progress and result.
    const char* update_ask;
    const char* updating;
    const char* update_touch;
    const char* update_button;
    const char* update_power;
    const char* update_check;
    const char* update_restart;
    const char* update_failed;
    const char* update_seconds;

    // Spend-capped account: caption under the number, pace words, and the
    // period line's "Resets <date>".
    const char* of_spending_limit;
    const char* pace_under;
    const char* pace_on;
    const char* pace_over;
    const char* resets_on;         // "Resets %s"

    // Widest text a card's reset line shows: the weekly window's last day,
    // the spend-capped account's caption, and its period line (its widest
    // pace word and date), with and without the pace word.
    const char* reset_widest[3];
    const char* reset_short_widest[3];
    const char* period_widest;
    const char* period_short_widest;

    // Status-line states.
    const char* st_waiting;        // advertising, no host
    const char* st_listening;      // connected, between payloads
    const char* st_connected;
    const char* st_no_data;
    const char* st_stale;
    const char* st_resting;        // connected, Claude isn't working
    const char* volume_fmt;        // "Volume %d%%" while a swipe sets it
    // Why the numbers aren't fresh (`er`), in place of st_stale/st_no_data
    // where it fits: auth, token, rate, net, app.
    const char* st_err[5];

    // Status-line words every panel must fit (the whimsical verbs are
    // skipped when they don't): "<spinner> <word>…".
    const char* status_required[6];

    // Weekday abbreviations, Sunday first: the weekly reset's wall-clock
    // time, "Resets in 6d 2h (Sun 00:20)".
    const char* weekday[7];

    // An alert's caption on the status line, by kind (alert_kind.h); the
    // kinds that show their message as sent have none.
    const char* alert_caption[AK_COUNT];

    // The whimsical verbs, Claude Code's spinner words.
    const char* const* words;
    int word_count;
};

extern const UiText UI_TEXT_EN;
extern const UiText UI_TEXT_RU;

// The table in use. English until lang_select() picks another.
extern const UiText* S;

// The table for a `lg` code, nullptr for "" or an unknown code.
const UiText* lang_find(const char* code);
// Make `t` the table in use (null keeps the current one).
void lang_select(const UiText* t);
// The `er` code's text in the table in use, nullptr for "" or unknown.
const char* lang_err_text(const char* code);
// Localize a host-formatted "Dec 31" for display, leaving unknown formats intact.
const char* lang_short_date(const char* wire, char* out, size_t capacity);
