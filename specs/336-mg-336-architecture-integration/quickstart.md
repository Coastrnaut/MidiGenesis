# Quickstart: MG-336 Architecture integration

```powershell
python -I scripts/arch_check.py
python -I scripts/edit_paths_check.py
ctest --preset windows-msvc-release -R "^governance\.(architecture|edit_paths|round3_migration|baseline_integrity)" -j 16
ctest --preset windows-msvc-release -j 16          # full Release suite (core, studio offscreen, CLI, MCP, governance)
ctest --preset windows-msvc-core-debug -j 16       # full Qt-free core suite
```

Expected: architecture and edit-path checks report OK; negatives fail as intended; migration audit OK; both suites
pass (or failures recorded with cause).
