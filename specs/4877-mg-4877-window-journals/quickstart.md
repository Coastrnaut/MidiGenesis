# Quickstart: MG-4877

```text
ctest --preset agent-ninja-release -R "^(test_mg4877_window_journals|test_recovery_journal_kept|test_studio_shutdown|test_document_workspace|test_autosave_failure_notice|test_studio_autosave|test_classic_lock_rule|test_studio)$" --timeout 900
```

By hand: open two windows, make a song in each, wait for the autosave, end both in the task manager, start the studio twice. Each start offers one song.
