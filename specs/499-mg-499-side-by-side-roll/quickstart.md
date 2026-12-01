# Quickstart: MG-499 Side-by-side roll

```powershell
cmake --build --preset windows-msvc-release -j 16 --target compare_sync_check test_side_by_side_panel
ctest --preset windows-msvc-release -R "core.compare_sync|test_side_by_side_panel" -j 16
cmake --build --preset windows-msvc-core-release -j 16 --target compare_sync_check
ctest --preset windows-msvc-core-release -R core.compare_sync
```

Expected: `compare_sync_check: OK` and the panel test passing offscreen (navigation and selection synchronized, every
edit refused, nothing written, promotion only after confirmation). See [contract](contracts/side-by-side.md).
