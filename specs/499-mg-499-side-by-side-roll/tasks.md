# Tasks: MG-499 Side-by-side roll

**Input**: Design documents from `specs/499-mg-499-side-by-side-roll/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/side-by-side.md

Tests are required (constitution V). Real-validation: none applicable; an owner walkthrough is optional and separate.

## Phase 1: Setup

- [X] T001 Register `core.compare_sync` in tests/candidate_comparison.cmake
- [X] T002 [P] Register source S882 and write docs/round3/research/mg-499-side-by-side-roll.md

## Phase 2: Foundational

- [X] T003 Declare include/midigenesis/pianoroll/compare_sync.h (syncViewport, MappedSelection, mapSelection, ReadOnlyEditSink with `pianoroll.read_only`) with stubs in src/pianoroll/compare_sync.cpp

## Phase 3: User Story 1 - Look at both together (P1)

- [X] T004 [US1] Write tests/core_standalone/compare_sync_check.cpp (sync copies scrollX, scrollY, zoom, rowHeight and keeps width/height; equal visible first tick and top pitch; mapping shared/only-one-side/duplicates; sink refuses Move, Create and controller edits with the code and counts) and record the red log in .autonomy/evidence/MG-499/red-phase.log
- [X] T005 [US1] Implement src/pianoroll/compare_sync.cpp
- [X] T006 [US1] Write tests/gui/test_side_by_side_panel.cpp navigation part (API zoom/pan on the base, keyboard Page Up and Ctrl+= on the candidate; both rolls equal) (FR-001, FR-002, SC-001)
- [X] T007 [US1] Implement src/gui/side_by_side_panel.{h,cpp}: read-only copies (snapshotAt base, loadCandidate), two LayeredRollWidgets with labels, two-way viewport sync with a guard

## Phase 4: User Story 2 - Same notes selected (P1)

- [X] T008 [US2] Extend the panel test: selection both ways with the no-counterpart text (FR-003); implement selection mapping with a multi-track selection scope in the panel

## Phase 5: User Story 3 - Nothing can change (P1)

- [X] T009 [US3] Extend the panel test: delete, move, draw on both sides refused; song bytes, stored candidate bytes, event count and main head unchanged (FR-004, FR-005, SC-002); install ReadOnlyEditSink on both rolls

## Phase 6: User Story 4 - Promote on purpose (P1)

- [X] T010 [US4] Extend the panel test: declined confirmation emits nothing; confirmed emits one request with the record hash; the person's approval through approveCandidate then moves main (FR-006, SC-003); implement the confirmation (injectable) and the signal

## Phase 7: Polish

- [X] T011 Add the panel controls to docs/round3/ux/capability-map.md; run python -I scripts/ux_capability_check.py
- [X] T012 Build Release targets and the Qt-free core (Release preset); targeted ctest plus layered roll regressions (test_layered_roll_proposal, test_layered_roll_gate, core.pianoroll_proposal); logs and README in .autonomy/evidence/MG-499/
- [X] T013 Run python -I scripts/research_check.py and ctest -R "^(governance|docs)\."; commit

## Dependencies

Setup -> Foundational -> US1 -> US2/US3/US4 (same panel file, sequential).

## Implementation strategy

MVP = US1 + US3 (synchronized immutable views); US2 and US4 complete the acceptance.

## Phase 8: Convergence

- [X] T014 Extend tests/gui/test_side_by_side_panel.cpp: a missing candidate reports an error and leaves the shown views unchanged; songs shown directly disable promotion and requestPromotion emits nothing per Spec Edge Cases (partial)
