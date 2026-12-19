# Tasks: chart-import names lanes by part (MG-3728)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md
**Tests**: requested (ledger AC-1..AC-4, research P8), planted MIDI only.

## Phase 1: Setup

- [X] T001 Read the MG-3714 importer and its tests (src/mgl/chart_import.cpp, tests/mgl/chart_import_check.cpp, tests/cli/chart_import.cmake); no new files needed

## Phase 2: Foundational

- [X] T002 Key parts by (source track, channel), ordered by track then channel; record each track's first non-empty FF03 ("track without one gives no name (null in the report)"); channel program = "the program in effect on that channel at the channel's first note", in src/mgl/chart_import.cpp
- [X] T003 Split lane choice into: overlap packing per part (slot count), then primary lanes in three passes, then extra slots from the pools, in src/mgl/chart_import.cpp

## Phase 3: User Story 1 - named tracks (P1)

- [X] T004 [US1] Name rule (research R1: exact dialect track name, lane code, or "NN Name" with first-word match; case-insensitive, trimmed) in src/mgl/chart_import.cpp
- [X] T005 [US1] Planted test: "17 Trumpet" ch2 + "08 Electric bass" ch8 -> TPT / BASS, lane_from track_name; named drum tracks on ch10 -> KICK / SNARE / HATS, in tests/mgl/chart_import_check.cpp

## Phase 4: User Story 4 - export puts lanes on their tracks (P1)

- [X] T006 [US4] Planted test: import then compile; the trumpet notes are on the track named "17 Trumpet" and bass notes on "08 Electric bass, finger and slap", in tests/mgl/chart_import_check.cpp

## Phase 5: User Story 2 - program fallback (P2)

- [X] T007 [US2] Program tables (research R2, both dialects, all 128 programs) and drum-pitch rule (R3) plus diagnostic chart.import.lane_by_program in src/mgl/chart_import.cpp
- [X] T008 [US2] Planted test: unnamed programs 56 / 33 -> TPT / BASS with lane_by_program count 2; unnamed drum part with most frequent pitch 38 -> SNARE (drum_pitch), in tests/mgl/chart_import_check.cpp

## Phase 6: User Story 3 - order with a warning (P3)

- [X] T009 [US3] Order fallback with diagnostic chart.import.lane_by_order; report parts gain track, track_name, lane_from; report gains diagnostics[] {code, count, track}, in src/mgl/chart_import.cpp
- [X] T010 [US3] CLI prints `warning: chart.import.lane_by_order: ...` on stderr, exit 0, in src/cli/main.cpp
- [X] T011 [US3] Planted tests: core report lists lane_by_order (tests/mgl/chart_import_check.cpp); CLI stderr has the warning and exit is 0 (tests/cli/chart_import.cmake)

## Phase 7: Polish

- [X] T012 Build mg_core_tests and midigenesis; run core.chart_import and cli.chart_import; fix regressions in existing MG-3714 cases
- [X] T013 Update the header comment of include/midigenesis/mgl/chart_import.h for the part and lane rule

## Dependencies

T002-T003 before all stories; US1 before US4; US2 and US3 after T003; T012 last.
Parallel: test tasks T005/T008/T011 touch one file, so they are sequential; T010 [CLI] is independent of T007.

## Strategy

MVP = US1 + US4 (named lanes and correct export tracks); then US2, US3.

## Phase 8: Convergence

- [X] T014 Reconcile US4/AC1's exported bass track name with MG-3729 (a source name that differs from the dialect's is kept through LANE name=, so the test sees "08 Electric bass"); note it in spec.md under Clarifications per US4/AC1 (contradicts)
