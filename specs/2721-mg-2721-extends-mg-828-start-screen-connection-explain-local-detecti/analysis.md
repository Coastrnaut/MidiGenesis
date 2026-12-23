# Specification Analysis Report: MG-2721

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| I1 | Inconsistency | MEDIUM | plan.md Project Structure, tasks.md T010 | Registration placed in tests/core/CMakeLists.txt while the MG-831 pattern it copies (executable args, ENVIRONMENT) lives in tests/mcp/CMakeLists.txt:165-181; both are included after src (CMakeLists.txt:104,114) so either works, but splitting the pattern invites drift | Registration moved beside unit.r6_mcp_validate_matches_cli in tests/mcp/CMakeLists.txt |
| C1 | Coverage | LOW | spec FR-006; tasks T002 | Fixture immutability is only implied by "copied fixtures" | T002 now states that sources are hashed before and after the run and must match |
| E1 | Coverage | LOW | spec SC-003 | "0 outbound connections" has no counter | T002 counts sends on every scripted provider and asserts no real provider object exists (as the predecessors do) |

Coverage: FR-001 T003-T009; FR-002 T003-T009; FR-003 T009; FR-004 T002; FR-005 T011; FR-006 T002; FR-007 (no task, by
design); FR-008 T006; FR-009 T002/T009. SC-001 T003-T009; SC-002 T011; SC-003 T002.

Constitution: Qt-free test, offline, mocks only, no new behaviour. Size over 3 h with a split proposal recorded.
Metrics: 9 FR, 3 SC, 12 tasks, 100% coverage of buildable requirements, 0 critical/high, 1 medium, 2 low; all fixed.
