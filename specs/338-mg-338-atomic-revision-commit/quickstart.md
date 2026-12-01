# Quickstart: MG-338 Atomic revision commit

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "workspace_atomic|workspace_fault_oracle|workspace_(service|sqlite|durability|writer)"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R workspace
```

Expected: `core.workspace_atomic_standalone` prints `workspace_atomic_check: OK`; `test_workspace_atomic` passes;
`governance.workspace_fault_oracle` prints `workspace_fault_oracle: OK (N statements, 2N faults ...)` where every
faulted file is the before state except the after-phase fault at COMMIT (after state, reported as failure).
See [contracts/atomic-commit.md](contracts/atomic-commit.md).
