# Quickstart: MG-475 Agent result summaries

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.result_summaries|test_result_summary_panel" -j 16
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R core.result_summaries
```

Expected: `result_summaries_check: OK`. See [contracts/result-summaries.md](contracts/result-summaries.md).
