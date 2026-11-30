# Tasks: MG-303 Task analysis

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/document-format.md, quickstart.md
**Tests**: required (constitution V, FR-007). Test-first with red log.

## Phase 1: Setup

- [X] T001 Add source S303 to docs/research/sources.json and docs/research/source-register.md (round-3 table row MG-303); write docs/round3/research/mg-303-task-analysis.md
- [X] T002 Create .autonomy/evidence/MG-303/

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/scripts/test_task_analysis_check.py: on a copy of the committed document, each mutation must fail with a named ERROR: unknown reference; step row without reference; step ids not consecutive; diagram missing a step node; extra N/E/F node in diagram; summary count mismatch; Who value outside {novice, experienced, both}; journey missing; "Addressed by" outside MG-302..MG-581; target verdict inconsistent; and the committed document passes
- [X] T004 Register `ux.task_analysis` and `ux.task_analysis_negative` in the Python governance block of tests/CMakeLists.txt; run before implementation; save red log .autonomy/evidence/MG-303/red-phase.log

## Phase 3: User Story 1 - journeys mapped (P1)

- [X] T005 [US1] Implement scripts/task_analysis_check.py (`parse`, `check`, CLI per contracts/document-format.md; step Method in {menu, button, shortcut, typing, dialog, selection, view}; Primary in {yes, no})
- [X] T006 [US1] Write docs/round3/ux/task-analysis.md J1..J6 with goal, preconditions, "Completable today", Mermaid flowchart, novice and experienced tables using MG-302 inventory ids

## Phase 4: User Story 2 - failure points (P1)

- [X] T007 [US2] Add failure tables per journey (Who in {novice, experienced, both}; Addressed by MG-302..MG-581), covering FR-009 items

## Phase 5: User Story 3 - targets (P2)

- [X] T008 [US3] Add `## Summary` and `## Round 3 targets` tables; checker recomputes counts and verdicts

## Phase 6: Polish

- [X] T009 (Debug skipped per lead speed rule) Release build with -j 8, `ctest --preset windows-msvc-release -j 8 -R "ux\.|governance\.research"`, research_check; logs and summary under .autonomy/evidence/MG-303/
- [X] T010 Commit scoped MG-303 changes (no ledger edits)

## Dependencies

T001-T002 -> T003-T004 (red) -> T005 -> T006 -> T007 -> T008 -> T009 -> T010.

## Requirement map

FR-001/002/003 -> T005/T006; FR-004/009 -> T007; FR-005/006 -> T008; FR-007 -> T003/T004/T005; FR-008/010 -> T006/T009.

## Optional real validation

- Owner walkthrough of the six journeys on the desktop (not required; not claimed).

## Phase 7: Convergence

- [X] T011 Add a J3 failure point for the missing reject control in the composer workbench and state the reject part of the "audition/reject <=1" target (session reject = 1 action in J4 N4; workbench has none) in docs/round3/ux/task-analysis.md per SC-004 (partial)
