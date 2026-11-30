# Quickstart: MG-296

Default (no projectM):
```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "visual|projectm|av_package"
```
Expect `core.visual_feed`, `cli.av_package`, `oracle.visual_feed_alignment` (0 mismatches), `test_projectm_loader`
and the existing `test_visual` / `oracle.visual_*` to pass.

Observed integration (opt-in, owner-installed projectM outside the repository):
```powershell
cmake --preset windows-msvc -DMIDIGENESIS_PROJECTM_LIBRARY=%LOCALAPPDATA%/MidiGenesis/third_party/projectm/4.1.8/install/bin/projectM-4.dll `
  -DMIDIGENESIS_PROJECTM_PRESETS=%LOCALAPPDATA%/MidiGenesis/third_party/projectm/4.1.8/src/libprojectM-4.1.8/presets/tests
ctest --preset windows-msvc-release -L real-projectm
```
Expect `render ok frames=240 ...` and a report with library hash, version, timings and frame checksums.
See [contracts/visual-feed-and-host.md](contracts/visual-feed-and-host.md) and [data-model.md](data-model.md).
