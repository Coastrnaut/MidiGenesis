# Quickstart: MG-343 Periodic checkpoint

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "workspace_checkpoint|studio_checkpoint|studio_autosave|mgl_workspace|session_workspace|mgl_editor|composer_session|workspace_plan_bridge" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "workspace_checkpoint|workspace_autosave"
```

Expected: `workspace_checkpoint_check: OK` (clean: 0 writes; dirty: write at exactly 10 s; 60 s typing: 6; failure sticky
and paid work paused; reserved keys refused; versions only from the autosave); `test_studio_checkpoint` passes on a real
temporary workspace.
