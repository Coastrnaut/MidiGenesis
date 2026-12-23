# MG-3935: test run and planted faults

22 and 23 December 2026, Windows, Release. The programs were built from a local test branch: main, the lock features of the same day and switches for the
planted faults (`MG_PLANT`), which are not on this branch. Without a switch the programs run as built from the branches. feat/locks-central was in
it at ae6205cfea, feat/locks-follow-up at df8baf8c6c. The composer workbench, the plan editor and the plan bridge were built and run again with
feat/locks-central at 10296d666f.

## Tests

The tests of quickstart.md, no switch.

| Test | Result | Seconds |
|---|---|---|
| `core.shell_notifications` | passed | 0.23 |
| `core.shell_simple` | passed | 0.39 |
| `test_document_workspace` | passed | 4.90 |
| `test_failure_class_card` | passed | 4.24 |
| `test_import_damaged` | passed | 7.92 |
| `test_import_estimate` | passed | 3.06 |
| `test_import_preview` | passed | 4.90 |
| `test_session_view_restore` | passed | 20.16 |
| `test_simple_mode` | passed | 15.55 |
| `test_song_not_replaced` | passed | 43.28 |

## Planted faults

Each fault was switched on for one run of the tests that have to catch it, and was off again afterwards. "Rows" are the data rows of a
test function that failed; the first failing assertion is quoted.

| Fault | What is changed | For | What failed | First failing assertion |
|---|---|---|---|---|
| 3935 | `loadSong` says ok although the folder refused the song | all | `fiveCommandsOnALockedSong` | '!st.ok()' was false (Import MIDI) |
| 3935 | the same | all | `waitingEditsAndOtherWriters` | '!run(w, dir, "Import MIDI").ok()' was false |
| 3935 | the same | all | `readOnlyFolder` | '!run(second, dir, "Import MIDI").ok()' was false |
| 3935 | the same | all | `failedStoreIsNotImported` | '!run(w, dir, "Import MIDI").ok()' was false |
| 3935 | the same | all | `composedSongIsKept` | '!run(w, dir, "Compose").ok()' was false |
| 3935 | the same | all | `pageOffersTheKeptSong` | Actual (page->flow().state()): 3; Expected (FlowState::Kept) : 7 |
| 3935 | the same | all | `classicWindowPromisesNothing` | 'w.statusText().startsWith("Compose: the song was not replaced: track 'Bass' is locked")' was false |

## The wide run

350 tests that load a song or use locks ran in the shared build of batch Q at 8aff65a9b8 on 22 December. 336 passed. Twelve of the 14 failures are
tests that were corrected afterwards on this branch or on feat/locks-follow-up: that build holds an older state of both. With the corrections these
twelve pass in the local build. The other two belong to other features: `backlog.mg4053.ac03_apply_rule_core` (an old test, corrected on the branch
of MG-4053) and `gui.zoom_frame_budget` (time per picture: at best 35.24 ms
in the wide run where 33 ms are allowed, on a machine at full load; a run of this test alone was still to come when this was written).

## Logs

The programs came from the local branch `wip/locks-all` (never pushed). The logs do not hold its commit; it was worked out on 23 December from the
branch's reflog and the times of the builds and logs. Every row of the tables above was compared with these logs and stands in them. They were
copied to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/` with a SHA256SUMS file.

| Log | What | Written | Commit of `wip/locks-all` |
|---|---|---|---|
| `normal.log` | the tests | 22 Dec 23:43 | `deab0bb371` |
| `plant-3935.log` | planted fault 3935 | 22 Dec 23:21 | `7c8c13566d` |
| `wide.log` | the wide run | 22 Dec 23:56 | shared build `8aff65a9b8` |

Of the twelve corrected tests, eleven have their later pass in `normal.log` or `four.log` and
`backlog.cap_0572.ac01_warn_tempo_key_edit_over_locks` in `five.log`.
