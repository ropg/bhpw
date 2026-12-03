# bhpw — blind haptic pocket watch

A watch that tells the time by touch. Click its button and it plays the hour as
a pattern of vibrations; double-click and it plays the minutes. This is the
spangap buildable for it: the watch itself, its settings pane, the spangap web
UI, and for now the [haptic-test](https://github.com/spangap/haptic-test) app.

```sh
spangap build ropg/bhpw --with spangap/hw-xiao-extbrd-1-2
```

or `spangap make-builds` in the workspace's `bhpw-builds/local/`.

## The prototype

- [hw-xiao-extbrd-1-2](https://github.com/spangap/hw-xiao-extbrd-1-2): a XIAO
  ESP32-S3 Plus on the Seeed XIAO expansion board v1.2. Its user button (D1,
  GPIO 2) is the watch's button.
- A Pimoroni DRV2605L Linear Actuator Haptic Breakout (PIM452), cabled from
  its Qwiic connector to the expansion board's Grove I2C connector. It carries
  an AAC ELV1411A linear resonant actuator, rated 2.0 V RMS; vendors give
  150 Hz as its resonance, and the chip measures this one at 195 Hz.
  [haptic](https://github.com/spangap/haptic) drives it; this buildable's
  `kconfig:` block gives the pins (shared bus, controller 0) and the
  actuator's ratings.

## Telling the time

```
click          tens × hour/10   pause   units × hour%10
double click   tens × min/10    pause   units × min%10
```

The tens effect plays once per ten — none for 0-9, once for 10-19, twice for
20-23 (and up to five times for minutes) — then the pause, then the units
effect once per unit. With five to nine units, the first five come at the
quicker first-five spacing, so five can be counted at once and the rest from
there; one to four units are spaced at the units interval. Hour 0 and minute 0
play nothing.

A click group ends once the button has stayed up 350 ms: one press is the hour,
two the minutes, more nothing. The button is sampled every 10 ms and a press is
30 ms of low samples. With the clock not yet set (before NTP), a click logs a
warning and plays nothing.

## Settings — the Watch pane

A `settings:` block in `straddle.yaml`, so it is a pane of the web UI's
Settings with its storage defaults generated from it:

| Key | Default | |
|---|---|---|
| `s.bhpw.tens_effect` | 47 (Buzz 1 - 100%) | the tens effect, picked from the library by name |
| `s.bhpw.tens_ms` | 600 | tens spacing |
| `s.bhpw.units_effect` | 1 (Strong Click - 100%) | the units effect |
| `s.bhpw.units_ms` | 400 | units spacing |
| `s.bhpw.five_ms` | 200 | spacing of the first five of 5-9 units; 0 = the units spacing |
| `s.bhpw.gap_ms` | 1000 | from the last tens to the first unit |

Intervals run from the start of one effect to the start of the next, so an
effect longer than its interval is cut short by the next.

**Try it** plays any number 0-99 the same way, through a form over a command
key:

```
browser → device   bhpw.try = {"n": 17}
device             clears bhpw.try, plays 17
device → browser   bhpw.try.done = <count>          (form closes)
              or   bhpw.try.error = "Enter a number from 0 to 99."   (form stays open)
```

The handler's subscription is a prefix match, so it also sees its own two
answer keys and passes over anything that is not `bhpw.try` itself.

## Code

`esp-idf/main/bhpw_watch.cpp` is the whole of it: two `esp_timer`s and no task.
One samples the button; the other walks a precomputed list of (effect, delay to
the next) steps, one `hapticPlay` per step. An effect that fails to play
abandons the rest of the number and logs which effect it was.
