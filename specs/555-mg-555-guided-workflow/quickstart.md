# Quickstart: MG-555

```powershell
cmake --build --preset windows-msvc-release -j 6 --target task_success_harness
$env:QT_QPA_PLATFORM="offscreen"
build/windows-msvc/Release/task_success_harness.exe --plan tests/fixtures/mgl/workbench/plan.mgl --journeys guided --runs 3 --out guided.json
python -I scripts/task_success_check.py guided.json --record --require guided --require-acceptance "guided:main_only_when_authorized=met;guided:decisions_saved=met"
```

Agent steps are a scripted MOCK; scripted automation of the UI; not a usability result.
