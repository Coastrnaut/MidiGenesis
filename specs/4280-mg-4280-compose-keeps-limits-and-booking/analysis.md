# Analysis: MG-4280 (2026-12-23, before the code)

| ID | Severity | Finding | Done |
|---|---|---|---|
| E1 | MEDIUM | T003 named no test for a cost limit without a price, a repair request stopped by a limit, and two jobs at once | added to T003 |
| F1 | LOW | FR-007 could be read as forbidding the one repair request | FR-007 says it is a new, checked request |
| E2 | LOW | FR-008 is checked by the number of requests, not by their text | accepted: the text is built by code this change does not touch |

Coverage: FR-001, 003, 008 → T003, T006; FR-002 → T003, T004 to T006; FR-004, 005 → T008, T009; FR-006 → T003, T007, T008;
FR-007 → T003, T008; FR-009 → T003, T008, T010. SC-001, 002, 004, 005 → T003; SC-003 → T008. No conflict with the
constitution, no task without a requirement.

## Converge (2026-12-23, read from the code; nothing is built or run yet)

Code: `src/gui/mainwindow.cpp` lines of commit 02d92d0911. Tests: slots of `tests/gui/test_mg4280_compose_limits.cpp`.

| Item | Met by | Test |
|---|---|---|
| FR-001 | applySpendSafety at 1803 (Claude) and 1888 (local), passed on at 1820 and 1896 | tokenLimit, costLimit |
| FR-002 | the used ledger stored at 1829 and 1906, taken up in `src/qt/provider_factory.cpp:397` | requestLimitOverTwoComposes |
| FR-003 | the budget layer refuses before the adapter; no approver is set | tokenLimit, costLimit, costLimitWithoutPrice |
| FR-004 | takeSpendSafety passes the record binding on (1731) | recordBeforeAndAfter |
| FR-005 | the existing record layer refuses (budget.persistent_unavailable) | recordUnwritableSendsNothing |
| FR-006 | noteBudgetStop (1748), shown by announcePlanFallback | every stopped case checks the one notice |
| FR-007 | retries stay off (`studioChainLimits`); the fallback is offline only | the MOCK counts in every test |
| FR-008 | limits of 0 stay unlimited | noLimitSendsBoth |
| FR-009 | the tests open the window and use the dialog's values | patches planted-4280-limit-ignored, planted-4280-limit-per-press, planted-4280-no-booking |
| SC-001 | as FR-001 | tokenLimit, costLimit |
| SC-002 | as FR-002 | requestLimitOverTwoComposes |
| SC-003 | as FR-004 | recordBeforeAndAfter |
| SC-004 | as FR-006 | tokenLimit, costLimit |
| SC-005 | as FR-008 | noLimitSendsBoth |
| US1/AC1, AC2 | as FR-001 | tokenLimit, costLimit |
| US1/AC3 | as FR-002 | requestLimitOverTwoComposes |
| US1/AC4 | as FR-008 | noLimitSendsBoth |
| US2/AC1, AC2 | as FR-004 | recordBeforeAndAfter |
| US2/AC3 | as FR-005 | recordUnwritableSendsNothing |
| Edge: repair request, cancelled wait, no price | noteBudgetStop, waitForTurn (1740), the budget layer | requestLimitStopsRepair, cancelledWaitSendsNothing, costLimitWithoutPrice |
| Edge: changed limit, no workspace | limits read at each press; no binding without a workspace | gap found: tests added as T015 and T016 |

Open until the build: T001 to T016 need a log.
