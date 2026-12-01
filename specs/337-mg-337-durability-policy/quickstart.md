# Quickstart: MG-337 Durability policy

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "workspace_durability|workspace_sqlite|workspace_writer"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R workspace_durability
```

Expected:
- `core.workspace_durability_standalone` prints `workspace_durability_check: OK` (policy matrix, UNC detection,
  payload, tracker transitions, queue integration with an injected commit failure on the memory store).
- `test_workspace_durability` passes: recorded event equals effective modes; `:memory:` refused with
  `ws.store.durability`; simulated WAL refusal refused without fallback and opened as `fallback` (journal `delete`,
  synchronous 2) with it; hook at COMMIT sees the tracker "saving"; fault at COMMIT leaves "failed" and a second
  connection sees no change.
- `governance.workspace_sqlite_oracle` prints OK and checks that the durability event matches Python's pragma reads.
