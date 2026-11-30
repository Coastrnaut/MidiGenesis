# Tasks: MG-307 Music co-creation research

**Input**: specs/307-mg-307-music-co-creation-research/
**Tests**: required (test-first).

## Phase 1: Setup

- [X] T001 Create .autonomy/evidence/MG-307/

## Phase 2: Foundational

- [X] T002 Add MG-307 cases to tests/scripts/test_round3_research_check.py: study rows cut to 4, Limits cell emptied, Verification changed to a value differing from the register, a synthesis theme reduced to one study
- [X] T003 Run the self-test before the note exists; save .autonomy/evidence/MG-307/red.log
- [X] T004 Implement the MG-307 profile in scripts/round3_research_check.py ("Verification equals that source's register verification_level"; "At least 5 rows; at least 2 with full text"; "At least 4 themes; Studies cites at least 2 ids that appear in the study table")

## Phase 3: User Story 1 - study table and synthesis (P1) MVP

- [X] T005 [US1] Write docs/round3/research/music-co-creation.md (Scope and non-goals, Sources, Method, Studies, Synthesis, Limitations, Evidence status)

## Phase 4: User Story 2 - verification (P2)

- [X] T006 [P] [US2] Add S326..S332 (with sample field) to docs/research/sources.json and source-register.md

## Phase 5: User Story 3 - honesty (P3)

- [X] T007 [US3] Evidence status states the studies concern other tools/participants; unverified details labelled

## Phase 6: Polish

- [X] T008 Register research.round3_mg307 in tests/CMakeLists.txt
- [x] T009 Run checkers and self-test; save green.log and notes.txt; commit scoped to MG-307

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005..T007 -> T008 -> T009. MVP: Phases 1-3.

- Lead verification 2026-11-30: closing run/commit tasks confirmed done (feature commit present; logs under .autonomy/evidence/MG-307/); Debug build skipped per owner speed rules, compiled by the lead gate.
