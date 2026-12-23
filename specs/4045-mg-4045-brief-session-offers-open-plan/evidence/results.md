# MG-4045: test run and planted faults

22 December 2026, Windows, Release. The programs were built from a local test branch: main, the lock features of the same day and switches for the
planted faults (`MG_PLANT`), which are not on this branch. Without a switch the programs run as built from the branches. feat/locks-central was in
it at ae6205cfea, feat/locks-follow-up at df8baf8c6c.

## Tests

The tests of quickstart.md, no switch.

| Test | Result | Seconds |
|---|---|---|
| `test_composer_session` | passed | 45.33 |
| `test_composer_session_ext` | passed | 8.86 |

## Planted faults

Each fault was switched on for one run of the tests that have to catch it, and was off again afterwards. "Rows" are the data rows of a
test function that failed; the first failing assertion is quoted.

| Fault | What is changed | For | What failed | First failing assertion |
|---|---|---|---|---|
| 4045a | no offer is made | AC-1 | `refusedBriefOffersTheOpenPlan` | 'text.contains("start from the plan \"" + title.shown + "\" of the open song")' was false (Not started: the plan's PPQ, tempo or meter map differs from the base composition's time map. Locked in this s) |
| 4045a | the same | AC-1 | `offerEndsWithTheSong` | 'offer()' was false |
| 4045b | the track names are not compared: the plan of another song is offered | AC-2 | `noOfferWithoutThePlanOfTheSong` | 'p.statusText().startsWith("Not started:") && p.statusText().endsWith(kPlainRefusal)' was false (plan of another song: Not started: the plan's PPQ, tempo or meter map differs from the base composition's time) |
| 4045c | the offered plan starts without the button | AC-1 | `refusedBriefOffersTheOpenPlan` | '!p.startFromBrief()' was false |
| 4045c | the same | AC-1 | `offerEndsWithTheSong` | 'offer()' was false |
