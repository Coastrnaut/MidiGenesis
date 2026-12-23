# Analysis: MG-1342 (speckit-analyze, 2026-12-22)

| ID | Severity | Finding | Fix |
|----|----------|---------|-----|
| I1 | MEDIUM | FR-005 "which check (its order number)" vs plan "n-th tool call of the attempt" | FR-005 now names the order number of the tool call within the attempt |
| U1 | LOW | extra harness test `backlog.cap_0056.ac02_accept_on_check_cli` beside the ledger name | kept; reported as a new test name |
| C1 | LOW | AC-1 has no tasks | by design: out of scope, carried by MG-4212 (lead and research, 2026-12-22) |

Coverage 8/8 FR to build (FR-009 only states what is out of scope), 10 tasks, 0 critical, 0 constitution conflicts.

## Second run, before the build (2026-12-22)

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| U1 | Underspecification | MEDIUM | FR-007, contract | The option on a tool arm without the check tool (`--rich-tools no`, comparison, GEN set) was not named | Refused like the other arms; spec, contract and T006 say so |
| E1 | Coverage | MEDIUM | Edge Cases | "Several accepted checks in one turn" had no test | T005 has the case |
| F1 | Inconsistency | LOW | plan, T007 | The harness case fits tests/qt/fs/fsd_same_call.cpp (its helpers), not fsa_route.cpp | Plan and T007 corrected |

9 FR (FR-009 only states what is out of scope, no task by design), 4 SC, 10 tasks, 0 critical, 0 unmapped tasks.
