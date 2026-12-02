# Quickstart: MG-554

```powershell
cmake --build --preset windows-msvc-release -j 6 --target task_success_harness
$env:QT_QPA_PLATFORM="offscreen"
build/windows-msvc/Release/task_success_harness.exe --plan tests/fixtures/mgl/workbench/plan.mgl --journeys professional --runs 3 --out professional.json
python -I scripts/task_success_check.py professional.json --record --require professional --require-acceptance "professional:shared_revision=met;professional:no_inactive_track_change=met"
ctest --preset windows-msvc-release -R "^usability\." -j 6
```

See [contracts/professional-journey.md](contracts/professional-journey.md). Scripted automation; not a usability result.
