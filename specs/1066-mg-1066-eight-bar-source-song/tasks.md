# Tasks: Eight-bar source to song (MG-1066)

**Input**: spec.md, plan.md, data-model.md, contracts/song_from_source.md, research.md, quickstart.md
**Tests**: required (independent tick table, planted faults, SC-001..005).

## Phase 1: Setup

- [X] T001 Register `core.song_from_source` (mg_core_tests runner, PASS regex `song_from_source_check: OK`, TIMEOUT 600) in tests/song_from_source.cmake, included from tests/CMakeLists.txt

## Phase 2: Foundational (shared runner, split part a)

- [X] T002 Declare RoleLane, roleLane, roleSectionInput and scaleSectionVelocity in include/midigenesis/generators/song.h
- [X] T003 Move the lane, strategy-input and velocity-scaling steps of composeSong into those functions in src/generators/song.cpp with the same order of operations; rebuild and keep the 10 `core.rhythm_guide` parity pins and its coordinated cases passing (FR-009)
- [X] T004 Declare SourceSection (bars "1..512", energy "0..1", transitionIn "none | fill | pickup", carriesSource default true), SongFromSourceRequest (source "exactly 8 bars, >= 1 chord", sections "1..32", requestedBars "= sum, <= 512"), SongFromSourceReport, ArmSummary, ArmComparison, songFromSource, repeatOnly, diagnoseArrangement and compareArms in include/midigenesis/arrange/song_from_source.h

## Phase 3: User Story 1 - 64 bars from an 8-bar locked hook (P1)

- [X] T005 [US1] Write the hand source (locked Lead hook, Chords track, chord list over 8 bars, 4/4 at 480 PPQ) and the US1 case in tests/core_standalone/song_from_source_check.cpp: 64 bars, 5 sections in order with labels/bars/energies, no note past bar 64, chords every 8 bars against an independent per-bar tick table, protected hook copies exact and locked in every carrying section; refusals bad_source (7 bars; a note past bar 8), no_harmony, bar_mismatch, bad_sections (0 sections, 0 bars, unknown transition, transition into the first section); the same request twice gives identical SMF bytes (FR-010)
- [X] T006 [US1] Implement validation, time map, tiled chords, source copy and generated roles via the shared runner in src/arrange/song_from_source.cpp
- [X] T007 [US1] Implement repeatOnly and the truncated / repeat_only / protected_changed checks of diagnoseArrangement in src/arrange/song_from_source.cpp; test: clean song has 0 findings, 56-bar cut -> arrangement.truncated, repeatOnly -> arrangement.repeat_only

## Phase 4: User Story 2 - role dropout (P1)

- [X] T008 [US2] Test: break without Drums -> no Drums note starting in the break, Drums in build/chorus/final with re-entry at the final's first bar; removed chorus drums -> arrangement.role_missing (chorus, Drums); planted break drum note -> arrangement.role_unexpected
- [X] T009 [US2] Implement role_missing and role_unexpected (Transitions track excluded, transition windows excluded) in src/arrange/song_from_source.cpp

## Phase 5: User Story 3 - transitions (P2, split part b)

- [X] T010 [US3] Test: chorus fill and final pickup; event diff against the same request without transitions lies only in the two 4-beat windows; fill in Drums, pickup in Transitions; protected notes and chords unchanged; fill after a drum-less section skipped with a report note; planted out-of-window Transitions note -> arrangement.transition_scope; changed protected note -> arrangement.protected_changed
- [X] T011 [US3] Implement transitions (generateTransition fill/pickup, window = last 4 beats before the boundary) and the transition_scope check in src/arrange/song_from_source.cpp

## Phase 6: User Story 4 - baseline (P2)

- [X] T012 [US4] Test: compareArms returns repeat_only, existing, proposed in order with sha, bars, roles per section, finding count and the uncertainty note; no winner/rank/score field exists in ArmComparison; a repeat run is byte-identical
- [X] T013 [US4] Implement compareArms in src/arrange/song_from_source.cpp (single seed, no search)

## Phase 7: Polish

- [ ] T014 Build and run `^core\.(song_from_source|rhythm_guide)$`, `^(governance|docs)\.` and the song/engine/golden areas through the tokens; logs under specs/1066-mg-1066-eight-bar-source-song/evidence/
- [ ] T015 Run quickstart.md; tick tasks

## Dependencies

T001 -> T002 -> T003 -> T004 -> US1 (T005 -> T006 -> T007) -> US2 (T008 -> T009) -> US3 (T010 -> T011) -> US4
(T012 -> T013) -> T014 -> T015. All tasks touch the same two source files or the one test file, so no [P] markers.

## Implementation strategy

MVP = shared runner + US1 + US2 (split part a); then transitions and the baseline (part b).

## Phase 8: Convergence

- [ ] T016 Refuse with `score.channels_exhausted` (no output) when a new melodic track finds no free channel, instead of reusing channel 15, in src/arrange/song_from_source.cpp, with a test of 16 melodic tracks in tests/core_standalone/song_from_source_check.cpp per Clarifications (track order and channels: existing channel assignment) (partial)
- [ ] T017 Test the partial-cycle edge cases (a 12-bar carrying section holds 1.5 source cycles, a 4-bar one the first 4 bars) with independent tick tables in tests/core_standalone/song_from_source_check.cpp per Edge Cases (partial)
