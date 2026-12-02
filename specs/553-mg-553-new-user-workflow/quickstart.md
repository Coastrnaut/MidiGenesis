# Quickstart: MG-553

```powershell
cmake --build --preset windows-msvc-release -j 16 --target task_success_harness
ctest --preset windows-msvc-release -R "^usability\." -j 4
$env:QT_QPA_PLATFORM="offscreen"
build/windows-msvc/Release/task_success_harness.exe --plan tests/fixtures/mgl/workbench/plan.mgl --journeys new_user,new_user_workspace --runs 3 --out new-user.json
python -I scripts/task_success_check.py new-user.json --record --require new_user,new_user_workspace
```

Expected: `new_user` completed with the MG-448 gap (workspace_before_compose = gap, no_credentials = met);
`new_user_workspace` completed (both met). Scripted automation of the UI; not a usability result.
