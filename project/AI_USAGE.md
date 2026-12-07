# AI Usage Log

## Tools Used
* **Gemini**: Used to review module boundaries, brainstorm FSM edge cases and scenario inputs, scaffold unit/regression tests, and check `SPEC.md` against the Project 28 specification.

## What AI Was Used For
* Checking opaque-type interfaces (`store_t`, `aux_t`) and `store_walk()` callback design so `report.c` never accesses BST internals.
* Drafting unit test cases in `tests/test_project.c` (clock rollovers, `record_compare` boundaries, BST height/duplicates, binary search edge cases) and the 7 scenario regression tests in `scenarios/`.
* Formatting `SPEC.md`, and `Makefile` targets (`test`, `memcheck`).

## Something the Tool Got Wrong
* When drafting the transition table for `SPEC.md`, Gemini initially listed `FEED_PAUSE`, `WATER_CHANGE`, and `ALARM` as transitioning directly to `DAY / NIGHT` and omitted the `E_TEMP_LOW` / `E_TEMP_HIGH` heater hysteresis transitions in `FEED_PAUSE`. I caught the mismatch by comparing the table directly against my actual transition array in `fsm.c`, where all three exit to `DAY` (and snap to `NIGHT` on the next tick if `DAYLIGHT` is off) and `FEED_PAUSE` still runs heater hysteresis.
* During `make memcheck`, the `test` target initially omitted `$(TARGET)` as a prerequisite, causing `regress.sh` to fail with `./aquarium: not found` after `make clean`. Adding `$(TARGET)` to `test: $(TARGET) $(TESTBIN)` fixed the build order.