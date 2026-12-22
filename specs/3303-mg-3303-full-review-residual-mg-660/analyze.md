# Specification Analysis Report: MG-3303

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | plan.md, tasks.md T007, contracts/census.md | Test name `backlog.r8_660.*` borrows the Round 8 backlog prefix although MG-3303 is no R8 row | Name it `provider.redirect_relay_all_paths` (an existing-style area prefix); fold into T007 |
| C1 | Coverage | LOW | spec FR-004 "body is never sent a second time" | Measured only on the first server's request count | T005 asserts exactly one request per send at the first server (SC-002) |
| U1 | Underspecification | LOW | tasks T004 | "beside the other governance cmake -P checks" names no file | T004 registers in tests/CMakeLists.txt next to governance.temp_leak |

## Coverage

| Requirement | Has task | Tasks |
|-------------|----------|-------|
| FR-001 | yes | T001, T002 |
| FR-002 | yes | T002 |
| FR-003 | yes | T003 |
| FR-004 | yes | T005 |
| FR-005 | yes | T006 |
| FR-006 | yes | T005, T006 |
| SC-001..004 | yes | T002-T006, T008 |

Constitution: no conflict (tests only, C++/CMake, loopback, Qt-free core untouched).

Metrics: 6 FR, 4 SC, 9 tasks, coverage 100%, ambiguities 0, duplicates 0, critical 0.

Next: proceed to implement with I1 and U1 folded into T007 and T004.
