# MG-3932: test run and planted faults

22 December 2026, Windows, Release. The programs were built from a local test branch: main, the lock features of the same day and switches for the
planted faults (`MG_PLANT`), which are not on this branch. Without a switch the programs run as built from the branches. feat/locks-central was in
it at ae6205cfea, feat/locks-follow-up at df8baf8c6c.

## Tests

The tests of quickstart.md, no switch.

| Test | Result | Seconds |
|---|---|---|
| `test_composer_session` | passed | 45.33 |
| `test_composer_session_ext` | passed | 8.86 |
| `test_document_workspace` | passed | 4.90 |
| `test_orch_state` | passed | 1.50 |

## Planted faults

Each fault was switched on for one run of the tests that have to catch it, and was off again afterwards. "Rows" are the data rows of a
test function that failed; the first failing assertion is quoted.

| Fault | What is changed | For | What failed | First failing assertion |
|---|---|---|---|---|
| 3932 | the session records the approval before the song is asked | AC-1, AC-2, SC-003 | `offlineJourneyFromPlan` | 'p.approveRow(again)' was false |
| 3932 | the same | AC-1, AC-2, SC-003 | `refusedPlanStaysWaiting` | Actual (p.coordinator()->status()) : 2; Expected (orch::SessionStatus::AwaitingApproval): 1 |
| 3932 | the same | AC-1, AC-2, SC-003 | `refusedChangeStaysWaiting` | Actual (stagedRows(p)): std::vector(); Expected (rows) : std::vector(0, 1) |
| 3932 | the same | AC-1, AC-2, SC-003 | `failedSaveCanBeTriedAgain` | Actual (stagedRows(p)): std::vector(); Expected (rows) : std::vector(0, 1) |
| 3932 | the same | AC-1, AC-2, SC-003 | `lockSetDuringTheSession` | Actual (stagedRows(p)): std::vector(); Expected (rows) : std::vector(0, 1) |

## Logs

The programs came from the local branch `wip/locks-all` (never pushed). The logs do not hold its commit; it was worked out on 23 December from the
branch's reflog and the times of the builds and logs. Every row of the tables above was compared with these logs and stands in them. They were
copied to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/` with a SHA256SUMS file.

| Log | What | Written | Commit of `wip/locks-all` |
|---|---|---|---|
| `normal.log` | the tests | 22 Dec 23:43 | `deab0bb371` |
| `plant-3932.log` | planted fault 3932 | 22 Dec 23:46 | `deab0bb371` |
