# Quickstart: MG-379 Persistent undo

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "persistent_undo|document_bridge|test_workspace_versions|test_document_workspace|workspace_"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -j 16 -R "persistent_undo|document_bridge"
```

Expected: `workspace_persistent_undo_check: OK` (oracle sequence, restart equality, refusals);
`test_workspace_versions` undoAfterReopen passes on a real SQLite file; the studio test reopens a workspace document and
undoes the last edit. Contract: [contracts/persistent-undo.md](contracts/persistent-undo.md).
