# Quickstart: MG-282

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "staged_campaign|campaign|evol"
```

Expected: `test_staged_campaign` passes: stage-limited and cancelled campaigns resumed to completion equal the uninterrupted baseline (lineage, records, MIDI hashes, finalists.json); tampering refused with typed errors; MG-129 `test_campaign` unchanged and passing.
