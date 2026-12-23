# MG-3936: test run and planted faults

22 December 2026, Windows, Release. The programs were built from a local test branch: main, the lock features of the same day and switches for the
planted faults (`MG_PLANT`), which are not on this branch. Without a switch the programs run as built from the branches. feat/locks-central was in
it at ae6205cfea, feat/locks-follow-up at df8baf8c6c.

## Tests

The tests of quickstart.md, no switch.

| Test | Result | Seconds |
|---|---|---|
| `cli.kick_lock_mg3762` | passed | 8.23 |
| `cli.locks_before_saving_commands` | passed | 64.43 |
| `cli.locks_before_saving_function` | passed | 0.44 |
| `cli.locks_before_saving_writers` | passed | 0.77 |
| `core.kick_lock_mg3762` | passed | 0.32 |

## Planted faults

Each fault was switched on for one run of the tests that have to catch it, and was off again afterwards. "Rows" are the data rows of a
test function that failed; the first failing assertion is quoted.

| Fault | What is changed | For | What failed | First failing assertion |
|---|---|---|---|---|
| 3936a | `kick-lock` does not ask the lock rule before it saves | AC-1 | `locks_before_saving_check` (22 rows: kick-lock, track to no-kick.mgproj; kick-lock, track to no-kick.mid; kick-lock, track to a chart; kick-lock, track; ...) | kick-lock, track to no-kick.mgproj: exit 0, expected 5; kick_lock bass=Bass drums=Drums window=60 bass_notes=32 on_kick=0/32 -> 2/32 moved=2 |
| 3936b | the row of `cmdKickLock` is taken out of `tests/cli/song_writers.tsv` | AC-2 | `locks_before_saving_check` (1 row: tests/cli/song_writers.tsv) | tests/cli/song_writers.tsv: main.cpp cmdKickLock: writes a song and is not in the list. Call refuseLocked before the first write and add it as checked, or add it with the reason why it needs no check |

## Songs without locks give the same bytes

The program from before this feature and the new one ran the same 17 commands on the same song without locks (a project, a MIDI file and a chart):
4 times `kick-lock`, 8 times `shape` with tempo, pedal and expression, 2 times `harmonize`, 2 times `restyle`, 1 time `kick-lock` on a chart. All 68
files, texts and exit codes were the same.

## Logs

The programs came from the local branch `wip/locks-all` (never pushed). The logs do not hold its commit; it was worked out on 23 December from the
branch's reflog and the times of the builds and logs. Every row of the tables above was compared with these logs and stands in them. They were
copied to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/` with a SHA256SUMS file.

| Log | What | Written | Commit of `wip/locks-all` |
|---|---|---|---|
| `normal.log` | the tests | 22 Dec 23:43 | `deab0bb371` |
| `plant-3936a.log` | planted fault 3936a | 22 Dec 23:09 | `7c8c13566d` |
| `plant-3936b.log` | planted fault 3936b | 22 Dec 23:17 | `7c8c13566d` |

The output of the 17 commands of both programs is kept there in `cmp/old` and `cmp/new`; compared again on 23 December, all 68 files are the same.
