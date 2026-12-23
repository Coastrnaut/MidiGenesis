# MG-4043: test run and planted faults

22 December 2026, Windows, Release. The programs were built from a local test branch: main, the lock features of the same day and switches for the
planted faults (`MG_PLANT`), which are not on this branch. Without a switch the programs run as built from the branches. feat/locks-central was in
it at ae6205cfea, feat/locks-follow-up at df8baf8c6c.

## Tests

The tests of quickstart.md, no switch.

| Test | Result | Seconds |
|---|---|---|
| `core.ai_song_flow` | passed | 0.49 |
| `core.llm_song_plan` | passed | 0.63 |
| `core.llm_song_plan_divergence` | passed | 0.55 |
| `gui.ai_song_flow.accept_plan_value_parity` | passed | 10.33 |
| `gui.ai_song_flow.reopen_shows_plan` | passed | 5.02 |
| `test_ai_song_flow` | passed | 65.12 |
| `test_ai_song_flow_roles` | passed | 4.46 |
| `test_composer_session` | passed | 45.33 |
| `test_composer_session_ext` | passed | 8.86 |

## Planted faults

Each fault was switched on for one run of the tests that have to catch it, and was off again afterwards. "Rows" are the data rows of a
test function that failed; the first failing assertion is quoted.

| Fault | What is changed | For | What failed | First failing assertion |
|---|---|---|---|---|
| 4043a | the locks are not looked at before the planning request | AC-1 | `lockedSongIsNotAsked` | '!p.ask()' was false (track) |
| 4043b | the locks are not looked at again when the plan has come back | AC-2 | `lockSetDuringTheRequest` | 'text.startsWith("Not approved: the plan cannot keep") && text.contains(c.named)' was false (track: The plan is approved (session ses_01a2a126-33b3-739f-b9d6-44c641947630) but the generation did not star) |

## Logs

The programs came from the local branch `wip/locks-all` (never pushed). The logs do not hold its commit; it was worked out on 23 December from the
branch's reflog and the times of the builds and logs. Every row of the tables above was compared with these logs and stands in them. They were
copied to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/` with a SHA256SUMS file.

| Log | What | Written | Commit of `wip/locks-all` |
|---|---|---|---|
| `normal.log` | the tests | 22 Dec 23:43 | `deab0bb371` |
| `plant-4043a.log` | planted fault 4043a | 22 Dec 23:25 | `7c8c13566d` or `69ff8ee24c` (a build was running at that time) |
| `plant-4043b.log` | planted fault 4043b | 22 Dec 23:26 | `7c8c13566d` or `69ff8ee24c` (a build was running at that time) |
