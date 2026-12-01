# Quickstart: MG-368 Collaborative mode

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "collaborative" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "collaborative" -j 16
```

Expected: `test_collaborative_mode` (milestone gate, auto-staging, holds, milestone decisions, merge), the SQLite reopen
test and `core.collaborative_mode` (`collaborative_mode_check: OK`) pass; main's token is unchanged until `promote`.
See [contracts/collaborative-mode.md](contracts/collaborative-mode.md) and [data-model.md](data-model.md).
