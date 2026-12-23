# Quickstart: MG-4202

Build `mg_qt_tests` and `mg_studio_tests` (preset `agent-ninja-release`), then:

```text
ctest --preset agent-ninja-release -R "^(test_project|test_ws_cli|test_recovery_journal_kept|core\.workspace_legacy_import_standalone)$"
```

Planted faults, taken back afterwards:

1. The condition of MG-3913 is put back: `journalCountsARecordWithoutItsLineBreak` fails.
2. The search goes on one character behind the end of the song: scenario 2 of that test fails.
3. The song may go past the end of its line: `longDamagedJournalIsReadQuickly` fails.
4. A header text looks for its line break past the next header text: `longDamagedJournalIsReadQuickly` fails.
5. The check sum is not compared: `journalReadsPastDamagedRecords` fails.

The results go to `C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-4202/results.md`.
