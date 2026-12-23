# MG-3947: test run and planted faults

22 December 2026, Windows, Release. The programs were built from a local test branch: main, the lock features of the same day and switches for the
planted faults (`MG_PLANT`), which are not on this branch. Without a switch the programs run as built from the branches. feat/locks-central was in
it at ae6205cfea, feat/locks-follow-up at df8baf8c6c.

## Tests

The tests of quickstart.md, no switch.

| Test | Result | Seconds |
|---|---|---|
| `core.ai_song_flow` | passed | 0.49 |
| `gui.ai_song_flow.accept_plan_value_parity` | passed | 10.33 |
| `gui.ai_song_flow.reopen_shows_plan` | passed | 5.02 |
| `test_ai_song_flow` | passed | 65.12 |
| `test_ai_song_flow_roles` | passed | 4.46 |
| `test_composer_resume_run` | passed | 3.09 |
| `test_composer_session` | passed | 45.33 |
| `test_orch_coordination` | passed | 13.06 |
| `test_session_locks` | passed | 1.19 |

## Planted faults

Each fault was switched on for one run of the tests that have to catch it, and was off again afterwards. "Rows" are the data rows of a
test function that failed; the first failing assertion is quoted.

| Fault | What is changed | For | What failed | First failing assertion |
|---|---|---|---|---|
| 3947a | the session compiles its plan without the open song | AC-1 | `sessionKeepsTheLocksOfTheSong` | 'sameLockedMusic(song, start, lock)' was false |
| 3947a | the same | AC-1 | `lockedSongRefusesTheStart` | '!(c.brief ? p.startFromBrief() : p.startFromPlan())' was false (brief over a locked track) |
| 3947a | the same | AC-1 | `refusedBriefOffersTheOpenPlan` | '!p.startFromBrief()' was false |
| 3947a | the same | AC-1 | `noOfferWithoutThePlanOfTheSong` | '!p.startFromBrief()' was false (no plan) |
| 3947a | the same | AC-1 | `offerEndsWithTheSong` | 'offer()' was false |
| 3947b | a plan that the locks refuse starts from the plan alone | AC-2 | `lockedSongRefusesTheStart` | '!(c.brief ? p.startFromBrief() : p.startFromPlan())' was false (brief over a locked track) |
| 3947b | the same | AC-2 | `refusedBriefOffersTheOpenPlan` | '!p.startFromBrief()' was false |
| 3947b | the same | AC-2 | `noOfferWithoutThePlanOfTheSong` | '!p.startFromBrief()' was false (no plan) |
| 3947b | the same | AC-2 | `offerEndsWithTheSong` | 'offer()' was false |
| 3947c | an approval does not take over the locks of the song | AC-3 | `lockSetDuringTheSession` | 'p.approveRow(taken.front())' was false (Not applied: ws.service.locked lock changes need kind lock_change; this change clears track:DRUMS (track 3 of ) |
| 3947c | the same | AC-3 | `lockBeforeThePlanIsApproved` | 'p.approveRow(0)' was false (Running (mock-remote (mock provider, protocol test, not a real model))...) |
| 3947c | the same | AC-3 | `staleApprovalAndUndo` | 'p.approveRow(again)' was false |
| 3947d | the lock text is added for a song without locks too | AC-4 | `namesWhatIsLocked` | Actual (orch::lockNote(song())): "\n\nLocked music (the person keeps it as it is; a change to it is refused): nothing. Propose changes to other music only."; Expected (std::string()) : "" |
| 3947d | the same | AC-4 | `songWithoutLocksSendsTheSameBytes` | Actual (free) : std::vector("You are the music theorist role of an offline-first MIDI composition tool. Write a short commentary (at most 600 characters) on the harmony findings given as JSON. Answer with one JSON object only: {\"commentary\": string}. Do not  |
| 3947d | the same | AC-4 | `followsTheLocksOfTheOpenSong` | 'person.sent[i].system == alone.sent[i].system + (i == told ? note : std::string())' was false (track, set and removed, request 2) |
| 3947d | the same | AC-4 | `locksDuringTheRunReachTheNextRole` | 'asked < told.size() && told[asked] == (role == 1)' was false (role 1, request 1) |
| 3947d | the same | AC-4 | `anotherSongIsNotFollowed` | Actual (std::count(s.mock->told.begin(), s.mock->told.end(), true)): 9; Expected (0) : 0 |
| 3947e | the song takes an approval over locked music | AC-2, AC-3 | `refusedChangeStaysWaiting` | '!p.approveRow(static_cast<int>(rows[0]))' was false |
| 3947e | the same | AC-2, AC-3 | `lockSetDuringTheSession` | '!p.approveRow(refused.front())' was false |
| 3947e | the same | AC-2, AC-3 | `offerEndsWithTheSong` | '!doc.apply("refused", [](Composition& c) { c.tracks[0].notes[0].velocity = 5; return okStatus(); })' was false |

## Logs

The programs came from the local branch `wip/locks-all` (never pushed). The logs do not hold its commit; it was worked out on 23 December from the
branch's reflog and the times of the builds and logs. Every row of the tables above was compared with these logs and stands in them. They were
copied to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/` with a SHA256SUMS file.

| Log | What | Written | Commit of `wip/locks-all` |
|---|---|---|---|
| `normal.log` | the tests | 22 Dec 23:43 | `deab0bb371` |
| `plant-3947a.log` | planted fault 3947a | 22 Dec 23:46 | `deab0bb371` |
| `plant-3947b.log` | planted fault 3947b | 22 Dec 23:47 | `deab0bb371` |
| `plant-3947c.log` | planted fault 3947c | 22 Dec 23:47 | `deab0bb371` |
| `plant-3947d.log` | planted fault 3947d | 22 Dec 23:48 | `deab0bb371` |
| `plant-3947e.log` | planted fault 3947e | 22 Dec 23:48 | `deab0bb371` |
