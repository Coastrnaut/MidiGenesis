# Quickstart: album metrics (MG-630)

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "^(core\.album|core\.album_metrics|workspace\.album_cli)$"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R "core\.album"
```

Expected: `album_metrics_check: OK`; BEACON recurring in 3 tracks, TIDE in 4; plan-energy and tempo curves equal the
oracle in [research.md](research.md).

Manual: `midigenesis_ws album metrics <workspace> --json` after `album set`/`add-track` (see the MG-629 quickstart).
