# Quickstart: MG-557

```powershell
cmake --build --preset windows-msvc-release -j 6 --target task_success_harness
$env:QT_QPA_PLATFORM="offscreen"
build/windows-msvc/Release/task_success_harness.exe --plan tests/fixtures/mgl/workbench/plan.mgl --journeys autonomous --runs 3 --out autonomous.json
python -I scripts/task_success_check.py autonomous.json --record --require autonomous --require-acceptance "autonomous:no_main_overwrite=met;autonomous:no_unapproved_provider_calls=met"
```

Agent steps are a scripted MOCK and nothing is sent; scripted automation of the UI; not a usability result.
