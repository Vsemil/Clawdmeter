#include "reset_time.h"
#include "ui_text.h"
#include <stdio.h>
#include <time.h>

ResetTimeMode reset_time_mode_clamp(int v) {
    return v == RESET_TIME_TIME || v == RESET_TIME_BOTH ? (ResetTimeMode)v : RESET_TIME_COUNTDOWN;
}

static void format_count(char* buf, size_t len, int mins) {
    const int form = mins < 60 ? 0 : mins < 1440 ? 1 : 2;
    char first[12], second[4];
    snprintf(first, sizeof(first), "%d", mins / (form == 2 ? 1440 : form == 1 ? 60 : 1));
    snprintf(second, sizeof(second), "%d", form == 2 ? mins / 60 % 24 : mins % 60);
    snprintf(buf, len, S->duration[form], first, second);
}

// "14:32", or "2:32pm" on a 12-hour clock.
static void format_clock(char* buf, size_t len, int clock_fmt, int hour, int min) {
    if (clock_fmt != 12) {
        snprintf(buf, len, "%02d:%02d", hour, min);
        return;
    }
    const int h12 = hour % 12 == 0 ? 12 : hour % 12;
    snprintf(buf, len, "%d:%02d%s", h12, min, hour < 12 ? "am" : "pm");
}

// The clock part, with the weekday a day or more out.
static void compose(char* buf, size_t len, ResetTimeMode mode, const char* count, const char* day, const char* clock) {
    if (mode == RESET_TIME_TIME) {
        if (day) snprintf(buf, len, S->reset_day, day, clock);
        else snprintf(buf, len, S->reset_at, clock);
    } else {
        if (day) snprintf(buf, len, S->reset_both_day, count, day, clock);
        else snprintf(buf, len, S->reset_both, count, clock);
    }
}

void reset_time_format(char* buf, size_t len, ResetTimeMode mode, int mins, long epoch, int shift,
                       int clock_fmt, const char* none, bool compact) {
    if (mins < 0) {
        snprintf(buf, len, "%s", none);
        return;
    }
    char count[24];
    format_count(count, sizeof(count), mins);
    // At 0 the reset is due or past (a poll that missed it): the clock would
    // only echo the current minute.
    if (mode == RESET_TIME_COUNTDOWN || epoch <= 0 || mins == 0) {
        snprintf(buf, len, S->countdown[compact], count);
        return;
    }
    // The app rounds `mins` to the nearest minute (half up) and the epoch
    // carries seconds, so the reset is in [sum - 30 s, sum + 30 s). Resets fall
    // on whole minutes: the one minute in that range is (sum + 29) / 60. A
    // daylight-saving change before the reset moves its wall clock by `shift`.
    const time_t at = (time_t)((epoch + (long)mins * 60 + 29) / 60 * 60 + (long)shift * 60);
    struct tm t;
    gmtime_r(&at, &t);   // the epoch is local wall-clock already
    char clock[12];
    format_clock(clock, sizeof(clock), clock_fmt, t.tm_hour, t.tm_min);
    compose(buf, len, mode, count, mins >= 1440 ? S->weekday[t.tm_wday] : nullptr, clock);
}

// The widest digit from lo to hi.
static char widest_digit(char lo, char hi, ResetTimeWidth width, void* ctx) {
    char best = lo;
    for (char c = lo + 1; c <= hi; c++) {
        const char a[2] = {best, 0}, b[2] = {c, 0};
        if (width(b, ctx) > width(a, ctx)) best = c;
    }
    return best;
}

// Placeholders for the digits a position can hold: # any, D days 1-7, N an
// unpadded minute's tens 1-5, M a padded minute's tens 0-5, F the units of
// hours 20-23, Z the units of the 12-hour clock's 10-12. A two-digit hour is
// 1# or 2F (and 0# on the padded 24-hour clock), so templates come in each;
// one-digit forms are narrower.
static void fill(char* s, ResetTimeWidth width, void* ctx) {
    for (; *s; s++) {
        if (*s == '#') *s = widest_digit('0', '9', width, ctx);
        else if (*s == 'D') *s = widest_digit('1', '7', width, ctx);
        else if (*s == 'N') *s = widest_digit('1', '5', width, ctx);
        else if (*s == 'M') *s = widest_digit('0', '5', width, ctx);
        else if (*s == 'F') *s = widest_digit('0', '3', width, ctx);
        else if (*s == 'Z') *s = widest_digit('0', '2', width, ctx);
    }
}

int reset_time_widest(ResetTimeMode mode, int clock_fmt, bool day, ResetTimeWidth width, void* ctx) {
    const char* wday = nullptr;
    if (day) {
        wday = S->weekday[0];
        for (const char* d : S->weekday)
            if (width(d, ctx) > width(wday, ctx)) wday = d;
    }
    const char* const counts_short[][2] = {{"N#", ""}, {"1#", "N#"}, {"2F", "N#"}};
    const char* const counts_day[][2] = {{"D", "1#"}, {"D", "2F"}};
    const auto counts = day ? counts_day : counts_short;
    const int n_counts = day ? 2 : 3;
    const char* const clocks12[] = {"1Z:M#am", "1Z:M#pm"};
    const char* const clocks24[] = {"0#:M#", "1#:M#", "2F:M#"};   // padded: 00-09
    const char* const* clocks = clock_fmt == 12 ? clocks12 : clocks24;
    const int n_clocks = clock_fmt == 12 ? 2 : 3;
    int widest = 0;
    for (int c = 0; c < n_counts; c++) {
        char count[24];
        snprintf(count, sizeof(count), S->duration[day ? 2 : c == 0 ? 0 : 1], counts[c][0], counts[c][1]);
        fill(count, width, ctx);
        char line[64];
        if (mode == RESET_TIME_COUNTDOWN) {
            snprintf(line, sizeof(line), "Resets in %s", count);
            const int w = width(line, ctx);
            if (w > widest) widest = w;
            continue;
        }
        for (int i = 0; i < n_clocks; i++) {
            char clock[12];
            snprintf(clock, sizeof(clock), "%s", clocks[i]);
            fill(clock, width, ctx);
            compose(line, sizeof(line), mode, count, wday, clock);
            const int w = width(line, ctx);
            if (w > widest) widest = w;
        }
    }
    return widest;
}

bool reset_time_fits(ResetTimeMode mode, int clock_fmt, bool day, ResetTimeWidth width, void* ctx, int max_w) {
    return mode == RESET_TIME_COUNTDOWN || reset_time_widest(mode, clock_fmt, day, width, ctx) <= max_w;
}

ResetTimeMode reset_time_shown(ResetTimeMode mode, int clock_fmt, bool day, ResetTimeWidth width, void* ctx,
                               int max_w) {
    if (reset_time_fits(mode, clock_fmt, day, width, ctx, max_w)) return mode;
    if (mode == RESET_TIME_BOTH && reset_time_fits(RESET_TIME_TIME, clock_fmt, day, width, ctx, max_w))
        return RESET_TIME_TIME;
    return RESET_TIME_COUNTDOWN;
}
