# Quickstart: MG-544 Frame budget

1. `ctest --preset windows-msvc-release -R "^perf\.frame_budget"` (checker fixtures, offscreen smoke, recorded report).
2. Native run (windows platform): `build/windows-msvc/Release/frame_budget_bench.exe --out frame-budget.json`, then
   `python -I scripts/frame_budget_check.py frame-budget.json --record`.
3. Read the 18 rows: p50/p95/max per run, median p95, spread and met/missed for 16.7 ms and 33 ms.
