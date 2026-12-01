# Quickstart: MG-463 Cost and token view

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.cost_token_view|test_cost_token_panel"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.cost_token_view
```

Expected: `cost_token_view_check: OK` (every attempt row and cap equals the independent oracle over stored rows; unknown
costs print "unknown"; totals say "lower bound"; switch to a second provider accumulates; renewed period listed with the
old spending; no write); `test_cost_token_panel` passes (tables, labels, reopen identical, accessible names).
