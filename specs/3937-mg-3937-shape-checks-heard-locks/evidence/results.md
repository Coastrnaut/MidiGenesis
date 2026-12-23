# MG-3937: test run and planted faults

22 December 2026, Windows, Release. The programs were built from a local test branch: main, the lock features of the same day and switches for the
planted faults (`MG_PLANT`), which are not on this branch. Without a switch the programs run as built from the branches. feat/locks-central was in
it at ae6205cfea, feat/locks-follow-up at df8baf8c6c.

## Tests

The tests of quickstart.md, no switch.

| Test | Result | Seconds |
|---|---|---|
| `analysis.fault_term_shapes` | passed | 0.73 |
| `backlog.cap_0180.ac02_expression_shapes_existing_notes` | passed | 0.40 |
| `backlog.mg_4060.us1_one_shape_check` | passed | 0.21 |
| `cli.harmonize` | passed | 4.11 |
| `cli.locks_before_saving_commands` | passed | 64.43 |
| `cli.locks_before_saving_function` | passed | 0.44 |
| `cli.locks_before_saving_writers` | passed | 0.77 |
| `cli.restyle` | passed | 6.98 |
| `cli.shape_expression` | passed | 5.86 |
| `core.harmony.harmonize_key_change` | passed | 0.49 |
| `core.harmony.harmonize_melody` | passed | 0.37 |
| `core.melody.restyle_bars_keeps_relations` | passed | 0.48 |
| `mcp.melody_harmonize` | passed | 5.28 |

## Planted faults

Each fault was switched on for one run of the tests that have to catch it, and was off again afterwards. "Rows" are the data rows of a
test function that failed; the first failing assertion is quoted.

| Fault | What is changed | For | What failed | First failing assertion |
|---|---|---|---|---|
| 3937a | `shape` compares only what the old comparison knew | AC-1 | `locks_before_saving_check` (11 rows: shape, a slower tempo in locked bars; shape, a pedal held into locked bars; shape, an expression held into locked bars; shape, an old expression is replaced; ...) | shape, a slower tempo in locked bars: exit 0, expected 5; shaped track=Lead strategy=ex_cadence_ritardando notes=32 pitches_unchanged=true tempo_changes=5 controls=0 |
| 3937b | `harmonize` and `restyle` write another key; the lock rule must refuse it | AC-2 | `locks_before_saving_check` (4 rows: restyle of other bars; harmonize of other bars; harmonize with a locked section; restyle beside a locked section) | restyle of other bars: exit 5; error: [restyle.lock_violation] the change touches locked material, so nothing was saved. Unlock it first, or leave it out of the change: region lock rl1 (bars 5-6, reason: approved melody) is set (its key would change from bar 5 |
| 3937bo | the same key change with the old comparison: it is written | AC-2 | `locks_before_saving_check` (6 rows: harmonize over locked notes; restyle of locked bars; restyle of other bars; harmonize of other bars; ...) | harmonize over locked notes: expected [harmonize.lock_violation] 'region lock rl1 (bars 5-6, reason: approved melody) is set (track 'Harmony' would change in bar', got 'error: [harmonize.lock_violation] old comparison |
| 3937c | `harmonize` and `restyle` write a pedal into the first bar; the lock rule must refuse it | AC-2 | `locks_before_saving_check` (1 row: restyle beside a locked section) | restyle beside a locked section: exit 5; error: [restyle.lock_violation] the change touches locked material, so nothing was saved. Unlock it first, leave it out of the change, or set the value back before the locked bars: section 'Chorus' (bars 5-8) is locked  |
| 3937co | the same pedal with the old comparison: it is written | AC-2 | `locks_before_saving_check` (3 rows: harmonize over locked notes; restyle of locked bars; restyle beside a locked section) | harmonize over locked notes: expected [harmonize.lock_violation] 'region lock rl1 (bars 5-6, reason: approved melody) is set (track 'Harmony' would change in bar', got 'error: [harmonize.lock_violation] old comparison |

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
| `plant-3937a.log` | planted fault 3937a | 22 Dec 23:10 | `7c8c13566d` |
| `plant-3937b.log` | planted fault 3937b | 22 Dec 23:11 | `7c8c13566d` |
| `plant-3937bo.log` | planted fault 3937bo | 22 Dec 23:12 | `7c8c13566d` |
| `plant-3937c.log` | planted fault 3937c | 22 Dec 23:12 | `7c8c13566d` |
| `plant-3937co.log` | planted fault 3937co | 22 Dec 23:13 | `7c8c13566d` |

The output of the 17 commands of both programs is kept there in `cmp/old` and `cmp/new`; compared again on 23 December, all 68 files are the same.
