# Quickstart: MG-220 Context compression

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "orch|test_orch_context"
cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R "orch|core"
```

Expected results:

- `test_orch_context` passes. It covers:
  - budgets on a 1200-second composition;
  - lock and reference ids kept exactly;
  - role-needed classes kept, checked against independent oracles;
  - exact retrieval;
  - minimization and redaction;
  - error paths.
- The standalone check prints `orchestration_check: OK`.

Contract: [contracts/context-api.md](contracts/context-api.md).
