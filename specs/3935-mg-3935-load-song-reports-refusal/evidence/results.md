# MG-3935: test run and planted faults

22 December 2026, Windows, Release. The programs were built from a local test branch: main, the lock features of the same day and switches for the
planted faults (`MG_PLANT`), which are not on this branch. Without a switch the programs run as built from the branches. feat/locks-central was in
it at ae6205cfea, feat/locks-follow-up at df8baf8c6c.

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
