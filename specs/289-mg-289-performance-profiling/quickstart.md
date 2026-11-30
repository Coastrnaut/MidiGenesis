# Quickstart: MG-289

```powershell
cmake --build --preset windows-msvc-release --target profile_tool
$t = "build\windows-msvc\tests\Release\profile_tool.exe"
& $t selftest                                   # statistics and budget logic
& $t profile . --workload compose_reference     # one measured workload, JSON
& $t check . --tier ceiling                     # what the default gate runs
& $t check . --tier tight                       # opt-in tight budgets (Release only)
# new baseline (never overwrites): pass the revision and describe concurrent load
& $t baseline . --out docs\benchmarks\perf-baseline-v2.json --revision (git rev-parse HEAD) --load-note "idle machine"
# opt-in CTest tier
cmake --preset windows-msvc -DMIDIGENESIS_PERF_BUDGETS=ON
ctest --preset windows-msvc-release -L perf
```

See [contracts/profile-tool.md](contracts/profile-tool.md) and `docs/performance.md`.
