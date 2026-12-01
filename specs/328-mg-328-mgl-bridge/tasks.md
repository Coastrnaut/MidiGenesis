# Tasks: MG-328 MGL bridge

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/plan-bridge.md, quickstart.md
**Tests**: required (constitution V; SC-001..SC-004)

## Phase 1: Setup

- [X] T001 Write docs/round3/research/mg-328-mgl-bridge.md and register S522 in docs/research/sources.json and docs/research/source-register.md; run `python -I scripts/research_check.py`

## Phase 2: Foundational

- [X] T002 Declare the plan bridge API in include/midigenesis/workspace/plan_bridge.h exactly as contracts/plan-bridge.md ("key [a-z0-9._-]{1,64}; text <= 1 MiB; bundle <= 4 MiB")
- [X] T003 Write tests/core_standalone/workspace_plan_bridge_check.cpp, register `core.workspace_plan_bridge_standalone` in tests/workspace_bridges.cmake, build red and save .autonomy/evidence/MG-328/red.log

## Phase 3: User Story 1 - hand edits never thrown away (P1)

- [X] T004 [US1] In src/workspace/document_bridge.cpp: `envelopeWithScore` erases the `mgl.plan` mirror when it detaches; `edit` keeps an attached plan attached when `sameMusic` (lock-only)
- [X] T005 [US1] Implement `planViewOf`, `sameMusic`, `compiledEnvelope` in src/workspace/plan_bridge.cpp
- [X] T006 [US1] Core check: compile, hand edit -> detached with reason and no mirror, score byte-identical; workbench `preview`/`offlineProposals` on the detached score refuse or leave it unchanged; lock-only keeps attached; second edit keeps the first reason

## Phase 4: User Story 2 - explicit, reversible compile (P1)

- [X] T007 [US2] Implement `compilePlan` (existing compiler via `orch::wb::loadPlan`, kind mgl_compile, base token unchanged) in src/workspace/plan_bridge.cpp
- [X] T008 [US2] Core check: compile with current token -> attached version; stale token refused; invalid plan refused with diagnostics; undo after compile restores the hand-edited version; read-only refused

## Phase 5: User Story 3 - drafts survive (P2)

- [X] T009 [US3] Implement `DraftBundle`, `latestDrafts`, `saveDraft` in src/workspace/plan_bridge.cpp
- [X] T010 [US3] Core check: bundle round trip, key and size limits, two keys coexist, non-bundle draft ignored, draft never changes the plan state

## Phase 6: User Story 4 - studio integration, legacy unchanged (P2)

- [X] T011 [US4] Write tests/gui/test_mgl_workspace.cpp: attached editor preview+apply = one mgl_compile version and "Accepted plan"; manual edit -> "Detached"; workbench proposals refused on detached plan; Save draft then reopen restores text; legacy editor test path untouched
- [X] T012 [US4] StudioDocument `planView`, `commitPlan`, `saveDraft`, `draft` in src/gui/document.h/.cpp
- [X] T013 [US4] MglEditorPanel attached apply via `commitPlan`, plan-state label (accessible), Save draft button in src/gui/mgl_editor.h/.cpp
- [X] T014 [US4] ComposerWorkbench::loadPlanText attached path via `commitPlan` in src/gui/composer_workbench.cpp
- [X] T015 [US4] Restore the `mgl.source` draft into the editor after attaching (MG-327 block) in src/gui/mainwindow.cpp

## Phase 7: Polish

- [X] T016 Release build, targeted ctest, core-only build/test, access and research checks; logs in .autonomy/evidence/MG-328/
- [X] T017 Update docs/round3/adr/0001-workspace.md MGL editor and workbench rows with the MG-328 behaviour

## Dependencies

T002 -> T003 -> T004/T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012..T015 -> T016 -> T017. Optional
real validation (owner walkthrough) not claimed.

## Parallel opportunities

T001 with T002..T003; T013..T015 after T012.

## Phase 8: Convergence

- [X] T018 Make ComposerWorkbench refuse proposal generation on a detached workspace plan with "the plan is detached (<reason>); compile or re-attach it first" in src/gui/composer_workbench.cpp and assert it in tests/gui/test_mgl_workspace.cpp per US1/AC2 (partial)
- [X] T019 Update the composer workbench row of docs/round3/adr/0001-workspace.md with the MG-328 plan load path per T017 (partial)
- [X] T020 Align specs/328-mg-328-mgl-bridge/contracts/plan-bridge.md with the implemented `StudioDocument::planStatus()` name per contract (partial)
