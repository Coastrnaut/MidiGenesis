# Quickstart: MG-454 Approval inbox

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.approval_inbox|test_approval_inbox_panel"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.approval_inbox
```

Expected: `approval_inbox_check: OK`. See [contracts/approval-inbox.md](contracts/approval-inbox.md).
