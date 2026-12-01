# Quickstart: MG-327 Document bridge

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release -R "workspace_document_bridge|test_document_workspace|test_studio|test_composer_session|test_composer_workbench|test_mgl_editor|workspace_access"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug
ctest --test-dir build/windows-msvc-core -C Debug -R workspace_document_bridge
```

Expected: `workspace_document_bridge_check: OK` (shared stale/lock table, undo/redo, refresh, noop, read-only); Qt test
passes (reopen reproduces the score, composer approval after a manual edit refused as stale); legacy GUI tests pass.

Manual (optional): `midigenesis_studio --workspace <empty dir>` creates a workspace; each edit adds a version.
