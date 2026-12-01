# Quickstart: MG-532

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "noncolor_cues|timeline_view|core.timeline"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core.noncolor_cues|core.timeline"
```

Expected: 0 audit defects; every pair of states per surface distinguishable in 5 simulated views in 3 themes; the planted pair fails. Not a study with people who have colour-vision deficiencies.
