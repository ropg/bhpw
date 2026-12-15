/**
 * bhpw_display.h — the OLED as a clock check.
 *
 * The expansion board's OLED, owned outright (tinylcd in canvas mode: no
 * status pages, and the button left to the watch), shows the two clocks the
 * watch depends on, in local time:
 *
 *   RTC  17:26:40*      the RTC chip, read twice a second; * = its
 *        2026-12-11     integrity flag is set
 *   ESP  17:26:40       the system clock
 *        2026-12-11
 *
 * "--" stands in for a chip that does not answer, and for a system clock that
 * has not been set.
 */
#pragma once

#include "service.h"

class BhpwDisplay : public Service {
public:
    void onInit() override;
};
