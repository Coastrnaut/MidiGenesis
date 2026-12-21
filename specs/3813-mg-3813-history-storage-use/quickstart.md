# Quickstart: MG-3813

Build `mg_studio_tests` through the build token, then:

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0614\.ac02_|test_storage_use$|test_studio_storage$)"
```

Expected: on 1,005 edits every kind is listed largest first and the sizes add up to the stored total; five versions are
named; the song file and one backup are shown; the statement is visible before any choice; after a removal Undo does not
bring the candidate back; the stored content is unchanged by showing the window.

## Fail check (2026-12-21)

src/gui/storage_dialog.cpp without the list and the statement: `test_storage_use` fails in `largeHistory` (test_storage_use.cpp:100, the shown lines are missing) and `newSongAndUnreadableBackup`.
The same tests pass with the code restored.
