# Tasks: MG-385 Three-way conflict UI contract

**Input**: specs/385-mg-385-three-way-conflict-ui-contract/ (plan.md, spec.md, data-model.md, contracts/conflict-contract.md, research.md)
**Tests**: required (test-first; red phase recorded before implementation).

## Phase 1: Setup

- [X] T001 [P] Register source S733 (VS Code merge conflicts documentation) in docs/research/sources.json, docs/research/source-register.md, docs/round3/research/research-review.md; write docs/round3/research/mg-385-three-way-conflict-ui-contract.md

## Phase 2: Foundational

- [X] T002 Declare the contract in include/midigenesis/workspace/merge_conflicts.h with stub definitions in src/workspace/merge_conflicts.cpp
- [X] T003 Write tests/core_standalone/workspace_merge_conflicts_check.cpp and tests/gui/test_studio_merge.cpp; register `core.workspace_merge_conflicts_standalone` in tests/workspace_alternatives.cmake; record red phase in .autonomy/evidence/MG-385/

## Phase 3: User Story 1 - three views per conflict (P1)

- [X] T004 [US1] Implement conflictRows and describeMergeValue (titles, reason texts, "(absent)", options) in src/workspace/merge_conflicts.cpp
- [X] T005 [US1] Tests: one row per conflict kind with the three texts; 100 repeats and 200 seeded merges give identical rows

## Phase 4: User Story 2 - explicit resolution (P1)

- [X] T006 [US2] Implement resolveConflicts (validation, applyMergeValue, envelope rebuild over the current version, lock re-check, `resolved` list)
- [X] T007 [US2] Studio: StudioDocument::stageMerge / commitMerge / versionNames in src/gui/document.{h,cpp}; MergeDialog in src/gui/merge_dialog.{h,cpp}; MainWindow "Merge from branch..." in src/gui/mainwindow.{h,cpp}
- [X] T008 [US2] Tests: every choice applied exactly; invalid sets refused with nothing changed; locked choice refused; keep-current-everywhere commit; dialog prepare writes nothing, default keep current, take incoming merges with two parents, accessible names

## Phase 5: User Story 3 - no ancestor, no merge (P1)

- [X] T009 [US3] Tests: pure call without a base and a store with a fabricated second root are refused with ws.merge.no_ancestor before any row; nothing written

## Phase 6: Polish

- [X] T010 Regenerate docs/round3/ux/inventory.*, add capability-map rows (actionMergeFromBranch, merge dialog controls if extracted), update docs/round3/architecture/edit-paths.md (studio merge row)
- [X] T011 Release build, targeted Release ctest, Qt-free core build and core ctest (-j 16); evidence README in .autonomy/evidence/MG-385/

## Dependencies

T002-T003 before US phases; US1 before US2; US3 independent. T001 parallel.

## Phase 7: Convergence

- [X] T012 Add a fixture where a manual note value names a track that is not in the result (refused with ws.merge.track, nothing changed) to tests/core_standalone/workspace_merge_conflicts_check.cpp per Spec edge cases (partial)
