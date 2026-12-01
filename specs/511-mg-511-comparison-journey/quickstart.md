# Quickstart: MG-511

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "comparison_journey|candidate_" -j 16
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R comparison_journey
```

Expected: `test_comparison_journey_sqlite` passes (real SQLite file, close/reopen, read-only reopen) and
`comparison_journey_check: OK`. Divergences: docs/round3/comparison-journey.md.
