# Quickstart: MG-328 MGL bridge

```powershell
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release -R "workspace_plan_bridge|workspace_document_bridge|test_mgl_workspace|test_mgl_editor|test_composer_workbench|test_document_workspace"
cmake --build --preset windows-msvc-core-debug
ctest --test-dir build/windows-msvc-core -C Debug -R workspace_plan_bridge
```

Expected: `workspace_plan_bridge_check: OK` (detach + mirror removal, lock-only stays attached, no plan-driven path
changes a detached score, compile appends a version and undo restores the hand-edited one, drafts round-trip and limits);
`test_mgl_workspace` passes; legacy editor and workbench tests unchanged.
