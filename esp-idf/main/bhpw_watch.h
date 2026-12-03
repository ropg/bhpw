/**
 * bhpw_watch.h — the hour, told by touch.
 *
 * A single click of the board's button plays the local hour: the tens effect
 * once per ten (none for 0-9, once for 10-19, twice for 20-23), a pause, then
 * the units effect once per unit. With a first-five interval set and five to
 * nine units to tell, the first five come at that quicker spacing, so five can
 * be counted at a glance and the rest from there; one to four units are
 * spaced at the units interval.
 *
 * A double click tells the minutes the same way: the tens effect once per ten
 * minutes (0-5 times), then the units. Minute 0 and hour 0 play nothing.
 *
 * Settings (s.bhpw.*, the Watch settings pane), all intervals start to start,
 * in ms:
 *   tens_effect, tens_ms     the tens effect and its spacing
 *   units_effect, units_ms   the units effect and its spacing
 *   five_ms                  spacing of the first five of 5-9 units, 0 = units_ms
 *   gap_ms                   from the last tens to the first unit
 *
 * The pane's "Try it" form plays any number 0-99 the same way.
 */
#pragma once

#include "service.h"

class BhpwWatch : public Service {
public:
    void onInit() override;
};
