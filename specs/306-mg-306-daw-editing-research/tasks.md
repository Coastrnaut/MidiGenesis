# Tasks: MG-306 DAW editing research

**Input**: specs/306-mg-306-daw-editing-research/
**Tests**: required (test-first).

## Phase 1: Setup

- [X] T001 Create .autonomy/evidence/MG-306/

## Phase 2: Foundational

- [X] T002 Add MG-306 cases to tests/scripts/test_round3_research_check.py: no-copy sentence removed, unverified marker removed from a line citing S322, convention rows cut below 8, empty MidiGenesis decision cell, alternative decision outside the allowed set
- [X] T003 Run the self-test before the note exists; save .autonomy/evidence/MG-306/red.log
- [X] T004 Implement the MG-306 profile in scripts/round3_research_check.py ("At least 8 rows; all cells non-empty"; "Any line citing a bibliographic-record source must contain unverified"; "Decision one of adopt, adopt as option, reject, defer"; "At least 4 of the 5 DAW columns backed by a non-bibliographic cited source")

## Phase 3: User Story 1 - conventions (P1) MVP

- [X] T005 [US1] Write docs/round3/research/daw-editing.md: Scope and non-goals, Sources, Method, Convention comparison, Alternatives, Assets and copying, Limitations, Evidence status

## Phase 4: User Story 2 - provenance (P2)

- [X] T006 [P] [US2] Add S320..S325 to docs/research/sources.json and source-register.md (Round 3 fields, informs MG-306)

## Phase 5: User Story 3 - alternatives (P3)

- [X] T007 [US3] Alternatives table with benefits, costs and decision in docs/round3/research/daw-editing.md

## Phase 6: Polish

- [X] T008 Register research.round3_mg306 in tests/CMakeLists.txt
- [x] T009 Run checkers, self-test and ctest -R research; save .autonomy/evidence/MG-306/green.log and notes.txt; commit scoped to MG-306

## Optional real validation

- Owner or lead opens the Logic Pro page in a browser to verify S322 content (not automated).

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005..T007 -> T008 -> T009. MVP: Phases 1-3.

- Lead verification 2026-11-30: closing run/commit tasks confirmed done (feature commit present; logs under .autonomy/evidence/MG-306/); Debug build skipped per owner speed rules, compiled by the lead gate.
