# Quickstart: MG-546 Database scale

1. `ctest --preset windows-msvc-release -R "workspace_scale|workspace_schema|test_workspace_sqlite"`.
2. Native: `build/windows-msvc/Release/workspace_scale_bench.exe --out scale.json`, then
   `python -I scripts/workspace_scale_check.py scale.json --record`.
3. Read lookup p95 at 1,000 vs 5,000 versions, WAL samples, plans (all indexed), memory ratio and pruning check.
