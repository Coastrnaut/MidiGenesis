# Quickstart: MG-518 Playback cache

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "render_cache|transport|meter|track_mixer|test_studio|composer_workbench|instrument"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -j 16 -R "render_cache|meters"
```

Expected:
- `test_render_cache`: every change kind misses. Eviction follows LRU, the byte bound always holds, and oversized entries are refused. A failed render is not cached, and the 4-thread stress test finishes with consistent stats.
- `test_transport_cache`: claiming the song, then a candidate, then the song again does no second render and gives identical PCM. An edit or a backend change misses.
- Existing tests: an edit still re-renders (`test_studio`, `test_track_mixer`).
