# Quickstart: MG-339 Durable proposal receipt

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "workspace"
cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R workspace
```

Expected: `workspace_receipt_check: OK`; `test_workspace_crash` passes (kill after commit restores the exact candidate
hash; kill before commit leaves no candidate and recovery marks the attempt uncertain, idempotently).
See [contracts/request-journal.md](contracts/request-journal.md).
