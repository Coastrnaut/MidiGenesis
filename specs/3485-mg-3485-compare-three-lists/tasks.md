# Tasks: MG-3485 edit comparison lists notes, notation and expression apart

**Input**: spec.md, plan.md, data-model.md, contracts/three-list-diff.md
**Tests**: requested (test-first): backlog.mg3485.ac01, backlog.mg3485.ac02 in tests/core_standalone/mg3485_three_list_check.cpp

## Phase 1: Setup

- [X] T001 Register the driver mg3485_three_list_check and tests backlog.mg3485.ac01..ac02 in tests/core/CMakeLists.txt, with sorted rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Tests first (US1)

- [X] T002 [US1] Write ac01 (identical pair: three empty lists, summary "notes 0, notation 0, expression 0") and ac02 (7 planted edits: pitch, key, metre with ties, velocity, controller, small timing, a quarter-note move; each in its own list only) in tests/core_standalone/mg3485_three_list_check.cpp

## Phase 3: User Story 1 (P1)

- [X] T003 [US1] Add ListEntry, ThreeListDiff and compareThreeLists in include/midigenesis/workspace/three_list_diff.h and src/workspace/three_list_diff.cpp: fields per data-model.md; tolerance "a sixteenth of ticks per quarter, inclusive"; ties "bar lines inside a note, compared only when start, length and track are unchanged"; lists sorted by note, track, field

## Phase 4: Polish

- [X] T004 Build mg_core_tests through the token, run ^backlog\.mg3485\., the MG-383 version diff tests and ^governance\.(interface_index|r6_test_honesty)$; plant faults (small timing sent to the notes list; ties not computed) and see them caught
- [X] T005 Tick the tasks, remove RESUME.md, commit

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005. MVP: all (one story).
