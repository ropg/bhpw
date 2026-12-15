/**
 * bhpw_display.cpp — see bhpw_display.h.
 */
#include "bhpw_display.h"
#include "rtc_chip.h"
#include "tinylcd.h"

#include <cstdio>
#include <time.h>
#include <sys/time.h>

static constexpr time_t kValidEpoch = 1735689600;   /* 2025-01-01: below = clock unset */

/* tm (UTC) -> Unix epoch: newlib has no timegm, and mktime would apply the
 * local zone (days-from-civil, Howard Hinnant's algorithm). */
static time_t utcToEpoch(const struct tm& t) {
    int      y = t.tm_year + 1900;
    unsigned m = t.tm_mon + 1;
    unsigned d = t.tm_mday;
    y -= m <= 2;
    int64_t  era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    int64_t  days = era * 146097 + (int64_t)doe - 719468;
    return (time_t)(days * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec);
}

/* One clock: label and time on the first line, date under it. */
static void drawClock(u8g2_t* g, int y, const char* label, bool ok, time_t t, const char* mark) {
    char buf[48];
    u8g2_DrawStr(g, 0, y, label);
    if (!ok) { u8g2_DrawStr(g, 35, y, "--"); return; }
    struct tm lt;
    localtime_r(&t, &lt);
    snprintf(buf, sizeof buf, "%02d:%02d:%02d%s", lt.tm_hour, lt.tm_min, lt.tm_sec, mark);
    u8g2_DrawStr(g, 35, y, buf);
    snprintf(buf, sizeof buf, "%04d-%02d-%02d", lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday);
    u8g2_DrawStr(g, 35, y + 15, buf);
}

static bool drawCanvas(tinylcd_page_t, u8g2_t* g, tinylcd_ev_t) {
    u8g2_SetFont(g, u8g2_font_7x13B_tr);

    struct tm rt;
    bool valid = false;
    bool ok    = rtcRead(&rt, &valid);
    drawClock(g, 13, "RTC", ok, ok ? utcToEpoch(rt) : 0, valid ? "" : "*");

    time_t now = time(nullptr);
    drawClock(g, 46, "ESP", now >= kValidEpoch, now, "");
    return false;
}

void BhpwDisplay::onInit() {
    tinylcdCanvas(drawCanvas, 500);
}
