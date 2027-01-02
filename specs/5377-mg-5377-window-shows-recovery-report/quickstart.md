# Quickstart: MG-5377

Prerequisite: a Release build tree (docs/guides, build guide) with `mg_studio_tests` and `mg_core_tests` (after MG-4667; the tests don't exist yet). The window tests run offscreen (`QT_QPA_PLATFORM=offscreen`).

1. `ctest --preset agent-ninja-release -R "^backlog\.mg_5377\.|^backlog\.mg_3054\.|test_studio_recovery|test_recovery_approved_take"`: all pass.
2. By hand: open a copy of a song, store a change, end the studio in the task manager, open the song again and choose Recover. The text
   begins as the [contract](contracts/recovery-summary.md) says, with the local save time.
