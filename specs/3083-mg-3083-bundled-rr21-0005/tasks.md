# Tasks: The seam table shows the cadence of each section end

**Input**: Design documents from `specs/3083-mg-3083-bundled-rr21-0005/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/section-end-row.md

**Tests**: requested by the ledger. A task is ticked only after it was built and run.

## Phase 1: Setup

- [ ] T001 Register `cli.seam_table_section_ends` in tests/cli/studio/analyze_outputs/analysis_outputs.cmake

## Phase 2: User Story 1 - Read how each section ends (P1)

**Goal**: bar and cadence in every row.
**Independent Test**: the command on the written plan.

- [ ] T002 [US1] Write the plan with a PAC, an end without a cadence and a silent section in tests/cli/studio/analyze_outputs/section_ends.mgl (FR-006)
- [ ] T003 [US1] Write the test in tests/cli/studio/analyze_outputs/seam_section_ends.cmake: PAC at 5, undefined at 9 and 13, the old fields beside them (SC-001, FR-004)
- [ ] T004 [US1] Add `bar` ("first bar of the next section, from 1") and `cadence` ("never empty") in src/analysis/seam_table.cpp and describe them in include/midigenesis/analysis/seam_table.h (FR-001 to FR-003)
- [ ] T005 [US1] Name both fields in the output schema in src/cli/studio/studio_lab_seam_table.cpp and regenerate tests/resources/generated/reference/cli/ (FR-005)

## Phase 3: Polish and proof

- [ ] T006 Build and run `^(cli\.seam_table_section_ends|(core|cli)\.r7_seam_table|core\.r6_studio_catalog)` (SC-003)
- [ ] T007 Planted fault: skip the step that shows the cadence; record the failing line in specs/3083-mg-3083-bundled-rr21-0005/evidence/results.md, then remove the plant and rerun (SC-002)

## Dependencies

T002 before T003; T004 before T005 and T006; T007 last. No [P] marks: one small chain.

## Implementation Strategy

One story.
