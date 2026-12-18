# Quickstart: MG-3520

1. Re-measure: for each of windows-ci, linux-ci, macos-ci, list recent completed runs with `gh run list --workflow <wf>`
   and read the `core.redaction_long_input ... Passed N sec` line from `gh run view <id> --log`; compare the longest with
   the limit in tests/orchestration/CMakeLists.txt (need limit >= 2 x longest).
2. Locally: `ctest --preset agent-ninja-release -R "^core\.redaction_long_input$" --timeout 900` passes; its stderr shows
   each case's start time and the total.
