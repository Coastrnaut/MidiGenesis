# Quickstart: MG-367 Guided mode

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "guided" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "guided" -j 16
```

Expected:

- `unit.guided_mode`: plan gate refuses starts before approval; agent/system decisions refused; three candidates give
  exactly one new target version (approve), failed (reject) and queued (revise) tasks, three decisions.
- `workspace_qt.guided_sqlite`: decisions and plan approval identical after close and reopen.
- `core.guided_mode`: prints `guided_mode_check: OK` in the core-only build.

Contract: [contracts/guided-mode.md](contracts/guided-mode.md). Data: [data-model.md](data-model.md).
