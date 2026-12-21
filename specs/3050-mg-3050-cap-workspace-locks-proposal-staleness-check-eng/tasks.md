# Tasks: Parts that no longer fit the song around them (MG-3050)

**Input**: Design documents from `/specs/3050-mg-3050-cap-workspace-locks-proposal-staleness-check-eng/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: named in the specification, one per acceptance criterion or more.
**Organization**: by user story.

## Phase 1: Setup

- [ ] T001 Register the tests of the group in tests/cli/studio/reports/reports.cmake and include it from tests/CMakeLists.txt (shared by MG-2992, 3038, 3039, 3048, 3050)

## Phase 2: Foundational

- [ ] T002 Add include/midigenesis/workspace/stale_parts.h and src/workspace/stale_parts.cpp: `checkProposal` over the same staging and stale check as the acceptance, and `staleParts` over a staged merge (FR-001, FR-004)

## Phase 3: User Story 1 - See which waiting proposals still fit

**Goal**: one state per waiting proposal
**Independent Test**: backlog.mg_3050.ac01_proposal_states

- [ ] T003 [US1] Add `studio proposals check` (schema `mg.studio.proposals_check/1`) in src/cli/studio/studio_proposals.cpp; it stores nothing (FR-001, FR-002, FR-006, FR-007)
- [ ] T004 [US1] Write the states test in tests/cli/studio/reports/stale_parts_check.cpp: current, fits, stale, conflict, locked, unknown, none waiting; `fits` is what the acceptance takes (FR-003)

## Phase 4: User Story 2 - Conflicting and stale proposals stay refused

**Goal**: no refusal gets weaker
**Independent Test**: backlog.mg_3050.ac02_conflicting_stale_refused

- [ ] T005 [US2] Write the refusal test in tests/cli/studio/reports/stale_parts_check.cpp: without the option `ws.service.stale`, with it `ws.merge.conflicts`, `ws.merge.locked` and `ws.proposal.context_stale`, the song and the proposal unchanged each time (FR-005)

## Phase 5: User Story 3 - See the parts to look at again after a merge

**Goal**: the merge names stale parts
**Independent Test**: backlog.mg_3050.ac03_merge_flags_dependent_parts, gui.merge.stale_parts_shown

- [ ] T006 [US3] Add `stale_parts` to the merge report in src/workspace/merge_action.cpp, only when there are any (FR-004, FR-006)
- [ ] T007 [US3] Show the sentence in src/gui/merge_dialog.cpp and test it in the merge dialog test, registered as gui.merge.stale_parts_shown
- [ ] T008 [US3] Write the merge test in tests/cli/studio/reports/stale_parts_check.cpp: changed chords, both sides, drums, unrelated bars, a merge without stale parts unchanged

## Phase 6: Polish

- [ ] T009 Regenerate the interface index, the command catalogue and reference, the parity report, scripts/experiments/studio.py and the dropped-test rows (tests/governance/gate_core_step/core-step-dropped-tests.tsv)
- [ ] T010 Put the old behaviour back, show that the tests fail, restore it and record the result in quickstart.md

## Dependencies and order

Phase 1 and 2 first, then the stories in order; polish last. Story 2 is a test over existing refusals and can run beside story 1.

## Implementation strategy

The first story alone is usable (minimum version). Each later story adds to it without changing it.
