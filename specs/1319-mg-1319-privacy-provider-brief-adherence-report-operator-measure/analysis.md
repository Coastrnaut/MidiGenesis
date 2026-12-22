# Specification Analysis Report: MG-1319

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| U1 | Underspecification | MEDIUM | tasks T002 | The `Admission` struct is private beside the rule (studio_provider.cpp:212); exposing the function alone does not compile | T002 moves the struct into studio_provider.h too |
| U2 | Underspecification | MEDIUM | tasks T008, research R4 | How a plant runs without a product switch was unstated | T008: plants are modes of the check only (P1: the check runs the real role run and reads its first reservation as the "dry-run price"; P2: the check prices the bare request); no product flag is added |
| C1 | Coverage | LOW | FR-008 | Constraint with no task | Recorded as task-free |

Coverage: FR-001 T001/T004/T005; FR-002 T002/T005; FR-003 T003/T004/T006; FR-004 T005/T008; FR-005 T006; FR-006
T005/T008; FR-007 T008/T009; FR-008 none (constraint). SC-001..003 T008.

Constitution: offline default kept (provider required, never called), mocks never real, consent untouched, no registry
rows. Metrics: 8 FR, 3 SC, 9 tasks, 100% coverage of buildable requirements, 0 critical/high, 2 medium, 1 low; all addressed.

## Second run, against main adb051a866 (2026-12-22, before the build)

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| F1 | Inconsistency | HIGH | spec FR-002, plan step 3 | The planned admission function (CLI copy) ignores role budgets and unknown cost: a dry run could say would_admit where the real run refuses | `ProviderBudgetLedger::check`, shared with `reserve`; US1 scenario 4 added |
| F2 | Inconsistency | MEDIUM | FR-003, T005 | Two texts for the estimate label | FR-003 names the existing preflight label |
| F3 | Inconsistency | LOW | contract | Exit code 2 missing | Added |

8 FR, 3 SC, 9 tasks, 0 critical, 0 unmapped tasks; all three findings addressed.
