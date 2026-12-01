# Tasks: MG-475 Agent result summaries

**Input**: spec.md, plan.md, data-model.md, contracts/result-summaries.md, research.md
**Tests**: required (test-first, red-phase log in .autonomy/evidence/MG-475/).

## Phase 1: Setup

- [X] T001 Register `core.result_summaries` (result_summaries_check, mg_core only) in tests/agent_insight.cmake
- [X] T002 [P] Register source S854 and write docs/round3/research/mg-475-agent-result-summaries.md

## Phase 2: Foundational

- [X] T003 Declare the contract in include/midigenesis/orchestration/result_summaries.h with failing stubs in src/orchestration/result_summaries.cpp and a stub src/gui/result_summary_panel.{h,cpp}
- [X] T004 Write tests/core_standalone/result_summaries_check.cpp (outcome/reason oracle, artifact verification, record counts, text oracle, NFR-002 timing smoke) and tests/gui/test_result_summary_panel.cpp; record the red phase in .autonomy/evidence/MG-475/

## Phase 3: User Story 1 - What happened to each output (P1)

- [X] T005 [US1] Implement buildResultSummary: candidates per task, newest patch decision, rebased successors (candidate.rebased events), recorded conflicts, stale labels, cancelled tasks; outcome precedence "decision, superseded, conflict, stale, task cancelled, waiting"; reasons copied from records or "no reason recorded"; task.result outcomes; counts in src/orchestration/result_summaries.cpp (FR-001..FR-004)

## Phase 4: User Story 2 - Full artifacts stay one step away (P1)

- [X] T006 [US2] Reference record, candidate version, draft branch and patch on each line; implement verifyArtifacts with loadCandidate (FR-005)

## Phase 5: User Story 3 - Accurate, honest plain text (P1)

- [X] T007 [US3] Implement text() with counts, grouped lines, "also" records, quoted summaries under kRationaleHeading with kRationaleDisclaimer, notes for damaged records (FR-006, FR-007)
- [X] T008 [US3] Implement src/gui/result_summary_panel.{h,cpp}: counts label, table (Role, Task, Outcome, Reason, Artifact), full text, status (FR-008)

## Phase 6: Polish

- [X] T009 [P] Capability map rows in docs/round3/ux/capability-map.md
- [X] T010 Release build, targeted ctest (summaries, panel, candidate store, guided mode, conflict resolution, invalidation regressions), core-only Release build/ctest, research and ux checks; logs and README in .autonomy/evidence/MG-475/

## Dependencies

T001, T003 -> T004 -> US1 -> US2 -> US3 -> polish. T002 and T009 are independent.

## Optional real validation (not automated, not claimed)

Summarize a real Claude or Qwen session once the owner authorizes a real provider run (not done here).
