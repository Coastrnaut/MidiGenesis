# Quickstart: MG-606

```powershell
cmake --build --preset windows-msvc-release --target task_success_harness -j 6
$env:QT_QPA_PLATFORM="offscreen"
build/windows-msvc/tests/Release/task_success_harness.exe --plan tests/fixtures/mgl/workbench/plan.mgl `
  --out $env:TEMP/r4.json --runs 1 --counts-only --journeys r4_start_offline,r4_tabs
python -I scripts/task_success_check.py $env:TEMP/r4.json --require r4_start_offline,r4_tabs
ctest --preset windows-msvc-release -R "usability\.(task_success_smoke|round4_journeys_record)|docs\.round4_scripted_journeys"
```

Expected: every journey `completed`, step error rate 0, counts stable; the record check prints
`task_success_check: OK journeys=8 runs=3`; the doc check prints `round4 scripted journeys: OK`.
