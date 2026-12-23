# MG-4202: test run and planted faults

22 December 2026, Windows, Release. The programs were built from a local test branch: main, this branch, the lock features of the same day and
switches for the planted faults (`MG_PLANT`), which are not on this branch. Without a switch the programs run as built from the branches.
`src/core/project.cpp` there differs from this branch only by the switches.

## Tests

`ctest --preset agent-ninja-release` with the names below, no switch: 4 of 4 passed.

| Test | Result | Holds |
|---|---|---|
| `test_project` | passed, 6.39 s | `journalReadsPastDamagedRecords` (unchanged since MG-3913), `journalCountsARecordWithoutItsLineBreak`, `longDamagedJournalIsReadQuickly` |
| `test_ws_cli` | passed, 5.51 s | `importJournalRecordWithoutItsLineBreak` |
| `test_recovery_journal_kept` | passed, 10.85 s | `restoreOffersARecordWithoutItsLineBreak` |
| `core.workspace_legacy_import_standalone` | passed, 0.63 s | the other reader of the recovery file |

## Planted faults

Each fault was switched on for one run of the same registered tests and was off again afterwards.

| Fault | What is changed | The test that failed | At |
|---|---|---|---|
| 4202a | the condition of MG-3913 is put back: a line break or the end of the file must follow the song | `journalCountsARecordWithoutItsLineBreak` | `r.ok()`, "scenario 1: a torn record behind it" |
| 4202a | the same | `importJournalRecordWithoutItsLineBreak` | pitch 60 of the older autosave, expected 70 |
| 4202a | the same | `restoreOffersARecordWithoutItsLineBreak` | pitch 60 of the older autosave in the window, expected 65 |
| 4202b | the search goes on one character behind the end of the song | `journalCountsARecordWithoutItsLineBreak` | the count of notes, "a header text in its title, a whole record right behind it" |
| 4202c | the song may go past the end of its line | `longDamagedJournalIsReadQuickly` | `ms < 10000`, 105,894 ms |
| 4202d | a header looks for its line break past the next header text | `longDamagedJournalIsReadQuickly` | `ms < 10000`, 36,726 ms |
| 4202e | the check sum is not compared | `journalReadsPastDamagedRecords` | expected `journal.empty`, got `json.syntax` |
| 4202e | the same | `journalCountsARecordWithoutItsLineBreak` | the count of notes, "a later autosave with a wrong check sum behind it" |
