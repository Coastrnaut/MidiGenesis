# Tasks: MG-452 Plan editing

**Input**: spec.md, plan.md, data-model.md, contracts/plan-editing.md, research.md, quickstart.md
**Tests**: required (constitution V, test-first). Red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Create tests/composer_review.cmake registering `core.plan_editing` (Qt-free) and include it from tests/CMakeLists.txt
- [X] T002 [P] Register research source S810 in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/mg-452-plan-editing.md

## Phase 2: Foundational

- [X] T003 Declare the contract in include/midigenesis/orchestration/plan_editing.h (PlanBrief, PlanSection, PlanDraft, PlanDiagnostic, PlanPreview, PlanRecord, LoadedPlan, PlanStart, PlanEditor) with stub definitions in src/orchestration/plan_editing.cpp that return failures
- [X] T004 Write tests/core_standalone/plan_editing_check.cpp against the contract; build and record the red phase in .autonomy/evidence/MG-452/red-phase.log

## Phase 3: User Story 1 - Edit and preview (P1)

Independent test: preview oracle and validation matrix; previewing stores nothing.

- [X] T005 [US1] Implement canonical JSON (`mg.plan.draft/1`, sorted keys) and hashing (brief blob kind) in src/orchestration/plan_editing.cpp
- [X] T006 [US1] Implement validatePlanDraft with the data-model limits ("tempoBpm 20..300", "meterDenominator one of 1, 2, 4, 8, 16, 32", "1..64 sections", "label 1..64 bytes unique", "<= 32 instruments 1..64 bytes unique", "<= 32 constraints 1..500 bytes", "prompt <= 16384 bytes", "targetSeconds 0 or 1..3600", at least one kind) and the 25% duration warning
- [X] T007 [US1] Implement previewPlan/planGraphFor: planSongDag over contiguous section ranges, filtered by enabled kinds with transitive prerequisites; estimate; plain-language text
- [X] T008 [P] [US1] Write tests/gui/test_plan_editor_panel.cpp (names, keyboard focus chain, typing stores nothing, preview text, problems as text)
- [X] T009 [US1] Implement src/gui/plan_editor_panel.{h,cpp} form (brief fields, section table with add/remove/move, kind check boxes, Preview tree + text)

## Phase 4: User Story 2 - Save, reject, alternative (P1)

Independent test: durable history, stale refusal, reopen identical, source untouched.

- [X] T010 [US2] Implement PlanEditor::save (stale check inside the write transaction), reject, createAlternative, list, load (hash verification, damaged status) with person-only and read-only refusals
- [X] T011 [US2] Wire Save, Reject (reason), Create alternative (name) and plan selector in the panel

## Phase 5: User Story 3 - Start (P2)

Independent test: started session tasks equal the previewed graph; invalid/rejected/stale refused; no attempts.

- [X] T012 [US3] Implement PlanEditor::start through SessionService::create, then the start decision; orch.plan.start_record on partial failure
- [X] T013 [US3] Wire Start (mode, branch) in the panel; show the session id

## Phase 6: Polish

- [X] T014 [P] Add the panel controls to docs/round3/ux/capability-map.md
- [X] T015 Release build, targeted ctest, core-only build and ctest; save logs in .autonomy/evidence/MG-452/; evidence README
- [X] T016 Run python -I scripts/research_check.py and the governance/docs ctest subset

## Dependencies

T003 -> T004 -> US1 -> US2 -> US3 -> Polish. T002, T008, T014 parallel.

## Optional real validation (not automated, not claimed)

Owner walkthrough of the panel in the studio once hosted by the Studio 2.0 shell.

## Phase 7: Convergence

- [X] T017 Assert in tests/core_standalone/plan_editing_check.cpp that saving a newer revision of a rejected plan returns it to draft and lets it start per FR-006 (partial)
