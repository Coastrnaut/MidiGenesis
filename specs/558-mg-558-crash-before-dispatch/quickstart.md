# Quickstart: MG-558 Crash before dispatch

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16 --target test_crash_before_dispatch fault_dispatch_child
ctest --preset windows-msvc-release -R "^test_crash_before_dispatch$" --output-on-failure
```

Expected: every slot passes - `afterIntent`, `afterDispatchMark`, `inPipelineBeforeTransport` (kill, reopen in the studio,
classification, budget, zero attempts), the explicit Send/Retry slots (exactly one attempt) and `sensitivity` (four
defects reported). The test prints one `MG-558 point=... attempts_before=... attempts_after_reopen=...` line per point.

Limits: process-kill simulation only; no power cut (MG-351 owner step); scripted providers only.
