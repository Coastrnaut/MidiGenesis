# Quickstart: MG-561 Crash during approval

```powershell
cmake --build --preset windows-msvc-release -j 16 --target test_crash_during_approval fault_approval_child
ctest --preset windows-msvc-release -R "^test_crash_during_approval$" --output-on-failure
```

Expected: `everyStatementOfTheApproval` (one kill per statement and phase, 0 half-applied, 0 lost),
`acknowledgedApprovalIsKept` and `sensitivity` pass; the `MG-561 sweep` line reports the counts. Process-kill simulation
only; no provider.
