# Tasks: MG-498 Before/after note diff

**Input**: Design documents from `specs/498-mg-498-before-after-note-diff/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/note-diff.md

Tests are required (constitution V). Real-validation: none applicable (no provider, device or human step).

## Phase 1: Setup

- [X] T001 Register `core.note_diff` in tests/candidate_comparison.cmake
- [X] T002 [P] Register source S881 (docs/research/sources.json, source-register.md, research-review.md) and write docs/round3/research/mg-498-before-after-note-diff.md

## Phase 2: Foundational

- [X] T003 Declare the contract in include/midigenesis/orchestration/candidate_note_diff.h (NoteField `track | start | pitch | duration | velocity`, LabelledNoteChange, NoteDiff, CandidateNoteDiff, diffNotes, candidateNoteDiff) with stub definitions in src/orchestration/candidate_note_diff.cpp

## Phase 3: User Story 1 - See exactly what a candidate changes (P1)

**Independent test**: the literal fixture list equals the computed list.

- [X] T004 [US1] Write tests/core_standalone/note_diff_check.cpp: independent fixture (4/4 then 3/4 from bar 3; added, removed, pitch+velocity, start move across the meter change, track move, locked length change; 3 untouched) with the literal expected list (kind, ID, fields, bar, beat, cue, label), identity/swap, out-of-range refusal; stored candidates (counts equal the record; pair vs ID-keyed oracle; different base refused; no writes) (FR-001..006, FR-008, SC-001..003); red log in .autonomy/evidence/MG-498/red-phase.log
- [X] T005 [US1] Implement diffNotes and candidateNoteDiff in src/orchestration/candidate_note_diff.cpp on roll::diffProposal; unchanged = notes before - removed - changed

## Phase 4: User Story 2 - Read the differences without colour (P1)

- [X] T006 [US2] Write tests/gui/test_candidate_diff_panel.cpp (names, summary, legend words, overlay present, list rows with cue + label, keyboard row selects the note in the roll) (FR-007, NFR-002, SC-004)
- [X] T007 [US2] Implement src/gui/candidate_diff_panel.{h,cpp} with the contract's object names and add them to docs/round3/ux/capability-map.md

## Phase 5: User Story 3 - Nothing changes by looking (P1)

- [X] T008 [US3] Extend test_candidate_diff_panel.cpp: an edit key in the roll is refused (no edit path) and no event is written (FR-008, SC-003)

## Phase 6: Polish

- [X] T009 Build Release targets and the Qt-free core (Release preset), run targeted ctest plus MG-427 overlay and MG-497 regressions, save logs and README in .autonomy/evidence/MG-498/
- [X] T010 Run python -I scripts/research_check.py, python -I scripts/ux_capability_check.py and ctest -R "^(governance|docs)\."; commit

## Dependencies

T001-T003 before US1; US2/US3 depend on US1. T002 parallel with T003.

## Implementation strategy

MVP = US1 (the acceptance fixture); US2/US3 add the panel.
