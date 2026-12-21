# Quickstart: MG-2255 AC-1

Build `test_history_reopen` (and `mg_studio_tests`) through the build token, then with QT_QPA_PLATFORM=offscreen:

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0614\.ac01_|test_history_reopen$|test_studio_history_search$)"
```

Expected: 1,005 versions listed after reopen; restore of the oldest gives 1,006 with the restored content on top; a
3-version workspace lists 3; `historyEntries(1)` gives 1.
