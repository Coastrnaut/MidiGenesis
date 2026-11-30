# Quickstart: MG-219 Critique iteration

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "orch|test_orch_iteration"
cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R "orch|core"
```

Expected: `test_orch_iteration` passes (bounds, stagnation, acceptance rule re-measured independently, rollback
proposals reproduce recorded revisions, provider call budget, cancellation, locks, errors); the standalone check prints
`orchestration_check: OK`. Contract: [contracts/iteration-api.md](contracts/iteration-api.md).
