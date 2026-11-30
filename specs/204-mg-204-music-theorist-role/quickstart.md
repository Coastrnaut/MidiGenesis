# Quickstart: MG-204 Music theorist role

```powershell
cmake --build --preset windows-msvc-debug --target test_orch_theorist orchestration_core_check
ctest --preset windows-msvc-debug -R "test_orch_theorist|core.orchestration_standalone"
```

Expected on `tests/fixtures/orchestration/theorist_project.mgl`:

- V7/vi at bar 2 and the borrowed iv at bar 4 are explained exceptions.
- Bar 6 is a retrogression and bar 7 is a non-diatonic bII; both carry suggestions.
- Bar 14 misses the section B cadence goal and the tonal target.
- Every finding is linked to its chord's bar and symbol.
- The approved proposal reduces warnings while keeping the exceptions, and locked chords are never proposed.

Contract: [contracts/theorist-api.md](contracts/theorist-api.md).
