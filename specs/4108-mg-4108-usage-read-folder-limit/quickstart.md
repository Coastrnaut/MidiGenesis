# Quickstart: MG-4108

All checks use the planted stand-in (`fake_claude_cli`) and a made-up clock; the real `claude` is never run.

1. Build the needed targets through the build token: `fake_claude_cli mg_core_tests mg_qt_tests midigenesis_ws
   mg_repo_check` (preset `agent-ninja-release`).
2. Run through the test token:
   `ctest --preset agent-ninja-release -R "^(core.cli_usage_reader|test_claude_cli_usage_reader|cli.factory_auto_usage|governance.interface_index)$"`
3. Expected:
   - `core.cli_usage_reader`: the decision table of data-model.md, every row.
   - `test_claude_cli_usage_reader`: `folderLimitEightThenThirtyMinutes` (8 starts, none for 30 minutes, then 1; a
     failure gives 30 more; a success gives count 0), `readOnlySharedFileStartsNothing` (0 starts),
     `suspectedReplyStopsTheFolder` (60 lanes, 1 start, also after 24 h; cleared, then one read),
     `deadLaneCountsAsAFailure`, and every MG-3929 function unchanged.
   - `cli.factory_auto_usage`: a pause line names `cli.usage.folder_limit`, the count and the due time.
4. Planted faults: no due time written at the eighth failure (folderLimitEightThenThirtyMinutes fails); the stop given
   an expiry of 24 h (suspectedReplyStopsTheFolder fails).
