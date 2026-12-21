# Analysis: MG-3802

## Before implementation (2026-12-21)

| ID | Kind | Severity | Finding | Done |
|---|---|---|---|---|
| I1 | Inconsistency | Medium | SC-005 named two planted faults, quickstart.md three | SC-005 names the same three |
| C1 | Coverage | Medium | FR-011 (not in archives) had no check | T005 checks an exported archive |
| I2 | Inconsistency | Low | the plan gave principle IV a wrong title | corrected |

| Requirement | Tasks |
|---|---|
| FR-001 | T005, T007 |
| FR-002 | T002, T005 |
| FR-003 | T005, T006, T009 |
| FR-004 | T003, T005, T006 |
| FR-005 | T005, T006 |
| FR-006, FR-007 | T009, T010 |
| FR-008 | T002, T004, T011, T012 |
| FR-009 | T004 |
| FR-010 | T005, T007 |
| FR-011 | T004, T005 |
| FR-012 | T005, T008 |
| SC-001 to SC-004 | T005, T009 |
| SC-005 | T015 |

12 requirements and 5 criteria, 15 tasks, all covered. No conflict with the constitution. No open question.

## Fail checks (2026-12-21)

Each change was made, built and tested with all 13 `backlog.cap_0044` tests, then undone. Nothing of this was committed.

| Changed | Result |
|---|---|
| The window does not read the records of the song | `ac10` failed (and `ac11`) |
| A resumed batch is submitted again | `ac10` failed |
| A saved record is submitted at opening | `ac11` failed |

A document opens one song only, so the test of US1 scenario 6 tells the provider window about the other song directly.

## Converge (2026-12-21)

All 12 requirements, 5 success criteria, the scenarios of the 3 stories and 15 tasks were checked against the code. No
remaining work.

## Results (2026-12-21, after the merge of main 6c49256214)

90 selected tests ran (batch, attempt ledger, transport, Claude, payload, provider window, consent, workspace and the
governance checks). 89 passed, among them every test of this feature. `governance.r6_test_honesty` failed because the two
tests of MG-3800 had no entry in its list; after the entry was added it passed.
