# Tasks: MG-384 Selective merge

**Input**: specs/384-mg-384-selective-merge/ (plan.md, spec.md, data-model.md, contracts/selective-merge.md, research.md)
**Tests**: required (test-first; red phase recorded before implementation).

## Phase 1: Setup

- [X] T001 [P] Register source S732 (git-merge-file) in docs/research/sources.json, docs/research/source-register.md, docs/round3/research/research-review.md; write docs/round3/research/mg-384-selective-merge.md

## Phase 2: Foundational

- [X] T002 Declare the contract in include/midigenesis/workspace/selective_merge.h (MergeScope "tracks <= 256", MergeItemKind, MergeValue, MergeConflict, StagedMerge, applyMergeValue, mergeEnvelopes, stageMerge, commitMerge) with stub definitions in src/workspace/selective_merge.cpp
- [X] T003 Write tests/core_standalone/workspace_selective_merge_check.cpp and register `core.workspace_selective_merge_standalone` in tests/workspace_alternatives.cmake; record red phase in .autonomy/evidence/MG-384/

## Phase 3: User Story 1 - bring changes over (P1)

- [X] T004 [US1] Implement applyMergeValue and the note/track passes of mergeEnvelopes (scope by tracks and region; renumbering; track removal rule) in src/workspace/selective_merge.cpp
- [X] T005 [US1] Implement chords, sections, constraints and the plan rule
- [X] T006 [US1] Implement stageMerge (target, incoming by branch/revision/name, nearest common ancestor, ws.merge.no_ancestor, ws.merge.nothing) and commitMerge with DocumentBridge::merge (kind merge, incoming parent, merge decision, origin guard) in src/workspace/document_bridge.cpp

## Phase 4: User Story 2 - conflicts never overwritten (P1)

- [X] T007 [US2] Conflict reasons both_changed, delete_modify, add_add, plan_not_merged, missing_track; commit refused with ws.merge.conflicts while any remains
- [X] T008 [US2] Tests: rule table, determinism, 300-scenario oracle, refusal writes nothing

## Phase 5: User Story 3 - locks hold (P1)

- [X] T009 [US3] Lock rule: incoming change to a note, track, chord, section or region-covered note locked in current -> conflict locked; final lockViolations check -> ws.merge.locked
- [X] T010 [US3] Tests: four lock conflicts in the lock fixture and no locked item changed

## Phase 6: Polish

- [X] T011 Update docs/round3/architecture/edit-paths.md (merge row for the bridge merge commit)
- [X] T012 Release build, targeted Release ctest, Qt-free core build and core ctest (-j 16); evidence README in .autonomy/evidence/MG-384/

## Dependencies

T002-T003 before US phases; US1 before US2/US3 (shared passes). T001 parallel.
