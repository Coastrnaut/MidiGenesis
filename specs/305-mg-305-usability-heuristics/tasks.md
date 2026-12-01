# Tasks: MG-305 Usability heuristics

**Input**: specs/305-mg-305-usability-heuristics/ (spec, plan, research, data-model, contracts, quickstart)
**Tests**: required (test-first); red log before the note.

## Phase 1: Setup

- [X] T001 Create .autonomy/evidence/MG-305/

## Phase 2: Foundational

- [X] T002 Add MG-305 cases to tests/scripts/test_round3_research_check.py: unknown identifier in evidence, missing evidence file, line beyond file length, severity order broken, coverage row H6 removed, reproduction steps without "2.", finding heuristic not reflected in coverage row
- [X] T003 Run the self-test before the note exists; save .autonomy/evidence/MG-305/red.log
- [X] T004 Implement the MG-305 profile in scripts/round3_research_check.py per data-model.md ("IDs H1..H10 and C1..C8 exactly once"; "Severity integer 1..4; rows non-increasing"; "at least one backticked path:line; 1 <= line <= line count"; "every other backticked token without / must occur in at least one cited file"; "Reproduction steps: at least 1. and 2."; "Features: MG-302..MG-581"; Method mentions "one evaluator" and the reviewed revision)

## Phase 3: User Story 1 - prioritized findings (P1) MVP

- [X] T005 [US1] Inspect src/gui/mainwindow.cpp, src/gui/editors.cpp, src/gui/document.cpp, src/gui/composer_session.cpp, src/gui/composer_workbench.cpp and record verified findings
- [X] T006 [US1] Write docs/round3/research/usability-heuristics.md (Scope and non-goals, Sources, Method, Heuristic coverage, Findings, Positive observations, Limitations, Evidence status)

## Phase 4: User Story 2 - grounded evidence (P2)

- [X] T007 [P] [US2] Add S313..S317 to docs/research/sources.json and docs/research/source-register.md (Round 3 fields, informs MG-305)
- [X] T008 [US2] Run the MG-305 profile and fix every evidence error at the reviewed revision

## Phase 5: User Story 3 - honesty (P3)

- [X] T009 [US3] Evidence status section with marker sentence; Method discloses one evaluator, source inspection, no screenshots

## Phase 6: Polish

- [X] T010 Register research.round3_mg305 in tests/CMakeLists.txt with PASS_REGULAR_EXPRESSION
- [x] T011 Run research_check, the self-test, ctest -R research (Release), builds as available; save logs to .autonomy/evidence/MG-305/
- [x] T012 Write .autonomy/evidence/MG-305/notes.txt and commit scoped to MG-305

## Optional real validation (not automated, not claimed)

- Owner re-rating of severities and owner walkthrough of the reproduction steps (MG-569).

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006..T009 -> T010 -> T011 -> T012. MVP: Phases 1-3.

- Lead verification 2026-11-30: closing run/commit tasks confirmed done (feature commit present; logs under .autonomy/evidence/MG-305/); Debug build skipped per owner speed rules, compiled by the lead gate.
