# Quickstart: MG-202 Composition state

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug --target test_orch_state orchestration_core_check
ctest --preset windows-msvc-debug -R "test_orch_state|core.orchestration_standalone"
```

Expected: `test_orch_state` passes (concurrent readers see identical snapshots; stale approvals refused; locked
material refused on every path; nothing changes without approval; history and revert). The Qt-free check prints
`orchestration_check: OK` and also runs in the core-only preset (`windows-msvc-core`).

Fixture: `tests/fixtures/orchestration/state_project.mgl` (original material). Contract: [contracts/state-api.md](contracts/state-api.md).
