# How to check it

    ctest --preset agent-ninja-release -R "^(test_project|test_recovery_journal_kept|test_autosave_failure_notice|test_studio|test_ws_cli)$"

By hand, offline: put a text file with a few letters at the place of `recovery.mgj` (see `docs/guides/troubleshooting.md`) and start the studio. The status bar names the file and the name it was moved to (`recovery.unreadable-<UTC>.mgj`). That file is unchanged; after new work and a crash the next start offers the work.
