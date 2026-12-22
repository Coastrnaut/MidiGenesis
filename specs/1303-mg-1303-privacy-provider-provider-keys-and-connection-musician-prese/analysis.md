# Analysis: MG-1303 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | HIGH | tasks.md T011, plan.md, quickstart.md | `tests/qt/test_claude_cli_usage_reader.cpp:44` also calls `choose(true)`; leaving it out would break that test once the setup gate lands | Added it to T011, the plan's callers, the regex and the quickstart |
| C1 | Underspecification | MEDIUM | contracts §resilience | `PolicyRefused` was mapped to the network remedy (a policy refusal is not a network fault), and "others" was not listed | PolicyRefused moved to other; every remaining `FailureKind` named |
| C2 | Underspecification | LOW | contracts §claude_connect | The table did not say it covers every kind | Added a note: all 14 `ConnectErrorKind` values (checked against claude_connect.h:120) |

## Coverage

| Requirement | Tasks |
|-------------|-------|
| FR-001..FR-003, SC-001 | T003, T004 |
| FR-004, FR-005, SC-002 | T005, T006 |
| FR-006..FR-008, SC-003 | T007-T011 |
| FR-009 | T004/T006 (planted inputs only), T009 (the fake program is never started) |

Constitution: no conflicts (offline core, opt-in route kept, no secrets in notices, Qt-free rules in mg_core).
Metrics: 9 FR, 3 SC, 14 tasks, coverage 100%, 0 ambiguities left, 0 duplicates, 0 critical findings.
Checked: the paths in T012 exist (core-step-dropped-tests.tsv, honesty-reasons.json); `ConnectErrorKind` and `FailureKind`
match include/midigenesis/ai/claude_connect.h:120 and provider.h:136.
