# Tasks: MG-472 Agent findings view

**Input**: spec.md, plan.md, data-model.md, contracts/agent-findings.md, research.md
**Tests**: required (test-first, red-phase log in .autonomy/evidence/MG-472/).

## Phase 1: Setup

- [X] T001 Create tests/agent_insight.cmake registering `core.agent_findings` (agent_findings_check, mg_core only) and include it from tests/CMakeLists.txt
- [X] T002 [P] Register sources S850 and S851 (docs/research/sources.json, docs/research/source-register.md, docs/round3/research/research-review.md) and write docs/round3/research/mg-472-agent-findings-view.md

## Phase 2: Foundational

- [X] T003 Declare the contract in include/midigenesis/orchestration/agent_findings.h with failing stubs in src/orchestration/agent_findings.cpp
- [X] T004 Write tests/core_standalone/agent_findings_check.cpp (oracle on the mode fixture) and tests/gui/test_agent_findings_panel.cpp including the NFR-003 timing smoke (64 tasks x 64 findings < 2 s, Release) with a stub src/gui/agent_findings_panel.{h,cpp}; record the red phase (build + failing runs, source revision) in .autonomy/evidence/MG-472/

## Phase 3: User Story 1 - See findings, where and how serious (P1)

- [X] T005 [US1] Implement recordCriticFindings in src/orchestration/agent_findings.cpp: blob kind diagnostic `mg.critic.findings/1`, event `critic.findings` subject = task, "<= 64 findings", "bar >= 1, bars >= 1", "severity and confidence 0..1", "text and suggestion <= 500 bytes, no control characters", idempotent by blob hash, empty report stores nothing, orch.findings.task, ws.service.read_only (FR-001)
- [X] T006 [US1] Implement buildFindingsView over critic.findings, candidate.rationale and critique.round records of every session task; severity levels (high >= 0.67, medium >= 0.34, low, "not recorded"); FR-007 order; damaged records as notes; text() (FR-002, FR-003, FR-007, FR-008)

## Phase 4: User Story 2 - Jump straight to the music (P1)

- [X] T007 [US2] Implement resolveTarget (bar -> ticks via the time map, overlapping section labels, present and missing note ids, inSong) and attach targets on the session branch head (FR-004)
- [X] T008 [US2] Implement src/gui/agent_findings_panel.{h,cpp}: table (Severity, Role, Where, Explanation, Source), Enter and double-click emit navigateRequested, last target accessor (FR-005, FR-009)

## Phase 5: User Story 3 - Metric caveats (P2)

- [X] T009 [US3] Implement metricCaveats from the metric registry plus the measurement basis; stated-finding caveat; caveat area follows the current row in the panel (FR-006)

## Phase 6: Polish

- [X] T010 [P] Capability map rows for the panel object names in docs/round3/ux/capability-map.md
- [X] T011 Release build, targeted ctest (agent findings, panel, independent critic, critique loop and proposal detail regressions), core-only Release build/ctest, research and ux checks; logs and README in .autonomy/evidence/MG-472/

## Dependencies

T001, T003 -> T004 -> US1 -> US2 -> US3 -> polish. T002 and T010 are independent.

## Optional real validation (not automated, not claimed)

Viewing findings recorded from a real Claude or Qwen session once the owner authorizes a real provider run (not done here).
