# Quickstart: MG-556

```powershell
cmake --build --preset windows-msvc-release -j 6 --target task_success_harness
$env:QT_QPA_PLATFORM="offscreen"
build/windows-msvc/Release/task_success_harness.exe --plan tests/fixtures/mgl/workbench/plan.mgl --journeys collaborative --runs 3 --out collaborative.json
python -I scripts/task_success_check.py collaborative.json --record --require collaborative --require-acceptance "collaborative:draft_persists=met;collaborative:main_protected=met"
```

Agent steps are a scripted MOCK; scripted automation of the UI; not a usability result.
