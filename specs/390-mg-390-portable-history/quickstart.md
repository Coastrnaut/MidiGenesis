# Quickstart: MG-390 Portable history

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "history_manifest|test_history_portability|test_workspace_backup|test_workspace_restore|test_workspace_archive|^docs\.|^governance\."
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -j 16 -R history_manifest
```

Expected: `workspace_history_manifest_check: OK`; `test_history_portability` shows the imported history equal to the
source's, every version decoding with the same content identity, the planted key-shaped string nowhere, an altered
manifest refused and an older manifest still verifying. Existing backup, restore and archive suites stay green.
Contract: [contracts/history-manifest.md](contracts/history-manifest.md).
