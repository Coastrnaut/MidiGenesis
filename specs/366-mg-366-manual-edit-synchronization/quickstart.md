# Quickstart: MG-366 validation

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "test_edit_sync|core.edit_sync"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.edit_sync
```

Expected: stale approvals and stale agent commits refused with the accepted version unchanged; disjoint candidates
rebased and approvable keeping the manual edit; conflicts staged; undo and branch switch re-evaluate; repeats add nothing.
