# Quickstart: MG-4932

1. `ctest --preset agent-ninja-release -R "^(core\.composer_quickstart|core\.composer_brief|test_quick_start_wizard|test_recovery_messages)$"` with
   `QT_QPA_PLATFORM=offscreen`. Expected: all pass.
2. Apply each plant named in tasks.md, build the named target and run its test. Expected: red.
3. By hand: New song, paste more than 16 KiB, Next (refused), Cancel, New song. Expected: the text is there, and the status line
   asks to shorten it.
