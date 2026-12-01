# Quickstart: MG-560 Crash after candidate commit

```powershell
cmake --build --preset windows-msvc-release -j 16 --target test_crash_after_candidate fault_dispatch_child fault_candidate_child
ctest --preset windows-msvc-release -R "^test_crash_after_candidate$" --output-on-failure
```

Expected: `receiptCommitted`, `receiptReturned`, `roleCandidateEveryCommit`, `roleCandidateReturned`, `sensitivity` pass;
`MG-560 ...` lines report proposals, attempts and the role-candidate sweep. Process-kill simulation only; scripted results.
