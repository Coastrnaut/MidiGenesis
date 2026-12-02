# Quickstart: MG-552

```powershell
cmake --build --preset windows-msvc-release -j 16 --target task_success_harness
ctest --preset windows-msvc-release -R "^usability\.task_success" -j 16
$env:QT_QPA_PLATFORM="offscreen"
build/windows-msvc/tests/Release/task_success_harness.exe --plan tests/fixtures/mgl/workbench/plan.mgl --runs 3 --out task-success.json
python -I scripts/task_success_check.py task-success.json --record
```

Expected: six journeys `completed` or `completed_with_gaps`, stable counts, checker OK. The numbers describe the UI
under scripted input only (see [contracts/task-success-report.md](contracts/task-success-report.md)).
