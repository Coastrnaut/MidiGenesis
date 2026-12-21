# Tasks: What the directions of a plan really change

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/effects.md](contracts/effects.md)

## Phase 1: Foundation

- [x] T001 The chord that sounds in a span, from the pitched tracks, as a function of `src/analysis/import_estimate.cpp` and its header; the import estimate keeps its results (FR-006)

## Phase 2: User Story 1 (P1), which directions change the song

**Goal**: every direction with its measured effect. **Independent test**: `backlog.r8_366.ac02`, `.ac04`, `.ac06`.

- [x] T002 [US1] Report in `include/midigenesis/mgl/direction_effects.h` and `src/mgl/direction_effects.cpp`: list the directions, compile without each one, compare notes and controllers, what each kind is meant to change, warnings with the existing code, reason of a compile warning at the same place, "not measured" (FR-001 to FR-004)
- [x] T003 [US1] Cases `ac02` (inert constructs beyond tension and cadence are listed), `ac04` (each kind once acting and once inert) and `ac06` (one value changed: the meant output changes or a named warning) in `tests/core_standalone/direction_effects_check.cpp` with their planted faults; register in `tests/mgl/CMakeLists.txt` (SC-001)

## Phase 3: User Story 2 (P1), ramp ends and cadences from the notes

**Goal**: measured ends and heard chords. **Independent test**: `backlog.r8_366.ac03`, `.ac07`.

- [x] T004 [US2] Ramp ends and heard cadences in `src/mgl/direction_effects.cpp` (FR-005, FR-006)
- [x] T005 [US2] Cases `ac03` (ramp ends and cadence effect on named plans; planted: only a count) and `ac07` (cadence at bar 16, four types; planted: changed notes at bar 16) in the same test file (SC-002, SC-003)

## Phase 4: User Story 3 (P2), tension and energy apart

**Goal**: rules 3. **Independent test**: `backlog.r8_366.ac08`.

- [x] T006 [US3] Sound rules 3 and the mark `3` in `src/mgl/compiler.cpp` and `include/midigenesis/mgl/compiler.h`; `--sound-rules 3` in `src/cli/mgl_cli.cpp`; a stored song is replayed with the rules of its mark in `src/cli/studio/studio_reproduce.cpp`; text of the mark in `src/mgl/diagnostic_registry.cpp` (FR-007, FR-008)
- [x] T007 [US3] Case `ac08`: the four combinations of ENERGY and TENSION, rules 2 unchanged, the mark, replay; planted: tension follows energy (rules 2) (SC-004, SC-005)

## Phase 5: Command and proof

- [x] T008 `mgl effects` with text and JSON in `src/cli/mgl_cli.cpp`; tests `cli.mgl_effects_*` in `tests/mgl/CMakeLists.txt` (FR-009)
- [x] T009 Documentation in `docs/mgl/README.md`; interface index, honesty list and dropped-test list
- [x] T010 Build; run the seven tests, the MGL, CLI, tension, cadence, replay and corpus tests; record results here

## Dependencies

T001 before T004. T002 before T003, T004 and T008. T006 before T007. T009 and T010 last. T006 can be done beside T002 (other files).

## Implementation strategy

User Story 1 is the smallest useful part. User Story 2 adds measured values to the same report. User Story 3 stands alone.

Results 2026-12-21 on the merged branch: backlog.r8_366.ac02 to ac08, cli.mgl_effects_text/json/rules, core.r6_tension_realised, core.r6_cadence_realised, core.mg2639_cadence_evidence passed; replay and corpus tests passed (330 of 330 before the merge); full suites as in MG-3828.
