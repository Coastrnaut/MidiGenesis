# Quickstart: MG-567

```powershell
cmake --build --preset windows-msvc-release -j 6 --target test_fault_archive_portability
ctest --preset windows-msvc-release -R "test_fault_archive_portability|archive|portable_transcripts|history_portability|persistence_e2e" -j 6
```

Expected: pass; one MG-567 line (archive size, canonical size, 0 transcripts, forbidden bytes absent). See
[contract](contracts/portable-import-helper.md).
