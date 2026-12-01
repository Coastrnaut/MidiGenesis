# Quickstart: MG-363 validation

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "test_candidate_store|core.candidate_store"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.candidate_store
```

Expected: stored candidates list and load after reopen with transcripts disabled; approval hash equals the candidate
hash; stale approval refused; corruption detected; main unchanged by storing. Mock labels only; nothing is sent.
