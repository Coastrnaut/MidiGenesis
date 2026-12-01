# Tasks: MG-477 Agent filters

**Input**: spec.md, plan.md, data-model.md, contracts/agent-filters.md, research.md
**Tests**: required (test-first, red-phase log).

## Phase 1: Setup

- [X] T001 Create tests/agent_controls.cmake registering `core.agent_filters` (pass regex "agent_filters_check: OK") and include it from tests/CMakeLists.txt after composer_review.cmake
- [X] T002 [P] Register sources S860, S861 in docs/research/sources.json and docs/research/source-register.md and write docs/round3/research/mg-477-agent-filters.md (plus the research-review row)

## Phase 2: Foundational

- [X] T003 Declare the contract in include/midigenesis/orchestration/agent_filters.h (AgentFacet, AgentRecord, AgentFilter, FacetValue, FacetCounts, AgentFilterResult, AgentRecordSet, loadAgentRecords, applyAgentFilter, providerLabel) with failing stubs in src/orchestration/agent_filters.cpp
- [X] T004 Write tests/core_standalone/agent_filters_check.cpp (two sessions on tests/core_standalone/session_mode_fixture.h, reassigned tracks and provider ids incl. an unconfigured pp_ id, moved states, brute-force oracle) and tests/gui/test_agent_filters_panel.cpp; record the red phase in .autonomy/evidence/MG-477/

## Phase 3: User Story 1 - Narrow the agent work (P1)

- [X] T005 [US1] Implement loadAgentRecords in src/orchestration/agent_filters.cpp: sessions in creation order, tasks in queue order, tracks from the current assignment scope sorted ("empty = all tracks"), damaged sessions as notes (FR-001, FR-009, FR-010)
- [X] T006 [US1] Implement applyAgentFilter visible records: OR within a facet, AND across facets, tracks multi-valued with "" for all tracks, stable input order (FR-002, FR-005)

## Phase 4: User Story 2 - Counts that match what is shown (P1)

- [X] T007 [US2] Implement facet values and counts in src/orchestration/agent_filters.cpp: every present or selected value, count with the facet's selection replaced by that value, ordering per data-model.md, summary "Showing V of M tasks" (FR-003, FR-004)

## Phase 5: User Story 3 - Keyboard and text (P1)

- [X] T008 [US3] Implement src/gui/agent_filters_panel.{h,cpp}: five checkable facet lists "label (count)" toggled by Space, result tree with text rows, summary label with the whole sentence as accessible name, Clear Alt+L, Refresh Alt+U, explicit QShortcuts (FR-008)

## Phase 6: User Story 4 - Truthful providers (P2)

- [X] T009 [US4] Implement providerLabel (offline, configured label and model, "profile <id> (not configured on this computer)") and use it for provider facet labels and rows (FR-006)

## Phase 7: Polish

- [X] T010 [P] Capability map rows for the panel object names in docs/round3/ux/capability-map.md
- [X] T011 Release build, targeted ctest (core.agent_filters, test_agent_filters_panel, regressions core.approval_inbox and session/assignment tests), core-only Release build and ctest, research and ux checks; logs and README in .autonomy/evidence/MG-477/

## Dependencies

T001 -> T003 -> T004 -> US1 -> US2 -> US3/US4 -> polish. T002 and T010 in parallel.

## Test to requirement map

| Test | Requirements |
|---|---|
| core.agent_filters oracle matrix | FR-002, FR-003, FR-005, SC-001, SC-002 |
| core.agent_filters records, notes, events unchanged | FR-001, FR-007, FR-009, FR-010, SC-005 |
| core.agent_filters provider label, timing | FR-006, NFR-001 |
| test_agent_filters_panel | FR-004, FR-008, SC-003, SC-004 |

## Optional real validation (not automated, not claimed)

Owner walkthrough with Narrator once the shell hosts the panel.

## Phase 8: Convergence

- [X] T012 Assert in tests/core_standalone/agent_filters_check.cpp that a read-only store yields the same records, visible rows and counts and writes nothing per spec Edge Cases (partial)
- [X] T013 Assert in tests/gui/test_agent_filters_panel.cpp that a task on an unconfigured provider profile shows "not configured on this computer" in the provider choices and rows per FR-006/US4 (partial)
