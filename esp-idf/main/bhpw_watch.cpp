/**
 * bhpw_watch.cpp — see bhpw_watch.h.
 *
 * Two timers and no task. The button is sampled every 10 ms; a press is a run
 * of low samples, and a click group ends once the button has stayed up long
 * enough that no further press can join it: one press is the hour, two the
 * minutes, more nothing. The player is a one-shot timer
 * walking a precomputed list of (effect, delay to the next) steps. The
 * settings and the "Try it" form are straddle.yaml's settings: block.
 */
#include "sdkconfig.h"
#include "bhpw_watch.h"
#include "haptic.h"
#include "spangap.h"

#include "cJSON.h"
#include "driver/gpio.h"
#include "esp_timer.h"

#include <cstdlib>
#include <cstring>
#include <time.h>

static constexpr int64_t kPollUs       = 10 * 1000;
static constexpr int     kPressSamples = 3;      /* 30 ms low = pressed */
static constexpr int     kClickGapMs   = 350;    /* up this long = the click is single */
static constexpr time_t  kValidEpoch   = 1735689600;   /* 2025-01-01: below = clock unset */

struct Step { uint8_t effect; int nextMs; };

static esp_timer_handle_t s_playTimer = nullptr;
static Step               s_steps[9 + 9];
static int                s_count = 0, s_next = 0;

/* A number 0-99 as steps: tens, gap, units (first five at their own
 * spacing). Arms a timer and does no I2C, so any task may call it. */
static void playNumber(int n) {
    int tensFx  = storageGetInt("s.bhpw.tens_effect", 0);
    int tensMs  = storageGetInt("s.bhpw.tens_ms", 0);
    int unitsFx = storageGetInt("s.bhpw.units_effect", 0);
    int unitsMs = storageGetInt("s.bhpw.units_ms", 0);
    int fiveMs  = storageGetInt("s.bhpw.five_ms", 0);
    int gapMs   = storageGetInt("s.bhpw.gap_ms", 0);
    if (fiveMs <= 0) fiveMs = unitsMs;

    int tens = n / 10, units = n % 10;
    esp_timer_stop(s_playTimer);
    s_count = 0;
    for (int i = 0; i < tens; i++)
        s_steps[s_count++] = { (uint8_t)tensFx, i + 1 < tens ? tensMs : gapMs };
    /* Only a count that reaches five has a five to count at once; 1-4 units
     * are spaced like any others. */
    bool five = units >= 5;
    for (int i = 0; i < units; i++)
        s_steps[s_count++] = { (uint8_t)unitsFx, five && i + 1 < 5 ? fiveMs : unitsMs };
    s_next = 0;
    info("watch: %d — %d tens, %d units", n, tens, units);
    if (s_count) esp_timer_start_once(s_playTimer, 1);
}

static void playStep(void*) {
    if (s_next >= s_count) return;
    const Step& st = s_steps[s_next++];
    if (!hapticPlay(&st.effect, 1)) {
        warn("watch: effect %d did not play — hour abandoned", st.effect);
        s_count = 0;
        return;
    }
    if (s_next < s_count) esp_timer_start_once(s_playTimer, (uint64_t)st.nextMs * 1000);
}

/* The local hour, or with `minutes` the minute, told as a number. */
static void playNow(bool minutes) {
    time_t now = time(nullptr);
    if (now < kValidEpoch) { warn("watch: clock not set, no time to tell"); return; }
    struct tm lt;
    localtime_r(&now, &lt);
    playNumber(minutes ? lt.tm_min : lt.tm_hour);
}

#ifdef CONFIG_XIAOEXT_BUTTON_GPIO
static esp_timer_handle_t s_pollTimer = nullptr;

static void pollButton(void*) {
    static int  low = 0;           /* consecutive low samples */
    static bool down = false;
    static int  presses = 0;       /* presses in the current click group */
    static int  upMs = 0;          /* since the last release */

    if (gpio_get_level((gpio_num_t)CONFIG_XIAOEXT_BUTTON_GPIO) == 0) {
        if (!down && ++low >= kPressSamples) { down = true; presses++; }
        return;
    }
    low = 0;
    if (down) { down = false; upMs = 0; return; }
    if (!presses) return;
    upMs += kPollUs / 1000;
    if (upMs < kClickGapMs) return;
    if (presses == 1)      playNow(false);
    else if (presses == 2) playNow(true);
    presses = 0;
}
#endif

/* The settings pane's "Try it" form: {"n": <number>} on bhpw.try, answered on
 * bhpw.try.error / bhpw.try.done. Runs on the storage task; playNumber only
 * arms a timer. The subscription is a prefix match, so the two answer keys
 * arrive here too and are passed over. The command key is cleared before
 * answering, so the same number can be submitted again. */
static void onTry(const char* key, const char* val) {
    static int ack = 0;
    if (strcmp(key, "bhpw.try") != 0 || !val || !*val) return;
    cJSON* o = cJSON_Parse(val);
    cJSON* f = o ? cJSON_GetObjectItem(o, "n") : nullptr;
    int n = -1;
    if (cJSON_IsNumber(f))                         n = f->valueint;
    else if (cJSON_IsString(f) && *f->valuestring) n = atoi(f->valuestring);
    if (o) cJSON_Delete(o);
    storageUnset(key);
    if (n < 0 || n > 99) {
        storageSet("bhpw.try.error", "Enter a number from 0 to 99.");
    } else {
        playNumber(n);
        storageSet("bhpw.try.done", ++ack);
    }
}

void BhpwWatch::onInit() {
    const esp_timer_create_args_t play = {
        .callback = playStep, .arg = nullptr,
        .dispatch_method = ESP_TIMER_TASK, .name = "watch", .skip_unhandled_events = true,
    };
    if (esp_timer_create(&play, &s_playTimer) != ESP_OK) return;
    storageSubscribeChanges("bhpw.try", onTry, /*onStorageTask=*/true);

#ifdef CONFIG_XIAOEXT_BUTTON_GPIO
    const esp_timer_create_args_t poll = {
        .callback = pollButton, .arg = nullptr,
        .dispatch_method = ESP_TIMER_TASK, .name = "button", .skip_unhandled_events = true,
    };
    if (esp_timer_create(&poll, &s_pollTimer) == ESP_OK)
        esp_timer_start_periodic(s_pollTimer, kPollUs);
#endif
}
