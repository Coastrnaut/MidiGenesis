# Quickstart: MG-559 Crash after dispatch

```powershell
cmake --build --preset windows-msvc-release -j 16 --target test_crash_after_dispatch fault_dispatch_child
ctest --preset windows-msvc-release -R "^test_crash_after_dispatch$" --output-on-failure
```

Expected: `inCall`, `responseBeforeReceipt`, `receiptInTransaction`, `abandonKeepsChargeAndRetryIsExplicit` and
`sensitivity` pass; one `MG-559 point=...` line per point. Process-kill simulation only; scripted providers only.
