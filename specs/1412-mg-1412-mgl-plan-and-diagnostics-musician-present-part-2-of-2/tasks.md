# Tasks: Plan values in completion and repairs for conflicts

**Input**: Design documents from `specs/1412-mg-1412-mgl-plan-and-diagnostics-musician-present-part-2-of-2/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/completion-and-repairs.md

**Tests**: requested by the ledger. A task is ticked only after it was built and run.

## Phase 1: Setup

- [ ] T001 Register `gui.mgl_editor.context_completion` in tests/qt/CMakeLists.txt and `mgl.validate.conflict_repair_validates` in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Write `planValuesAt` in include/midigenesis/mgl/plan_values.h and src/mgl/plan_values.cpp: bars per block kind, used bars left out, durations "whole ticks at the plan's PPQ", pickup "shorter than the first bar and not a tuplet", LENGTH within the room (FR-001, FR-002, FR-003)

## Phase 3: User Story 1 - Pick a value that fits (P1)

**Goal**: Ctrl+Space offers bars, durations, roles and tracks of the plan.
**Independent Test**: the marked plan of the GUI test.

- [ ] T003 [US1] Use the values in `completeAt` and put used roles first in src/mgl/editor.cpp and include/midigenesis/mgl/editor.h (FR-004)
- [ ] T004 [US1] Write `contextCompletion` in tests/gui/test_mgl_editor.cpp: ten places, every offered value validates, planted values fail (SC-001, FR-005)

## Phase 4: User Story 2 - Repair a conflict with one step (P1)

**Goal**: seven conflict kinds have a repair that validates.
**Independent Test**: one plan per kind; apply and validate.

- [ ] T005 [US2] Add the fixers for mgl.parse.duplicate_item, mgl.arr.duplicate_override, mgl.motif.duplicate_name and mgl.harm.duplicate_modulation in src/mgl/fixits.cpp, offered only when the plan then reads with fewer syntax errors (FR-006, FR-007, FR-009)
- [ ] T006 [US2] Write tests/core_standalone/mgl_conflict_repair_check.cpp (SC-002, FR-008)
- [ ] T007 [US2] Add the four codes to the seeded set in tests/r6/mgl/fixits/fixit_seeds.h and rewrite tests/r6/mgl/fixits/results.json with `fixits_check --write` (review the diff)

## Phase 5: Polish and proof

- [ ] T008 Build; run the two tests, test_mgl_editor_support, test_mgl_editor, core.r6_mgl_fixits*, core.mgl_standalone, the MGL CLI and MCP validate tests and the diagnostic registry tests
- [ ] T009 Planted faults: completion with keywords and roles only, and a repair that leaves the item; record them in evidence/results.md of this folder (SC-003)

## Dependencies

T002 before T003; T003 before T004; T005 before T006 and T007; T008 and T009 last. US1 and US2 can be built side by side.

## Implementation Strategy

Completion first, then the repairs, then the proof.
