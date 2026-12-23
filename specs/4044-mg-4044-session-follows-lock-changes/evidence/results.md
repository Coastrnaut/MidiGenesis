# MG-4044: test run and planted faults

22 December 2026, Windows, Release. The programs were built from a local test branch: main, the lock features of the same day and switches for the
planted faults (`MG_PLANT`), which are not on this branch. Without a switch the programs run as built from the branches. feat/locks-central was in
it at ae6205cfea, feat/locks-follow-up at df8baf8c6c.

## Tests

The tests of quickstart.md, no switch.

| Test | Result | Seconds |
|---|---|---|
| `test_composer_resume_run` | passed | 3.09 |
| `test_composer_session` | passed | 45.33 |
| `test_composer_session_ext` | passed | 8.86 |
| `test_orch_coordination` | passed | 13.06 |
| `test_orch_state` | passed | 1.50 |
| `test_session_locks` | passed | 1.19 |

## Planted faults

Each fault was switched on for one run of the tests that have to catch it, and was off again afterwards. "Rows" are the data rows of a
test function that failed; the first failing assertion is quoted.

| Fault | What is changed | For | What failed | First failing assertion |
|---|---|---|---|---|
| 4044a | the coordinator never looks at the open song: the locks of the start are used | AC-1 | `followsTheLocksOfTheOpenSong` | 'person.sent[i].system == alone.sent[i].system + (i == told ? note : std::string())' was false (track, set and removed, request 2) |
| 4044a | the same | AC-1 | `parallelRolesGetTheLocksTogether` | 'at("locks") < at("parallel") && at("parallel") < at("start")' was false |
| 4044a | the same | AC-1 | `lockDuringTheWorkRefusesItsChange` | 'same->status == orch::ProposalStatus::NotStaged && same->pendingId.empty()' was false (revision_specialist s2) |
| 4044a | the same | AC-1 | `unreadableLocksRefuseEveryChange` | 'p.status == orch::ProposalStatus::NotStaged' was false |
| 4044a | the same | AC-1 | `locksDuringTheRunReachTheNextRole` | 'asked < told.size() && told[asked] == (role == 1)' was false (role 2, request 3) |
| 4044a | the same | AC-1 | `lockBeforeThePlanIsApproved` | 's.mock->told[i]' was false |
| 4044b | the locks are taken over before a role, not before the review | AC-2 | `parallelRolesGetTheLocksTogether` | Actual (asked) : 5; Expected (static_cast<int>(c.roleOrder().size()) - static_cast<int>(analysis) + 1): 6 |
| 4044b | the same | AC-2 | `lockDuringTheWorkRefusesItsChange` | 'same->status == orch::ProposalStatus::NotStaged && same->pendingId.empty()' was false (revision_specialist s2) |
| 4044b | the same | AC-2 | `unreadableLocksRefuseEveryChange` | 'p.status == orch::ProposalStatus::NotStaged' was false |
| 4044c | `withLocksOf` only adds locks, as before this feature | FR-007 | `takesOverLocks` | Actual (dump(orch::withLocksOf(song(), locked))): "{\"chords\":[{\"bass\":-1,\"duration\":384,\"locked\":false,\"pitchClasses\":[0,4,7],\"roman\":\"\",\"root\":0,\"start\":0,\"symbol\":\"C\"},{\"bass\":-1,\"duration\":384,\"locked\":false,\"pitchClasses\":[9,0 |
| 4044c | the same | FR-007 | `seesOtherDifferencesThanLocks` | 'orch::onlyLocksDiffer(base, locked)' was false (track) |
| 4044c | the same | FR-007 | `followsTheLocksOfTheOpenSong` | 'person.sent[i].system == alone.sent[i].system + (i == told ? note : std::string())' was false (track, set and removed, request 3) |
| 4044c | the same | FR-007 | `refusedPlanStaysWaiting` | Actual (doc->lastErrorCode()) : ""; Expected (QStringLiteral("ws.service.locked")): "ws.service.locked" |
| 4044c | the same | FR-007 | `refusedChangeStaysWaiting` | Actual (doc->lastErrorCode()) : ""; Expected (QStringLiteral("ws.service.locked")): "ws.service.locked" |
| 4044c | the same | FR-007 | `lockSetDuringTheSession` | Actual (doc.lastErrorCode()) : ""; Expected (QStringLiteral("ws.service.locked")): "ws.service.locked" |
| 4044c | the same | FR-007 | `locksDuringTheRunReachTheNextRole` | 'asked < told.size() && told[asked] == (role == 1)' was false (role 3, request 5) |
| 4044c | the same | FR-007 | `lockBeforeThePlanIsApproved` | 'p.approveRow(0)' was false (Running (mock-remote (mock provider, protocol test, not a real model))...) |
| 4044c | the same | FR-007 | `staleApprovalAndUndo` | 'p.approveRow(again)' was false |
| 4044d | another song does not end the following | edge case | `anotherSongIsNotFollowed` | Actual (std::count(s.mock->told.begin(), s.mock->told.end(), true)): 7; Expected (0) : 0 |
| 4044e | proposals from before a lock stay on the old version | FR-005 | `lockDuringTheWorkRefusesItsChange` | 'same->reason.find("lock") != std::string::npos && same->reason.find(name) != std::string::npos' was false (prepared on sequence 1, not the merge base 2) |
| 4044f | an approval is not refused as out of date | FR-006 | `refusedChangeStaysWaiting` | '!p.approveRow(static_cast<int>(rows[0]))' was false |
| 4044f | the same | FR-006 | `lockSetDuringTheSession` | 'p.statusText().contains("ws.service.stale")' was false (Not applied: ws.service.locked change alters locked material: track:DRUMS (track 3 of 3) Session completed (of) |
| 4044f | the same | FR-006 | `anotherSongIsNotFollowed` | '!s.panel.approveRow(static_cast<int>(rows.front()))' was false |

## The changed tests still catch the faults

Three cases of `test_composer_session` were changed after their first run, because they counted requests by the name of the role although one role
can ask a second specialist, or loaded a third song over a locked one. Each of them fails when the behaviour is taken away:

- a lock that is set during the run does not reach the next role: 4044a, `locksDuringTheRunReachTheNextRole`
- a change is approved into another song: 4044f, `anotherSongIsNotFollowed`
- a change is approved over a lock: fault 3947e of MG-3947, `lockSetDuringTheSession`, at the row that is approved after a lock was set in the
  running session

## Logs

The programs came from the local branch `wip/locks-all` (never pushed). The logs do not hold its commit; it was worked out on 23 December from the
branch's reflog and the times of the builds and logs. Every row of the tables above was compared with these logs and stands in them. They were
copied to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/` with a SHA256SUMS file.

| Log | What | Written | Commit of `wip/locks-all` |
|---|---|---|---|
| `normal.log` | the tests | 22 Dec 23:43 | `deab0bb371` |
| `plant-4044a.log` | planted fault 4044a | 22 Dec 23:49 | `deab0bb371` |
| `plant-4044b.log` | planted fault 4044b | 22 Dec 23:49 | `deab0bb371` |
| `plant-4044c.log` | planted fault 4044c | 22 Dec 23:49 | `deab0bb371` |
| `plant-4044d.log` | planted fault 4044d | 22 Dec 23:50 | `deab0bb371` |
| `plant-4044e.log` | planted fault 4044e | 22 Dec 23:50 | `deab0bb371` |
| `plant-4044f.log` | planted fault 4044f | 22 Dec 23:48 | `deab0bb371` |
