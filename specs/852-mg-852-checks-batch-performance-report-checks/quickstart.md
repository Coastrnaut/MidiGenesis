# Quickstart: validate MG-852

```bash
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release --target mg_repo_check -j 8
B=build/windows-msvc/Release/mg_repo_check.exe
$B perf-baseline .autonomy/evidence/MG-542/baseline-run1.json .autonomy/evidence/MG-542/baseline-run2.json --baseline
#   perf_baseline_check: OK n=2
$B performance-gate check .autonomy/evidence/MG-551/run-20261201T175404Z/gate.json
#   performance_gate: OK metrics=60 regressions=...
$B frame-budget --selftest tests/fixtures/perf          # frame_budget_check: selftest OK cases=10
$B frame-budget tests/fixtures/perf/frame_budget_bad_label.json --record; echo $?   # ERROR lines, 1
$B performance-gate --self-test                           # planted over-budget cases refused
ctest --preset windows-msvc-release -R "^(perf\.(studio_baseline|performance_gate)_(checker|record)|governance\.r6_repo_check_batch_parity)$"
git ls-files scripts | grep -E "frame_budget_check|interaction_latency_check|memory_budget_check|perf_baseline_check|performance_gate.py|startup_resume_check|workspace_scale_check"   # nothing
```

Parity evidence: `.autonomy/evidence/MG-852/parity.md`; record `tests/repo_check/parity/r6-276.json`.
