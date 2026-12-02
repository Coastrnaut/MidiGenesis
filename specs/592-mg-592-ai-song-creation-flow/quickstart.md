# Quickstart: MG-592

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 6
$env:QT_QPA_PLATFORM='offscreen'
ctest --preset windows-msvc-release -R "^(core\.ai_song_flow|test_ai_song_flow|test_composer_accessibility|core\.composer_access|test_dock_consolidation|test_composer_journey)$"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-release -j 6
ctest --preset windows-msvc-core-release -R "^core\.ai_song_flow$"
```

Expected: the journey test prints its step list with "mock provider (not a real model)" and 0 network requests; see [contract](contracts/ai-song-flow.md).
