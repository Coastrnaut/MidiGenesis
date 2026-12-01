# Tasks: MG-473 Agent handoff view

**Input**: spec.md, plan.md, data-model.md, contracts/agent-handoff.md, research.md
**Tests**: required (test-first, red-phase log in .autonomy/evidence/MG-473/).

## Phase 1: Setup

- [X] T001 Register `core.agent_handoff` (agent_handoff_check, mg_core only) in tests/agent_insight.cmake
- [X] T002 [P] Register source S852 (docs/research/sources.json, docs/research/source-register.md, docs/round3/research/research-review.md) and write docs/round3/research/mg-473-agent-handoff-view.md

## Phase 2: Foundational

- [X] T003 Declare the contract in include/midigenesis/orchestration/agent_handoff.h with failing stubs in src/orchestration/agent_handoff.cpp and a stub src/gui/agent_handoff_panel.{h,cpp}
- [X] T004 Write tests/core_standalone/agent_handoff_check.cpp (oracle incl. the NFR-002 64-task timing smoke) and tests/gui/test_agent_handoff_panel.cpp; record the red phase in .autonomy/evidence/MG-473/

## Phase 3: User Story 1 - What each task received and produced (P1)

- [X] T005 [US1] Implement per-task inputs (base version, sequence, head status, role, provider, assignment version), hand-off history from AssignmentService::history, outputs (candidates with newest patch decision "undecided | approved | rejected | revise requested", result version, recorded summary, task.result outcomes with issue codes) in src/orchestration/agent_handoff.cpp (FR-001..FR-003)

## Phase 4: User Story 2 - Real dependency graph (P1)

- [X] T006 [US2] Implement stored edges (taskDependencies rows mapped to keys), prerequisites with state and approved results, dependents, traceUpstream/traceDownstream over the stored edges in queue order with orch.handoff.unknown (FR-004, FR-005)

## Phase 5: User Story 3 - Stale work, structured hand-offs only (P1)

- [X] T007 [US3] Implement stale labels (MG-364 staleLabels) and the "behind the branch" flag; summaries only under kRationaleHeading with kRationaleDisclaimer; damaged records as notes; text() (FR-006..FR-008)
- [X] T008 [US3] Implement src/gui/agent_handoff_panel.{h,cpp}: table with stale words, detail of the selected task, full text, status (FR-009)

## Phase 6: Polish

- [X] T009 [P] Capability map rows in docs/round3/ux/capability-map.md
- [X] T010 Release build, targeted ctest (handoff, panel, session, assignment, candidate store, invalidation and guided-mode regressions), core-only Release build/ctest, research and ux checks; logs and README in .autonomy/evidence/MG-473/

## Dependencies

T001, T003 -> T004 -> US1 -> US2 -> US3 -> polish. T002 and T009 are independent.

## Optional real validation (not automated, not claimed)

Inspect the hand-offs of a real Claude or Qwen session once the owner authorizes a real provider run (not done here).
