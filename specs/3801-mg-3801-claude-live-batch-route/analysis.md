# Analysis: Live batch route to the Claude API

## Before the implementation (2026-12-21)

13 requirements, 5 success criteria and 19 tasks were compared. Every requirement has a task and every task a requirement.
No conflict with the constitution, no open question, no duplicate. One low finding: the phase of US4 stands after that of US5
although it is needed first; the dependencies section of tasks.md already puts T016 before T013.

## Fail checks (2026-12-21)

Each change was made, built and tested with all 13 `backlog.cap_0044` tests, then undone. Nothing of this was committed.

| Changed | Result |
|---|---|
| The sent offer is not marked as used | `ac05` failed (and `ac01` of MG-1330) |
| A lost answer counts as refused and the offer stays usable | `ac06` failed |
| The results address of the answer is followed | `ac07` failed |
| No retention rule | `ac08` failed |
| The window sends without an acceptance | `ac09` failed |

## Converge (2026-12-21)

All 13 requirements, 5 success criteria, the scenarios of the 5 stories and 19 tasks were checked against the code. No
remaining work. No real batch was sent: how the real provider behaves is not tested.

## Results (2026-12-21, after the merge of main 6c49256214)

90 selected tests ran (batch, attempt ledger, transport, Claude, payload, provider window, consent, workspace and the
governance checks). 89 passed, among them every test of this feature. `governance.r6_test_honesty` failed because the two
tests of MG-3800 had no entry in its list; after the entry was added it passed.
