# Tasks: MG-3111 A notes-per-bar range for a contextual regeneration, with the realised density and "met"

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/steering-range.md](contracts/steering-range.md)

**Feature test regex**: `^backlog\.mg_3111\.ac01(_unchanged|_refusals|_planted)?$`
**Regression regex**: `^(core\.contextual_actions|core\.variant_jobs|backlog\.r8_309\.ac0[12])$`

**Splits**: 3111-gui (studio window slot, about 1 h): range spin boxes in `src/gui/context_action_dialog.cpp`; not in these tasks.

**Planted faults** (`ac01_planted`, each rejected by the ac01 line check; prints `steering_range_check planted: OK (3 rejected)`):
1. range step skipped: the busy fixture's engine notes measured against 2-4 without reshaping -> "not met";
2. a report claiming "met" for 8.00 notes per bar against 2-4 -> the check that parses the value refuses it;
3. realised value over the new notes only: a fixture with one locked note per bar where only the full count lies in range -> refused.

## Phase 1: Setup

- [X] T001 Read `include/midigenesis/generators/steering.h`, `src/generators/steering.cpp` lines 72-290 and `src/orchestration/contextual_actions.cpp` lines 333-380, 448-475, 548-591 against plan.md Design

## Phase 2: Foundational

- [X] T002 In `include/midigenesis/generators/steering.h` add to `Steering` `int perBarLow = 0, perBarHigh = 0;` and `bool hasRange() const { return perBarHigh > 0; }` ("0..0 = no range; otherwise 1 <= low <= high <= 32"); add to `SteeringResult` `double perBar = 0; bool rangeAsked = false;`
- [X] T003 In `src/generators/steering.cpp`: `Steering::text()` adds "L-H notes per bar"; `steeringToJson` writes `"notes_per_bar": {"low": L, "high": H}` only when `hasRange()`; `steeringFromJson` reads it when present and returns `steer.bad` ("the notes-per-bar range needs whole numbers 1 to 32, low not above high") unless whole numbers with 1 <= low <= high <= 32; absent -> 0..0
- [X] T004 In `src/generators/steering.cpp` add `int regionBars(const TimeMap&, Tick begin, Tick end)` = `tickToBar(end - 1).bar - tickToBar(begin).bar + 1`, at least 1

## Phase 3: User Story 1 - Ask for 2-4 notes per bar and see whether it was met (P1)

**Independent test**: `backlog.mg_3111.ac01`

- [X] T005 [US1] In `applySteering` (`src/generators/steering.cpp`), before the `place.pitched` block and only when `hasRange()`: keptStarts = distinct starts of `place.kept` in [begin, end); `hi = max(0, H*bars - keptStarts)`, `lo = max(0, L*bars - keptStarts)`; `makeSparser(e, hi, tm)` when `e.size() > hi`; `makeDenser(e, lo, tm, place.end, place.kept)` when `e.size() < lo` (a fresh start on a kept start's tick is counted twice here, so filling may stop one start short; the report counts distinct starts and stays honest)
- [X] T006 [US1] In `measureSteering`, before the early return for missing notes and only when `hasRange()`: starts = distinct start ticks of the track's notes in [begin, end) in `after`; `r.perBar = starts / bars`; `r.rangeAsked = true`; `r.densityReached = L <= perBar <= H`; append to `r.text` "; X.XX notes per bar (asked L-H): met" or "...: not met" (two decimals); in the later "not reached:" list (around line 326) skip the density entry when `r.rangeAsked`, so "free" is never named as missed
- [X] T007 [US1] In `validateContextRequest` (`src/orchestration/contextual_actions.cpp` line 333): `ctx.steering` "a notes-per-bar range replaces the density choice" when `hasRange()` and density is not Free; `ctx.steering` for bounds outside 1 <= low <= high <= 32 or low > 0 with high 0
- [X] T008 [US1] Create `tests/core_standalone/steering_range_check.cpp` (mg_core only) with cases `ac01`, `ac01_unchanged`, `ac01_refusals`, `ac01_planted` as in plan.md "Tests and planted faults"; fixtures have one track (planted case 3 adds locked notes on it) so the protection step after steering (`src/generators/edit.cpp` line 709) removes nothing; offline route only, no provider seam, no network
- [X] T009 [US1] In `tests/ai_actions.cmake` after the MG-594 block: `mg_test_program(mg_core_tests steering_range_check core_standalone/steering_range_check.cpp)`, link mg_core, `mg_apply_flags`, and a foreach over `ac01;ac01_unchanged;ac01_refusals;ac01_planted` adding `backlog.mg_3111.<case>` with PASS_REGULAR_EXPRESSION `steering_range_check <case>: OK` (planted: `steering_range_check planted: OK [(]3 rejected[)]`), TIMEOUT 300

## Phase 4: Polish

- [X] T010 Build `mg_core_tests` through the build token (`--target mg_core_tests`, `-j 5`); run the feature regex, the regression regex, and `ctest --preset agent-ninja-product` because a CMake file changed (2026-12-30: gate run 20261230T071838Z at 28eb1d3d34, test-product.log: 4 of 4 feature tests and 4 of 4 regression tests Passed, and the whole product run with them, 5987 of 5987)
- [x] T011 (a reading; independent reader: yes, listed the files himself, C:/GIT/MidiGenesis-tmp/closeout/reads-g34.md, sha256 dcea685408, read at fa8b25def2; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) Confirm `git diff` touches no stored fixture, record or golden file (FR-004) (2026-12-30: file lists of abf5523d81 and ec8af64b69 in C:/GIT/MidiGenesis-tmp/closeout/mg3111-t011-files.log: none among them)

## Dependencies

T001 -> T002 -> T003, T004 -> T005, T006 -> T007 -> T008 -> T009 -> T010, T011. T007 can run beside T005-T006 (different file).

## Implementation strategy

One increment; the GUI split follows separately.
