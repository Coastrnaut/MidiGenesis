# Tasks: MG-308 Accessibility research

**Input**: specs/308-mg-308-accessibility-research/
**Tests**: required (test-first).

## Phase 1: Setup

- [X] T001 Create .autonomy/evidence/MG-308/

## Phase 2: Foundational

- [X] T002 Add MG-308 cases to tests/scripts/test_round3_research_check.py: ratio altered by 0.5, result flipped, every 2.5.7 reference removed, a Test cell without Automated:/Manual: prefix
- [X] T003 Run the self-test before the note exists; save .autonomy/evidence/MG-308/red.log
- [X] T004 Implement the MG-308 profile in scripts/round3_research_check.py ("Ratio N.NN:1 equal (+/- 0.01) to the WCAG recomputation"; "Result meets iff ratio >= target else below"; "union over rows covers 1.1.1, 1.3.1, 1.4.1, 1.4.3, 1.4.11, 2.1.1, 2.1.2, 2.1.4, 2.2.2, 2.4.3, 2.4.7, 2.4.11, 2.5.7, 2.5.8, 3.3.1, 4.1.2, 4.1.3"; "at least 20 rows"; "Test starts with Automated: or Manual:"; Colour source evidence verified as in MG-305)

## Phase 3: User Story 1 - desktop checklist (P1) MVP

- [X] T005 [US1] Write docs/round3/research/accessibility.md (Scope and non-goals, Sources, Method, Desktop checklist, Contrast measurements, Limitations, Evidence status)

## Phase 4: User Story 2 - computed contrast (P2)

- [X] T006 [US2] Compute contrast rows from src/gui/mainwindow.cpp theme constants and the src/gui/editors.cpp note alpha rule; record the blending assumption
- [X] T007 [P] [US2] Add S335..S344 to docs/research/sources.json and source-register.md

## Phase 5: User Story 3 - evidence separation (P3)

- [X] T008 [US3] Label manual checks Manual:, state that no manual review was performed in this feature

## Phase 6: Polish

- [X] T009 Register research.round3_mg308 in tests/CMakeLists.txt
- [x] T010 Run checkers, self-test and ctest -R research plus native builds as available; save logs; commit scoped to MG-308

## Optional real validation

- Owner Narrator smoke script, Accessibility Insights FastPass and the four Windows contrast themes (manual; MG-540).

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005..T008 -> T009 -> T010. MVP: Phases 1-3.

- Lead verification 2026-11-30: closing run/commit tasks confirmed done (feature commit present; logs under .autonomy/evidence/MG-308/); Debug build skipped per owner speed rules, compiled by the lead gate.
