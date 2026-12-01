# Quickstart: MG-545 Interaction latency

1. `ctest --preset windows-msvc-release -R "^perf\.interaction_latency"`.
2. Native: `build/windows-msvc/Release/interaction_latency_bench.exe --out latency.json`, then
   `python -I scripts/interaction_latency_check.py latency.json --record`.
3. Read 15 rows; notes100k click/preview/commit carry the 100 ms label.
