# Tasks: MG-508 Selective acceptance

**Input**: spec.md, plan.md, data-model.md, contracts/selective-acceptance.md, research.md, quickstart.md
**Tests**: required (test-first). Optional real validation (owner auditions an accepted part) is separate and not claimed.

## Phase 1: Setup

- [X] T001 Register sources S901, S902 and docs/round3/research/mg-508-selective-acceptance.md; run `python -I scripts/research_check.py`
- [X] T002 Register `core.selective_acceptance_standalone` in tests/candidate_decisions.cmake

## Phase 2: Foundational (test first)

- [X] T003 Write the failing check tests/core_standalone/selective_acceptance_check.cpp (fixture per plan; oracle = current score plus only the chosen changes; counters for "nothing written")
- [X] T004 Declare include/midigenesis/orchestration/selective_acceptance.h and `DocumentBridge::acceptPartial` (include/midigenesis/workspace/document_bridge.h); record the red build in .autonomy/evidence/MG-508/red-phase.log

## Phase 3: User Story 1 - Take part of a candidate (P1)

- [X] T005 [US1] Implement `previewSelection` (selection validation "fromBar >= 1 and toBar >= fromBar unless both 0; tracks must exist in the candidate", bars to ticks with the candidate's meter map, MG-388 stagePromotion with MergeScope, previewHash, diff) in src/orchestration/selective_acceptance.cpp
- [X] T006 [US1] Implement `DocumentBridge::acceptPartial` (kind approval, approve decision naming candidate/hash/selection/preview, scope "partial <candidate>", provider, MG-382 origin guard, no merge parent) in src/workspace/document_bridge.cpp
- [X] T007 [US1] Implement `acceptSelection` (unsafe and preview-identity refusals, re-hash of the proposed envelope) in src/orchestration/selective_acceptance.cpp
- [X] T008 [US1] Assert exact result vs oracle, accepted hash == preview hash, single parent, decision text, candidate unchanged, remaining change acceptable later, in tests/core_standalone/selective_acceptance_check.cpp

## Phase 4: User Story 2 - Unsafe partial patches are refused (P1)

- [X] T009 [US2] Implement dependency checks (conflict, moved_outside, chord_dependency, nothing) in src/orchestration/selective_acceptance.cpp
- [X] T010 [US2] Assert each unsafe case (move outside, chord dependency and its override, unselected new track, locked note, empty selection, invalid selections, wrong hash) with nothing written, in tests/core_standalone/selective_acceptance_check.cpp

## Phase 5: User Story 3 - Accept exactly what was previewed (P2)

- [X] T011 [US3] Assert mismatched confirmation and stale target refusals with nothing written in tests/core_standalone/selective_acceptance_check.cpp

## Phase 6: Studio entry (FR-008)

- [X] T012 Extend tests/gui/test_candidate_decisions_panel.cpp: choose a track and bars, Alt+P shows the preview text, Alt+A accepts (bridge supplied), unsafe preview disables acceptance
- [X] T013 Extend src/gui/candidate_decisions_panel.{h,cpp} (track list, from/to bars, chords/sections boxes, Preview Alt+P, Accept part Alt+A, `setPersonBridge`) and pass the document bridge from src/gui/mainwindow.cpp; update docs/round3/ux/{capability-map.md,keyboard.md} and regenerate the inventory

## Phase 7: Polish

- [X] T014 [P] Add the edit-path row (approval | selective acceptance | src/workspace/document_bridge.cpp | DocumentBridge::acceptPartial | commit | user); run `python -I scripts/edit_paths_check.py`
- [X] T015 Release build, targeted tests plus MG-384/388/507 regressions, Qt-free core Release build and core test; logs under .autonomy/evidence/MG-508/

## Dependencies

T001-T002 -> T003-T004 -> US1 -> US2 -> US3 -> T012-T013 -> T014-T015.

## Implementation strategy

MVP is US1 + US2 (safe preview and refusal) in the core; the panel exposes them.

## Phase 8: Convergence

- [X] T016 Cover the whole-song selection (0/0, every track): unsafe without chords (chord dependency), safe with chords and sections, in tests/core_standalone/selective_acceptance_check.cpp per spec Edge Cases (partial)
