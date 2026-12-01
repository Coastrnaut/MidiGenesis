# Quickstart: MG-369 Autonomous mode

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "autonomous" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "autonomous" -j 16
```

Expected: start gate, call/time/cost limits (refusal recorded once, persisted), policies, lock hold, promotion by the
person only; `core.autonomous_mode` prints `autonomous_mode_check: OK`. See [contracts/autonomous-mode.md](contracts/autonomous-mode.md).
