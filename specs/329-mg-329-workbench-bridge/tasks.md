# Tasks: MG-329 Workbench bridge

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/workbench-bridge.md, quickstart.md
**Tests**: required (constitution V; SC-001..SC-004)

## Phase 1: Setup

- [X] T001 Write docs/round3/research/mg-329-workbench-bridge.md (S523 already registered with MG-329; add S524 only if a new source is used) and run `python -I scripts/research_check.py`

## Phase 2: Foundational

- [X] T002 Declare the workbench bridge API in include/midigenesis/workspace/workbench_bridge.h as in contracts/workbench-bridge.md
- [X] T003 Write tests/core_standalone/workspace_workbench_bridge_check.cpp, register `core.workspace_workbench_bridge_standalone` in tests/workspace_bridges.cmake; build red into .autonomy/evidence/MG-329/red.log

## Phase 3: User Story 1 - approve exactly what was previewed (P1)

- [X] T004 [US1] Implement `candidateEnvelope`, `loadCandidate`, `acceptPreview` (hash verified before and after commit, approval against the preview base token) in src/workspace/workbench_bridge.cpp
- [X] T005 [US1] Core check: accepted head envelope hash == preview hash for every offline proposal of a fixture; stale preview (head moved) refused `ws.service.stale`; tampered stored candidate refused `ws.blob.*`/`ws.workbench.hash`; nothing written on refusal

## Phase 4: User Story 2 - candidates saved before shown (P1)

- [X] T006 [US2] Implement `previewOnWorkspace` (draft branch `workbench/<id>-<seq>[-n]` forked at the base revision, one agent_patch by `agent:workbench`; refused previews persist nothing; read-only or storage failure -> saved=false with saveError) in src/workspace/workbench_bridge.cpp
- [X] T007 [US2] Core check: one draft branch per successful preview with candidate hash == preview hash; duplicate preview gets suffix -2; agent commit to main refused `ws.service.not_permitted`; read-only preview not saved and accept refused

## Phase 5: User Story 3 - studio workbench on the workspace, legacy unchanged (P2)

- [X] T008 [US3] Write tests/gui/test_workbench_workspace.cpp: attached workbench compare shows hash and "saved as candidate", approve -> head hash equals preview hash, one version; manual edit after compare -> approval refused; candidate audition uses the persisted candidate; legacy workbench test untouched
- [X] T009 [US3] StudioDocument `workspaceService()` and `acceptWorkbenchPreview()` in src/gui/document.h/.cpp
- [X] T010 [US3] ComposerWorkbench attached compare/approve/audition paths in src/gui/composer_workbench.h/.cpp

## Phase 6: Polish

- [X] T011 Release build, targeted and regression ctest (workbench, studio, ux), core-only build/test, access and research checks; logs in .autonomy/evidence/MG-329/
- [X] T012 Update docs/round3/adr/0001-workspace.md workbench row with MG-329

## Dependencies

T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012. Optional real validation
(owner listening to an audition) is separate and not claimed.
