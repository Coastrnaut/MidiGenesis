# Quickstart: MG-329 Workbench bridge

```powershell
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release -R "workspace_workbench_bridge|test_workbench_workspace|test_composer_workbench|workspace_"
cmake --build --preset windows-msvc-core-debug
ctest --test-dir build/windows-msvc-core -C Debug -R workspace_workbench_bridge
```

Expected: `workspace_workbench_bridge_check: OK` (persisted candidate per preview, accepted head hash equals preview
hash, stale and tampered previews refused, agent cannot commit to main, read-only preview not saved and approval
refused); `test_workbench_workspace` passes; legacy workbench tests unchanged.
