# Specification Analysis Report: MG-2357

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| U1 | Underspecification | HIGH | tasks.md T005, S5 | `audit-fields` registers its lists by name in a table (tools/repo_check/checks/audit_fields.cpp:28-30); without a `{"kRunSetupFields", "include/midigenesis/ai/audit.h"}` row the planted S5 is never caught | T005 now adds that row unconditionally |
| I1 | Inconsistency | MEDIUM | plan.md Testing, quickstart.md | Plan and quickstart name `cli.studio.audit_compare`; tasks name `backlog.r8_084.ac01_host` (pattern of backlog.rr19_0014.ac01_host) | Plan and quickstart use the tasks' names and regex |
| F1 | Inconsistency | LOW | spec.md | FR-010 and FR-011 sit before FR-009 | Reordered |

Coverage: FR-001 T001/T003; FR-002 T003/T009(S4); FR-003 T002; FR-004 T006/T009; FR-005 T006; FR-006 T004/T009; FR-007
T007/T011; FR-008 T009/T010; FR-009 T009; FR-010 T003/T006; FR-011 T006/T007. SC-001..003 T009.

Constitution: no conflicts (hashes only, mocks only, old audits unchanged, interface index regenerated). Metrics: 11 FR,
3 SC, 12 tasks, 100% coverage, 0 critical, 1 high, 1 medium, 1 low; all fixed.

## Second run, before the build (2026-12-22)

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| F1 | Inconsistency | LOW | tasks regex | FR-012's proof (`test_provider_factory`) was not in the regex | Added |

13 FR, 3 SC, 13 tasks, 0 critical, 0 unmapped tasks.
