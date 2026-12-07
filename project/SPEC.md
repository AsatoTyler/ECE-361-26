# Aquarium Controller - Project Specs

## States

| State | Code | Description | RGB LED |
| :--- | :---: | :--- | :--- |
| `DAY` | 1 | Light on, pump on, heater controlled by hysteresis | Green |
| `NIGHT` | 2 | Light off, pump on, heater controlled by hysteresis | Dim cyan |
| `FEED_PAUSE` | 3 | Pump off for 60 ticks so food is not sucked in; light unchanged | Amber |
| `WATER_CHANGE` | 4 | Heater and pump off while water is exchanged | Blue |
| `ALARM` | 5 | Water temperature out of safe range (`< 23.0°C` or `> 28.0°C`) | Red |

## Events

| Event | Trigger |
| :--- | :--- |
| `E_TEMP_OUT_OF_BOUNDS` | Water temperature `< 23.0°C` or `> 28.0°C` |
| `E_ACK_AND_IN_BOUNDS` | `ACK` switch pressed while temperature is in `[23.0°C, 28.0°C]` |
| `E_WC_ON` | `WATER_CHANGE` switch turned ON |
| `E_WC_OFF` | `WATER_CHANGE` switch turned OFF |
| `E_FEED_PRESSED` | `FEED` switch pressed (rising edge) |
| `E_FEED_TIMEOUT` | 60 ticks elapsed in `FEED_PAUSE` |
| `E_DAYLIGHT_ON` | `DAYLIGHT` switch ON |
| `E_DAYLIGHT_OFF` | `DAYLIGHT` switch OFF |
| `E_TEMP_LOW` | Water temperature `< 24.5°C` |
| `E_TEMP_HIGH` | Water temperature `>= 25.5°C` |

## Transition Table

Any `(State, Event)` pair not listed below leaves the state unchanged with `A_NONE`.

| Current State | Event | Next State | Action |
| :--- | :--- | :--- | :--- |
| `DAY` | `E_TEMP_OUT_OF_BOUNDS` | `ALARM` | `A_ENTER_ALARM` (Alarm lamp ON) |
| `DAY` | `E_WC_ON` | `WATER_CHANGE` | `A_ENTER_WC` (Heater OFF, Pump OFF) |
| `DAY` | `E_FEED_PRESSED` | `FEED_PAUSE` | `A_ENTER_FEED` (Pump OFF) |
| `DAY` | `E_DAYLIGHT_OFF` | `NIGHT` | `A_ENTER_NIGHT` (Light OFF, Pump ON) |
| `DAY` | `E_TEMP_LOW` | `DAY` | `A_HEAT_ON` (Heater ON) |
| `DAY` | `E_TEMP_HIGH` | `DAY` | `A_HEAT_OFF` (Heater OFF) |
| `NIGHT` | `E_TEMP_OUT_OF_BOUNDS` | `ALARM` | `A_ENTER_ALARM` (Alarm lamp ON) |
| `NIGHT` | `E_WC_ON` | `WATER_CHANGE` | `A_ENTER_WC` (Heater OFF, Pump OFF) |
| `NIGHT` | `E_FEED_PRESSED` | `FEED_PAUSE` | `A_ENTER_FEED` (Pump OFF) |
| `NIGHT` | `E_DAYLIGHT_ON` | `DAY` | `A_ENTER_DAY` (Light ON, Pump ON) |
| `NIGHT` | `E_TEMP_LOW` | `NIGHT` | `A_HEAT_ON` (Heater ON) |
| `NIGHT` | `E_TEMP_HIGH` | `NIGHT` | `A_HEAT_OFF` (Heater OFF) |
| `FEED_PAUSE` | `E_TEMP_OUT_OF_BOUNDS` | `ALARM` | `A_ENTER_ALARM` (Alarm lamp ON) |
| `FEED_PAUSE` | `E_WC_ON` | `WATER_CHANGE` | `A_ENTER_WC` (Heater OFF, Pump OFF) |
| `FEED_PAUSE` | `E_FEED_TIMEOUT` | `DAY` | `A_ENTER_DAY` (snaps to `NIGHT` next tick if daylight is off) |
| `FEED_PAUSE` | `E_TEMP_LOW` | `FEED_PAUSE` | `A_HEAT_ON` (Heater ON) |
| `FEED_PAUSE` | `E_TEMP_HIGH` | `FEED_PAUSE` | `A_HEAT_OFF` (Heater OFF) |
| `WATER_CHANGE` | `E_TEMP_OUT_OF_BOUNDS` | `ALARM` | `A_ENTER_ALARM` (Alarm lamp ON) |
| `WATER_CHANGE` | `E_WC_OFF` | `DAY` | `A_ENTER_DAY` (snaps to `NIGHT` next tick if daylight is off) |
| `ALARM` | `E_ACK_AND_IN_BOUNDS` | `DAY` | `A_EXIT_ALARM` (Alarm lamp OFF; evaluates daylight/WC next tick) |

## Hardware & Status Word Layout

* **Switches (`SWITCHES_REG`):**
  * Bit 0 (`0x1`): `DAYLIGHT`
  * Bit 1 (`0x2`): `FEED`
  * Bit 2 (`0x4`): `WATER_CHANGE`
  * Bit 3 (`0x8`): `ACK`
* **LEDs (`LEDS_REG`):**
  * Bit 0 (`0x1`): `HEATER`
  * Bit 1 (`0x2`): `LIGHT`
  * Bit 2 (`0x4`): `PUMP`
  * Bit 3 (`0x8`): `ALARM_LAMP`
* **32-bit Status Word:**
  * Bits `2..0`: current `state_t` value
  * Bit `3`: `HEATER`
  * Bit `4`: `LIGHT`
  * Bit `5`: `PUMP`
  * Bit `6`: `ALARM_LAMP`
  * Bit `7`: alarm unacknowledged flag (`1` while in `ALARM`, `0` otherwise)

## State Machine Diagram

                      +---- E_TEMP_LOW / E_TEMP_HIGH ----+
                      v                                  |
                  +-------+  E_DAYLIGHT_OFF   +-------+  |
    start ------> |  DAY  | ----------------> | NIGHT |--+
                  |       | <---------------- |       |
                  +-------+   E_DAYLIGHT_ON   +-------+
                   |  ^  ^                     |     |
    E_FEED_PRESSED |  |  | E_WC_OFF            |     | E_FEED_PRESSED
                   |  |  +---------------+     |     |
                   v  | E_FEED_TIMEOUT   |     |     v
              +------------+          +--------------+
              | FEED_PAUSE | -E_WC_ON>| WATER_CHANGE |
              +------------+          +--------------+
                     \                      /
                      \                    /  (E_TEMP_OUT_OF_BOUNDS
                       v                  v    from ANY non-ALARM state)
                            +-------+
                            | ALARM | -- E_ACK_AND_IN_BOUNDS --> DAY
                            +-------+

## Data Structures

* **Primary Store:** Opaque binary search tree storing `record_t` (reading, state, status word) keyed by relative humidity quantized to 1% (`(int)rh_pct`). Smaller keys go left; equal or greater keys go right.
* **Auxiliary Structure:** Opaque sorted dynamic array of `float` humidity readings (starts at capacity `4`, doubles on `realloc`). Uses binary search in `aux_count_above()` to count readings strictly above `95.0%RH`.
* **Report:**When invoked with `--report`, `report_print_q6(store, start_time, stdout)` walks the BST through `store_walk()` (never touching `store_t` internals) and inspects every record where `reading.temp_c < 24.0f`. Because the BST is ordered by relative humidity rather than time, the visitor explicitly tracks the minimum and maximum timestamps (`first_t`, `last_t`) among matching records. It prints:
* Total count of readings with `temp_c < 24.0°C`
* First matching tick (`first_t - start_time`) and its UTC timestamp (`YYYY-MM-DD HH:MM:SS`)
* Last matching tick (`last_t - start_time`) and its UTC timestamp (`YYYY-MM-DD HH:MM:SS`)
* If no readings match, it prints `count=0 (none)`.

## Status Word Bit Layout

| Bits | Width | Field | Notes |
| :---: | :---: | :--- | :--- |
| `2..0` | 3 | `state` | `state_t` enum value (`1`–`5`) |
| `3` | 1 | `HEATER` | `1` = ON, `0` = OFF |
| `4` | 1 | `LIGHT` | `1` = ON, `0` = OFF |
| `5` | 1 | `PUMP` | `1` = ON, `0` = OFF |
| `6` | 1 | `ALARM_LAMP` | `1` = ON, `0` = OFF |
| `7` | 1 | `alarm_unack` | `1` = unacknowledged alarm active, `0` = clear |
| `31..8` | 24 | Reserved | Always `0` |

## The Year 2038 Question

On systems with a 32-bit `time_t`, Unix epoch seconds overflow at `2,147,483,647` (`2038-01-19 03:14:07 UTC`) and wrap to neg values (Dec 1901). On Linux, `time_t` is 64-bit and will not overflow (for billions of years), protecting against the 2038 problem.

## Critique of the Given States

The five given states (`DAY`, `NIGHT`, `FEED_PAUSE`, `WATER_CHANGE`, and `ALARM`) are easy to follow because each maps cleanly to a real aquarium mode, but they flatten two orthogonal concerns—lighting schedule and maintenance/fault overrides—into a single state variable. As a result, `FEED_PAUSE`, `WATER_CHANGE`, and `ALARM` have no memory of whether the tank was in `DAY` or `NIGHT` before they were entered, forcing the controller to either preserve the light LED bit implicitly or always exit back to `DAY` and rely on the next tick to snap back to `NIGHT`. A cleaner design for a real controller would separate the day/night schedule from maintenance and alarm states, or store a `prev_state` variable so exits restore the prior mode immediately without a one-tick flicker.

## 11. Sorted Dynamic Array vs. Unsorted Dynamic Array

Compared to an unsorted dynamic array, the sorted dynamic array trades slower insertions for much faster threshold queries. Inserting into an unsorted dynamic array is O(1) amortized (just append at the end and double on `realloc`), whereas inserting into our sorted dynamic array is O(n) because shifting larger elements up takes linear time on average. However, answering `aux_count_above(a, 95.0f)` on an unsorted array requires a full O(n) linear scan every time, while our sorted array answers it in O(log n) via binary search (and can also answer min, max, or median in O(1)). Both structures use the same O(n) contiguous memory, so the sorted array is the better choice whenever the system runs many threshold or percentile queries relative to inserts, while an unsorted array wins when you only write once and query once at the end.
