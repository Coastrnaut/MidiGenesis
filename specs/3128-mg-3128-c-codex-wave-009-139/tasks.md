# Tasks: A modest control change with the same seed changes the intended track

**Input**: Design documents from `specs/3128-mg-3128-c-codex-wave-009-139/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md

**Tests**: requested by the ledger. A task is ticked only after it was built and run.

## Phase 1: Setup

- [ ] T001 Register `cli.control_change_same_seed` in tests/cli/CMakeLists.txt and tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: User Story 1 - Turn one control and hear only that track change (P1)

**Goal**: three controls, each on its own track.
**Independent Test**: four songs from one seed.

- [ ] T002 [US1] Write the plan in tests/cli/control_change/plan.mgl (FR-001)
- [ ] T003 [US1] Write tests/cli/control_change/control_change.cmake: compile twice unchanged and once per change, read with the independent reader, compare features and the other tracks (FR-001 to FR-004, SC-001)
- [ ] T004 [US1] Add the planted pair without an effect to tests/cli/control_change/control_change.cmake; it must be rejected with the track's name (FR-005, SC-002)

## Phase 3: Polish and proof

- [ ] T005 Build and run `^cli\.control_change_same_seed$`
- [ ] T006 Planted product fault: ignore DENSITY in src/mgl/compiler.cpp; record the failing line in specs/3128-mg-3128-c-codex-wave-009-139/evidence/results.md, then remove the plant and rerun (SC-003)

## Dependencies

T002 before T003; T003 before T004; T006 last. No [P] marks: one script.

## Implementation Strategy

One story.
