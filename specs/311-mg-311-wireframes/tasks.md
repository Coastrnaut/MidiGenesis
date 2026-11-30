# Tasks: MG-311 Wireframes

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/wireframe-check.md
**Tests**: required.

## Phase 1: Setup

- [X] T001 Confirm S382, S387, S388 inform MG-311 in docs/research/sources.json (add MG-311 to S382 informs and feature map); run `python -I scripts/research_check.py`

## Phase 2: Foundational

- [X] T002 Write negative self-test tests/scripts/test_ux_wireframes.py (missing file, wrong size, viewBox mismatch, missing conceptual title, missing visible label, missing header item, unmatched callout, unmatched annotation, unknown capability, font below 12 px, non-grey fill, stale render, missing keyword, missing keyboard annotation)

## Phase 3: User Story 1 - Workspaces (P1)

- [X] T003 [US1] Implement renderer and checker scripts/ux_wireframes.py (render, check) per contracts/wireframe-check.md
- [X] T004 [US1] Record red-phase log .autonomy/evidence/MG-311/red-phase.log
- [X] T005 [US1] Write layout specs for compose, edit, arrange, analyze, history in docs/round3/ux/wireframes/screens.json (regions per MG-309; callouts with action, result, capability; keyboard route per FR-010)

## Phase 4: User Story 2 - First run and recovery (P1)

- [X] T006 [US2] Write first-run and recovery specs in screens.json (offline default, consent; nothing is sent, new revision, retry, discard; banner per FR-012)

## Phase 5: User Story 3 - Annotation links (P2)

- [X] T007 [US3] Render the 14 SVGs and the generated section of docs/round3/ux/wireframes.md; run check until 0 defects; run the MG-310 glossary check over the new document

## Phase 6: Polish

- [X] T008 [P] Research notes docs/round3/research/wireframes.md
- [X] T009 Register `ux.wireframes` and `ux.wireframes_negative` in tests/round3_ux.cmake
- [X] T010 (Release ctest only; native build skipped per lead speed rule 2026-11-30 for design/doc features) Native verification (`ctest -R "^ux\."` Release and core-only) with logs in .autonomy/evidence/MG-311/
- [X] T011 Scoped commit for MG-311

## Dependencies

T001 → T002 → T003 → T004 → T005/T006 → T007 → T009 → T010 → T011; T008 parallel.

## Phase 7: Convergence

- [X] T012 Mark collapsed panels on the root svg (data-collapsed) in scripts/ux_wireframes.py and check that 1280x720 collapses every bottom/collapsible element while 1920x1080 collapses none, with a negative case in tests/scripts/test_ux_wireframes.py per FR-006 (partial)
- [X] T013 Emit the banner as a g.banner group and require it in both recovery SVGs, with a negative case, per FR-012 (partial)
