# Quickstart: MG-387 History search

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "history_search|test_workspace_versions|test_studio_history_search|governance\."
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -j 16 -R history_search
```

Expected: `workspace_history_search_check: OK` - planted agent, provider, time-edge, instrument, section and decision
cases match exactly; 200 seeded histories x 20 queries equal the scan oracle in content and order; paging neither repeats
nor skips; incremental extension equals a rebuild; nothing is written. `test_workspace_versions`
historySearchSurvivesReopen and `test_studio_history_search` pass. Contract: [contracts/history-search.md](contracts/history-search.md).
