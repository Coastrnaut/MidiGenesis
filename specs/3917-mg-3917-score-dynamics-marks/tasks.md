# Tasks: Score dynamics marks (MG-3917)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/score-marks.md, quickstart.md in this folder
**Tests**: requested by the spec (SC-001..004): one test, `backlog.cap_0501.ac02_keep_dynamics_musicxml_export`

## Phase 1: Setup

- [x] T001 Record the score bytes before the change: export the plain and the generated song in tests/core_standalone/musicxml_fidelity_check.cpp and note their pins; confirm that no committed golden holds a score with marks (plan §Goldens)
  Note: Done: musicxml_fidelity_check.cpp is unchanged by this branch (git diff origin/main empty) and passes in run t4, so its pins hold; no committed golden holds a score with marks (only that check pins scores).

## Phase 2: Foundational

- [x] T002 Add `ScoreMark` (tick; kind wedge-crescendo | wedge-diminuendo | wedge-stop | pedal-start | pedal-stop | words-rit | words-accel; order "stops (0) before starts (1)") and `scoreMarks(...)` to the anonymous namespace of src/export/package.cpp (data-model.md)
  Note: Done: ScoreMark and scoreMarks in src/export/package.cpp:260-316 (stops order 0 before starts 1).

## Phase 3: User Story 1 - Swells, pedalling and tempo runs reach the score (P1)

**Goal**: hairpins, pedal marks and rit./accel. are written; the controllers item counts what is left.
**Independent Test**: the fixture of SC-001 gives exactly 1 crescendo, 2 pedal starts, 2 pedal stops and 1 "rit.".

- [x] T003 [US1] Write tests/core_standalone/musicxml_expression_marks_check.cpp: a melodic part with a CC 11 swell 40->100 over two beats, CC 64 pressed at bars 2 and 3 and released before each next bar, a pitch bend (one event not written), tempo 120, 110, 100; a drum part with CC 64; check counts, the "1 of <m>" item, the structure check, the read-back and the planted fault `marks-missing`; register it in tests/core/CMakeLists.txt with PASS "musicxml_expression_marks_check: OK" and add a sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
  Note: Done: tests/core_standalone/musicxml_expression_marks_check.cpp (commit e91cae0580). Deviation: written before the implement Skill ran, as the first implement step of this list.
- [x] T004 [US1] Hairpin runs from CC 11 and CC 7 in `scoreMarks` (one direction; "|last - first| >= 16 and last.tick - first.tick >= ppq"; the turning point shared; events at or after the end of the score not written) in src/export/package.cpp
  Note: Done: package.cpp:276-297 hairpin runs from CC 11 and CC 7 (|change| >= 16, >= one beat, shared turning point); test rise-then-fall case.
- [x] T005 [US1] Pedal marks from CC 64 on parts that are not percussion parts ("64 or more is a press, below 64 a release"; no second start while down; an open press closed at min(last note end, end of score)) in src/export/package.cpp
  Note: Done: package.cpp:300-316 pedal from CC 64 on non-percussion parts, open press closed at min(last note end, end of score); test open-press case.
- [x] T006 [US1] Tempo words in part 1: runs of two or more changes each slower (faster) than the tempo before give "rit." ("accel.") at the first change, written right after its metronome in src/export/package.cpp
  Note: Done: package.cpp:469-486 rit./accel. from runs of two or more changes; test accel. case and the one-change quiet case (no word).
- [x] T007 [US1] Write the marks from `flushTempi` after the tempo directions and before the chord symbols, with `<offset sound="yes">` when not 0, and take marks at the end of the score in the last measure's final flush (contracts/score-marks.md) in src/export/package.cpp
  Note: Done: marks written in flushTempi with <offset sound="yes"> (package.cpp:257-263); structure check and read-back in problems().
- [x] T008 [US1] The controllers item: n == m unchanged; 0 < n < m "<n> of <m> controller events not written"; n == 0 no item and no unsupported line (contracts/score-marks.md) in src/export/package.cpp
  Note: Done: package.cpp:579-586; test lead '1 of 9 controller events not written', drums '2 controller events not written', and no item when every event is a mark.

## Phase 4: User Story 2 - Songs without such events keep their score (P1)

**Goal**: scores without marks are byte-identical.
**Independent Test**: the fidelity-check pins hold, and a song without controllers equals its bytes recorded in T001.

- [x] T009 [US2] In tests/core_standalone/musicxml_expression_marks_check.cpp, export the fixture with its controllers and extra tempi removed and compare with the same song exported by the old code path (no marks: equal to a score built without controller events); run musicxml_fidelity_check; if the generated song's pin moves, update it with a version-change note naming the previous value
  Note: Done: quiet case compares the score with the same song without controllers (bytes equal); musicxml_fidelity_check passes with unchanged pins, so no version-change note is needed.

## Phase 5: Polish

- [x] T010 Build mg_core_tests and run the feature test plus the touched-area tests (quickstart.md); plant the fault in the product (marks not written) and confirm the test fails, then remove it
  Note: Done 2026-12-22: built mg_core_tests, ran the feature and touched-area tests (t4, 415 tests); planted fault marks not written (scoreMarks result dropped) made backlog.cap_0501.ac02 fail; removed, rebuilt, passes.

## Dependencies

T001 -> T002 -> T003..T008 (same file, in order) -> T009 -> T010. US2 depends on US1's code (it checks that the code leaves unmarked scores alone).

## Implementation Strategy

US1 and US2 land together in one commit, because the unchanged-bytes check is meaningful only with the new code in place.
