# Tasks: The kit's key map finds a lane by name, code or number, never by words

**Input**: Design documents from `/specs/4847-mg-4847-keymap-lanes-by-number/`

**Tests**: asked for by the specification (table of planted faults).

## Phase 1: Setup

- [x] T001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5460-5466 Passed) Give the test maps that lived on the word step the exact track names in `tests/analysis/must_sound_check.cpp` and `scripts/experiments/review/tests/{silent_keys,sound_parity}_test.py`

## Phase 2: Foundational

- [x] T002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: must_sound.cpp:308-310, 559, 735, 802, 839; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5460-5466 Passed) Replace `laneFor` by `LaneFinder` (exact name, code from `chart::dialectInfo`, number; two entries with one number give none) in `src/analysis/must_sound.cpp`, used by `silentNew`, `lengthCheck` and `absoluteSound`

## Phase 3: User Story 1 - Each lane is compared with its own entry (P1)

**Goal**: no lane is missed and none gets another instrument's entry. **Independent test**: `ctest -R analysis.must_sound_lane_lookup`

- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5460-5466 Passed) Test the table of `contracts/lane-lookup.md` in `laneLookup` of `tests/analysis/must_sound_check.cpp` and register the case in `tests/analysis/CMakeLists.txt`

## Phase 4: User Story 2 - A map for the other dialect judges nothing (P1)

**Goal**: "pending" and a reason. **Independent test**: the last cases of `laneLookup`

- [x] T004 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: factory_post.cpp:593, 674, 781-791; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5460-5466, 3935, 3936 Passed) Add `keymapUnused` and let `soundStatus` answer `pending` for it in `src/analysis/must_sound.cpp` and `include/midigenesis/analysis/must_sound.h`
- [x] T005 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: review_evidence.py:1293, 1355, 1539, 1677; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 680, 3906, 3913, 3900, 3914, 3899 Passed) Give `keymap_unused` and `reason` in `src/cli/studio/studio_sound.cpp`
- [x] T006 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: factory_post.cmake:253-255, a funk reply with a map of the industrial dialect; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 3935 Passed) Give `sound.reason` in `src/orchestration/factory_post.cpp`, and test it with a funk reply and an industrial map in `tests/cli/factory_post.cmake`

## Phase 5: User Story 3 - Both checkers still agree (P2)

**Goal**: equal fields. **Independent test**: `ctest -R "cli.sound_parity|silent_keys"`

- [x] T007 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5460-5466, 5481, 5482 Passed) Add `keymap_lane` and use it in the three places of `scripts/experiments/review/review_evidence.py`
- [x] T008 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5460-5466, 5481, 5482 Passed) Add the cases by code, by number, one number twice and other dialect to `scripts/experiments/review/tests/sound_parity_test.py`, and the rule's own cases to `silent_keys_test.py`

## Phase 6: Polish

- [x] T009 [P] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: docs/cli/README.md:4379, 4452) Say in `docs/cli/README.md` how a lane is found and what happens with a map of the other dialect
- [x] T012 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5460-5466, 3935, 3936 Passed) Name the rule in `sound.lane_rules` (`src/orchestration/factory_post.cpp`), leave it out for an older record and explain a different sound result in `src/orchestration/factory_reprove.cpp`; test both in `tests/core_standalone/factory_reprove_check.cpp` and say it in `docs/cli/README.md`
- [x] T010 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5460-5466, 3935, 3936, 680, 3906, 3913, 3900, 3914, 3899, 5481, 5482 Passed) Build, and run the tests of `quickstart.md` green
- [x] T011 (independent reader, by reading, no fault was run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 5491, 3932, 3925 and 685 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) Run each planted fault of the specification's table red and take it back

## Dependencies

T001 and T002 come first. T003 needs T002. T004 needs T002; T005 and T006 need T004. T007 and T008 go together. T010 needs all of them, T011 needs T010.

**Parallel**: T009 beside anything. **First useful part**: phases 1 to 3.
