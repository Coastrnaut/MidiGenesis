# Quickstart: MG-542 Performance baseline

Prerequisites: Release build (`cmake --build --preset windows-msvc-release -j 16`), Qt bin on PATH.

1. Smoke: `ctest --preset windows-msvc-release -R "^perf\.studio_baseline"` - tool runs every journey with 1 warm-up and
   3 repetitions and the checker accepts the report; the checker rejects the negative fixtures.
2. Baseline: `build/windows-msvc/Release/studio_baseline.exe baseline --out run1.json --revision <sha>` twice (run1,
   run2), then `python -I scripts/perf_baseline_check.py run1.json run2.json --baseline`.
3. Expected: six journeys each with p50 <= p95 <= max, peak memory, identical output hash across repetitions;
   metadata lists CPU, memory, OS, compiler, Qt, Release, platform, revision, UTC time and load; a loaded host is
   labelled.
