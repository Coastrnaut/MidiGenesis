# Quickstart: MG-595 AI activity view

```powershell
cmake --build --preset windows-msvc-release -j 6
ctest --preset windows-msvc-release -R "core.ai_activity|test_ai_activity_view" -j 6
cmake --build --preset windows-msvc-core-release -j 6
ctest --preset windows-msvc-core-release -R core.ai_activity -j 6
```

Expected: `ai_activity_check: OK`; the GUI test opens the view from the status-bar button in one step and every row kind
emits its link. Manual (owner, optional): open a song workspace, start a song session, watch the status-bar button.
