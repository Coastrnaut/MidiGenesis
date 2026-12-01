# Quickstart: MG-529

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_accessible_naming|test_track_naming|test_studio|ux\." -j 16
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
```

Expected: everything passes, and the naming test log prints the number of controls scanned with 0 defects. `docs/round3/ux/inventory.md` shows "controls without actionable name: 0".

Optional owner check, which is not automated evidence: run Narrator on the studio and listen to a track row and a status label (MG-540).
