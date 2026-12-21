# Tasks: Served and pinned model shown and recorded everywhere

**Input**: Design documents from `/specs/3798-mg-3798-served-and-pinned-model-everywhere/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/model-names.md, quickstart.md

**Tests**: named by the ledger, so they are required.

## Phase 1: Setup

- [ ] T001 Register `backlog.r8_347.ac03_every_output_carries_both` and `backlog.r8_347.ac04_two_models_per_draft_provenance` in tests/privacy_provider.cmake and `backlog.r8_347.ac02_studio_names_served_and_pinned` in tests/qt/CMakeLists.txt; rows for the two Qt-free tests in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

- [ ] T002 The shared wording and the check of contracts/model-names.md in include/midigenesis/ai/model_names.h and src/ai/consent/model_names.cpp (FR-004)

## Phase 3: User Story 1 - The studio says which model answered (P1)

**Goal**: the connection check names the served and the pinned model.

**Independent test**: `backlog.r8_347.ac02_studio_names_served_and_pinned`

- [ ] T003 [US1] Scenarios 1 to 4 with a stand-in on this computer in tests/gui/test_served_model_text.cpp
- [ ] T004 [US1] The text in src/gui/provider_studio.cpp (FR-001, FR-002)

## Phase 4: User Story 2 - Every record of a call carries both names (P1)

**Goal**: five outputs, both names, one check.

**Independent test**: `backlog.r8_347.ac03_every_output_carries_both`

- [ ] T005 [US2] Scenarios 1 to 5, the five real writers with planted answers and one planted fault per side, in tests/core_standalone/model_names_check.cpp
- [ ] T006 [US2] "Not reported" mark (`model_reported: false` when an accepted answer named no model) in include/midigenesis/ai/audit.h and src/ai/consent/audit.cpp (FR-008)
- [ ] T007 [US2] `pinned_model` on each line and configuration of the table of calls in src/ai/consent/audit.cpp, its schema in src/cli/studio/studio_audit.cpp, and the golden file tests/ai/audit/export.golden.jsonl (FR-003, FR-009)
- [ ] T008 [P] [US2] `model_pinned` in the cell record in src/ai/factory/factory_run.cpp (FR-003)
- [ ] T009 [P] [US2] `model_served` and `model_pinned` on the closing line in src/ai/api_verb_route.cpp (FR-003)

## Phase 5: User Story 3 - Two drafts of two models can be told apart (P1)

**Goal**: the comparison names both models of each draft.

**Independent test**: `backlog.r8_347.ac04_two_models_per_draft_provenance`

- [ ] T010 [US3] Scenarios 1 to 3 in tests/core_standalone/model_names_check.cpp
- [ ] T011 [US3] The served name of a draft (added only when it differs; at most 128 bytes) in include/midigenesis/orchestration/candidate_store.h and src/orchestration/candidates/candidate_store.cpp; handed on by the replies in include/midigenesis/orchestration/variant_jobs.h, contextual_actions.h and revision_request.h with their sources, and by src/gui/ai_connection.cpp (FR-005, FR-006)
- [ ] T012 [US3] Both names in the data and text of src/orchestration/compare_metrics.cpp (FR-005)

## Phase 6: Polish

- [ ] T013 One paragraph on served and pinned names in docs/guides/privacy-security.md
- [ ] T014 Build; run the three tests and the existing audit, factory, direct call, candidate, comparison and governance tests; no key or request text in the outputs (FR-007, SC-004)
- [ ] T015 The four fail checks of quickstart.md; results in specs/3798-mg-3798-served-and-pinned-model-everywhere/analysis.md (SC-001 to SC-003)

## Dependencies

T001 and T002 first. The stories do not depend on each other. T005 and T010 share a file, and so do T006 and T007, so each
pair runs one after the other. T008 and T009 can run beside them. T014 after all code; T015 last.

## Implementation strategy

Story 2 gives the most: it closes the record gap. Story 1 and story 3 each add one visible place.
