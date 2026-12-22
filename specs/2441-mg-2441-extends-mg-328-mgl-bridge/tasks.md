---
description: "Task list for MG-2441"
---

# Tasks: Section lengths on the plan screen after a detach (MG-2441)

**Input**: specs/2441-mg-2441-extends-mg-328-mgl-bridge/ (spec, plan, research, data-model, contracts, quickstart)

**Tests**: requested (FR-006); written first.

## Phase 1: Setup

- [ ] T001 Add `struct SectionLength { std::string name; int planBars = 0; int songBars = 0; }` and the PlanView fields `std::vector<SectionLength> sectionLengths` ("empty unless detached with differences") and `std::string updatedPlanText` ("" when the list is empty or the edited plan fails the semantic check) in include/midigenesis/workspace/plan_bridge.h

## Phase 2: User Story 1 - section lengths on the plan screen (P1) MVP

**Independent test**: `backlog.r8_168.ac01`

- [ ] T002 [US1] Write tests/cli/studio/plan/studio_plan_section_lengths_mg2441_check.cpp: compile a two-section plan into an in-memory workspace, hand-edit a note (detached), then commit a score with section A lengthened and B shortened; check planViewOf (2 listed, plan and song bars, updated text differs from the reference only in the two SECTION lines, the reference plan text, state and reason unchanged, no version added) and `studio plan show --json` (section_lengths, updated_plan_text); attached, no-plan and all-equal views carry no new fields; a song section added by hand (no plan section of that name) is not listed; planted fault: the scenario check run on a view with the new fields cleared reports failure; print `studio_plan_section_lengths_mg2441_check: OK`
- [ ] T003 [US1] Register the program (mg_studio_cli mg_core) and ctest `backlog.r8_168.ac01` in tests/core/CMakeLists.txt beside core.r6_studio_plan_apply; add the core-step-dropped row in tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it
- [ ] T004 [US1] Fill sectionLengths and updatedPlanText in planViewOf in src/workspace/plan_bridge.cpp (detached plans only; match by name to the first song section; semantic check before formatting)
- [ ] T005 [US1] Print `section_lengths` and `updated_plan_text` in cmdPlanShow in src/cli/studio/studio_plan.cpp only when the list is non-empty

## Phase 3: Polish

- [ ] T006 Build mg_core_tests and midigenesis through the token; run quickstart.md's regex and the studio CLI suite for the changed src/cli/studio file; record in specs/2441-mg-2441-extends-mg-328-mgl-bridge/evidence/tests.md
- [ ] T007 Run governance.interface_index and governance.r6_test_honesty (honesty entry for the new PASS_REGULAR_EXPRESSION program if needed)

## Dependencies

T001 first; T002/T003 before T004/T005; T006, T007 last.

## Parallel examples

T004 and T005 touch different files.

## Implementation strategy

One story; MVP is the whole feature.
