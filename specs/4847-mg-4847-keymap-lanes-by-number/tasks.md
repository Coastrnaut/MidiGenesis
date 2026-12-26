# Tasks: The kit's key map finds a lane by name, code or number, never by words

**Input**: Design documents from `/specs/4847-mg-4847-keymap-lanes-by-number/`

**Tests**: asked for by the specification (table of planted faults).

## Phase 1: Setup

- [ ] T001 Give the test maps that lived on the word step the exact track names in `tests/analysis/must_sound_check.cpp` and `scripts/experiments/review/tests/{silent_keys,sound_parity}_test.py`

## Phase 2: Foundational

- [ ] T002 Replace `laneFor` by `LaneFinder` (exact name, code from `chart::dialectInfo`, number; two entries with one number give none) in `src/analysis/must_sound.cpp`, used by `silentNew`, `lengthCheck` and `absoluteSound`

## Phase 3: User Story 1 - Each lane is compared with its own entry (P1)

**Goal**: no lane is missed and none gets another instrument's entry. **Independent test**: `ctest -R analysis.must_sound_lane_lookup`

- [ ] T003 [US1] Test the table of `contracts/lane-lookup.md` in `laneLookup` of `tests/analysis/must_sound_check.cpp` and register the case in `tests/analysis/CMakeLists.txt`

## Phase 4: User Story 2 - A map for the other dialect judges nothing (P1)

**Goal**: "pending" and a reason. **Independent test**: the last cases of `laneLookup`

- [ ] T004 [US2] Add `keymapUnused` and let `soundStatus` answer `pending` for it in `src/analysis/must_sound.cpp` and `include/midigenesis/analysis/must_sound.h`
- [ ] T005 [US2] Give `keymap_unused` and `reason` in `src/cli/studio/studio_sound.cpp`
- [ ] T006 [US2] Give `sound.reason` in `src/orchestration/factory_post.cpp`, and test it with a funk reply and an industrial map in `tests/cli/factory_post.cmake`

## Phase 5: User Story 3 - Both checkers still agree (P2)

**Goal**: equal fields. **Independent test**: `ctest -R "cli.sound_parity|silent_keys"`

- [ ] T007 [US3] Add `keymap_lane` and use it in the three places of `scripts/experiments/review/review_evidence.py`
- [ ] T008 [US3] Add the cases by code, by number, one number twice and other dialect to `scripts/experiments/review/tests/sound_parity_test.py`, and the rule's own cases to `silent_keys_test.py`

## Phase 6: Polish

- [ ] T009 [P] Say in `docs/cli/README.md` how a lane is found and what happens with a map of the other dialect
- [ ] T012 [US2] Name the rule in `sound.lane_rules` (`src/orchestration/factory_post.cpp`), leave it out for an older record and explain a different sound result in `src/orchestration/factory_reprove.cpp`; test both in `tests/core_standalone/factory_reprove_check.cpp` and say it in `docs/cli/README.md`
- [ ] T010 Build, and run the tests of `quickstart.md` green
- [ ] T011 Run each planted fault of the specification's table red and take it back

## Dependencies

T001 and T002 come first. T003 needs T002. T004 needs T002; T005 and T006 need T004. T007 and T008 go together. T010 needs all of them, T011 needs T010.

**Parallel**: T009 beside anything. **First useful part**: phases 1 to 3.
