# Tasks: Score dynamics marks (MG-3917)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/score-marks.md, quickstart.md in this folder
**Tests**: requested by the spec (SC-001..004): one test, `backlog.cap_0501.ac02_keep_dynamics_musicxml_export`

## Phase 1: Setup

- [ ] T001 Record the score bytes before the change: export the plain and the generated song in tests/core_standalone/musicxml_fidelity_check.cpp and note their pins; confirm that no committed golden holds a score with marks (plan §Goldens)

## Phase 2: Foundational

- [ ] T002 Add `ScoreMark` (tick; kind wedge-crescendo | wedge-diminuendo | wedge-stop | pedal-start | pedal-stop | words-rit | words-accel; order "stops (0) before starts (1)") and `scoreMarks(...)` to the anonymous namespace of src/export/package.cpp (data-model.md)

## Phase 3: User Story 1 - Swells, pedalling and tempo runs reach the score (P1)

**Goal**: hairpins, pedal marks and rit./accel. are written; the controllers item counts what is left.
**Independent Test**: the fixture of SC-001 gives exactly 1 crescendo, 2 pedal starts, 2 pedal stops and 1 "rit.".

- [ ] T003 [US1] Write tests/core_standalone/musicxml_expression_marks_check.cpp: a melodic part with a CC 11 swell 40->100 over two beats, CC 64 pressed at bars 2 and 3 and released before each next bar, a pitch bend (one event not written), tempo 120, 110, 100; a drum part with CC 64; check counts, the "1 of <m>" item, the structure check, the read-back and the planted fault `marks-missing`; register it in tests/core/CMakeLists.txt with PASS "musicxml_expression_marks_check: OK" and add a sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [ ] T004 [US1] Hairpin runs from CC 11 and CC 7 in `scoreMarks` (one direction; "|last - first| >= 16 and last.tick - first.tick >= ppq"; the turning point shared; events at or after the end of the score not written) in src/export/package.cpp
- [ ] T005 [US1] Pedal marks from CC 64 on parts that are not percussion parts ("64 or more is a press, below 64 a release"; no second start while down; an open press closed at min(last note end, end of score)) in src/export/package.cpp
- [ ] T006 [US1] Tempo words in part 1: runs of two or more changes each slower (faster) than the tempo before give "rit." ("accel.") at the first change, written right after its metronome in src/export/package.cpp
- [ ] T007 [US1] Write the marks from `flushTempi` after the tempo directions and before the chord symbols, with `<offset sound="yes">` when not 0, and take marks at the end of the score in the last measure's final flush (contracts/score-marks.md) in src/export/package.cpp
- [ ] T008 [US1] The controllers item: n == m unchanged; 0 < n < m "<n> of <m> controller events not written"; n == 0 no item and no unsupported line (contracts/score-marks.md) in src/export/package.cpp

## Phase 4: User Story 2 - Songs without such events keep their score (P1)

**Goal**: scores without marks are byte-identical.
**Independent Test**: the fidelity-check pins hold, and a song without controllers equals its bytes recorded in T001.

- [ ] T009 [US2] In tests/core_standalone/musicxml_expression_marks_check.cpp, export the fixture with its controllers and extra tempi removed and compare with the same song exported by the old code path (no marks: equal to a score built without controller events); run musicxml_fidelity_check; if the generated song's pin moves, update it with a version-change note naming the previous value

## Phase 5: Polish

- [ ] T010 Build mg_core_tests and run the feature test plus the touched-area tests (quickstart.md); plant the fault in the product (marks not written) and confirm the test fails, then remove it

## Dependencies

T001 -> T002 -> T003..T008 (same file, in order) -> T009 -> T010. US2 depends on US1's code (it checks that the code leaves unmarked scores alone).

## Implementation Strategy

US1 and US2 land together in one commit, because the unchanged-bytes check is meaningful only with the new code in place.
