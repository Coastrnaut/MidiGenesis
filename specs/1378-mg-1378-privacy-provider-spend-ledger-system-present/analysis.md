# Specification Analysis Report: MG-1378

Run of `/speckit-analyze` on spec.md, plan.md, tasks.md (with research.md, data-model.md and both contracts) and the
constitution 3.1.0. Each finding was fixed in the same commit; the "Fix" column says where.

| ID | Category | Severity | Location(s) | Summary | Fix |
|----|----------|----------|-------------|---------|-----|
| C1 | Coverage | HIGH | spec FR-001, tasks T002/T006 | The record writer change (reasoning tokens only with a breakdown) had no test: T006 reads planted folders only | T006 now also drives `runFactory` with a planted `Route`/`RouteSender` double (no network) whose answers carry usage with and without `reasoningReported`, and asserts the field is written only in the first case |
| U1 | Underspecification | MEDIUM | tasks T011, plan Testing | The Qt test's ctest name differs from its program name; the registration form was not stated | T011 now says `add_test(NAME backlog.cap_0092.ac02_dry_bounds_vs_mock_usage COMMAND test_real_validation_dry_compare)` with the neighbours' environment |
| I1 | Inconsistency | LOW | spec Edge Cases vs data-model validation | Both say an invalid reported number is missing for that field only; data-model adds that the attempt still counts as reported for the other fields | spec Edge Cases bullet 4 now says the same |
| A1 | Ambiguity | LOW | contracts/dry-compare.md, spec FR-009 | The read-failure code `real.compare_read` (exit 3) existed only in the contract | FR-009 names it |

## Coverage summary

| Requirement | Has task? | Task IDs |
|---|---|---|
| FR-001 reasoning field only with a breakdown | yes | T002, T006 |
| FR-002 per-song fields and tags | yes | T003, T004, T006 |
| FR-003 missing never zero | yes | T004, T006 |
| FR-004 reasoning never derived | yes | T004, T006 |
| FR-005 completeness, mean denominator | yes | T003, T004, T006 |
| FR-006 read-only report command | yes | T005, T006 |
| FR-007 integer dry-run bounds | yes | T008, T010 |
| FR-008 comparison marks | yes | T009, T010 |
| FR-009 mismatch / not-mock / read refusals | yes | T009, T010 |
| FR-010 no charge wording | yes | T009, T010 |
| FR-011 mock-only tests | yes | T006, T010 |
| FR-012 no prompt/answer/key text | yes | T004, T009 |
| SC-001..SC-004 | yes | T006 (SC-001, SC-004), T010 (SC-002, SC-003) |

**Constitution alignment**: no conflict (Qt-free core for the report; the comparison stays in the Qt paid-run driver;
dry run still sends nothing; honest measurement of missing values; privacy by labels and counts).

**Unmapped tasks**: none (T001, T012-T014 are process tasks).

**Metrics**: 12 functional requirements, 4 success criteria, 14 tasks, coverage 100%, ambiguities 1, duplications 0,
critical issues 0. After the fixes: 0 open findings.
