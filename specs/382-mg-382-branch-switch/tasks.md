# Tasks: MG-382 Branch switch

**Input**: Design documents from `specs/382-mg-382-branch-switch/` (plan.md, spec.md, data-model.md, contracts/, research.md)
**Tests**: required (constitution V test-first; red phase recorded before implementation).

## Phase 1: Setup

- [ ] T001 Merge main until MG-377..MG-381 (revision_graph.h, UndoState, createBranchFromVersion) are present in the worktree
- [ ] T002 [P] Register research sources S730, S731 in docs/research/sources.json, docs/research/source-register.md, docs/round3/research/research-review.md and write docs/round3/research/mg-382-branch-switch.md

## Phase 2: Foundational

- [ ] T003 Add declarations (stubs returning errors) for include/midigenesis/workspace/branch_switch.h and include/midigenesis/timeline/selection_carry.h with src/workspace/branch_switch.cpp, src/timeline/selection_carry.cpp
- [ ] T004 Write tests/core_standalone/workspace_branch_switch_check.cpp (all sections below) and register `core.workspace_branch_switch_standalone` in the workspace CMake test list; record the red phase in .autonomy/evidence/MG-382/red-phase*.log

## Phase 3: User Story 1 - switch and keep working (P1)

- [ ] T005 [US1] Implement resolveSwitchTarget (ws.switch.unknown, ws.switch.archived; verified head and MG-379 undo state) in src/workspace/branch_switch.cpp
- [ ] T006 [US1] Add DocumentBridge::branchId() in include/midigenesis/workspace/document_bridge.h
- [ ] T007 [US1] Test: round trip main -> alternative -> main keeps head, hash and undo state; switch writes nothing (version, event, checkpoint counts); unknown/archived refusals (workspace_branch_switch_check.cpp)

## Phase 4: User Story 2 - pending work stays on its branch (P1)

- [ ] T008 [US2] Implement requireOrigin and pendingWork (sessions active|paused|interrupted targeting the branch, unfinished tasks, pending proposals via candidate -> task -> session, latest checkpoint and sorted draft keys) in src/workspace/branch_switch.cpp
- [ ] T009 [US2] Origin guard in DocumentBridge::approve / commitEnvelope (optional origin, guard before the service) in src/workspace/document_bridge.cpp
- [ ] T010 [US2] WorkbenchPreview::originBranch set in previewOnWorkspace; acceptStoredCandidate/acceptPreview pass the origin in src/workspace/workbench_bridge.cpp
- [ ] T011 [US2] orch CandidateRecord::branch (JSON member "branch" only when set), set by store functions and MG-365 rebase, passed by approveCandidate in src/orchestration/candidate_store.cpp, src/orchestration/conflict_resolution.cpp
- [ ] T012 [US2] SyncedDocument home branch and last observed head per branch in src/orchestration/edit_sync.cpp
- [ ] T013 [US2] Tests: four approval paths refused on a branch whose head equals the origin head (0 versions/decisions/events), accepted on the origin branch; legacy record without branch approvable under the stale rule; old record JSON bytes unchanged; sync on foreign branch ran=false and 0 new candidates

## Phase 5: User Story 3 - selection carry (P2)

- [ ] T014 [US3] Implement selectionStateOf, carrySelection (range via remapScope; active dropped -> 0), applyCarried in src/timeline/selection_carry.cpp
- [ ] T015 [US3] Test: 1,000 seeded selections vs an independent oracle written in the test

## Phase 6: User Story 4 - studio integration (P2)

- [ ] T016 [US4] StudioDocument::switchBranch / activeBranch / branchNames / lastCarry; flush pending edit (refuse on failure), cancel preview, manual checkpoint of dirty drafts, rebuild bridge, autosave and checkpoint scheduler in src/gui/document.{h,cpp}
- [ ] T017 [US4] Origin branch on StudioDocument::approve / acceptStoredCandidate; composer session stores the origin branch per proposal in src/gui/composer_session.cpp
- [ ] T018 [US4] MainWindow "Switch branch..." action (Ctrl+Alt+B, accessible list dialog) and active branch in the status bar in src/gui/mainwindow.{h,cpp}
- [ ] T019 [US4] tests/gui/test_studio_branch_switch.cpp: pending debounced edit stored on the leaving branch, drafts kept per branch, save failure refuses, read-only switch writes nothing, cross-branch composer approval refused, action has an accessible name and shortcut

## Phase 7: Polish

- [ ] T020 Update docs/round3/architecture/edit-paths.md (approval rows: origin guard) and regenerate docs/round3/ux/inventory.* if the UX inventory checker requires it
- [ ] T021 Release build, targeted Release ctest, Qt-free core build and core ctest (-j 16); logs and README in .autonomy/evidence/MG-382/

## Dependencies

T001 before everything; T003-T004 before US phases; US1 before US2 (branchId); US3 independent of US2; US4 after US1-US3.
Parallel: T002 with any; T014 with T008-T012.
