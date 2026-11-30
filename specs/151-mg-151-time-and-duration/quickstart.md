# Quickstart: validate MG-151

```powershell
cmake --preset windows-msvc; cmake --build --preset windows-msvc-debug -j 24
ctest --preset windows-msvc-debug -R "test_mgl_time|core.mgl_standalone" --output-on-failure
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 24
ctest --preset windows-msvc-core-debug -R core.mgl_standalone
```

Expected: conversion tables match; ≥100k ticks roundtrip; grid positions roundtrip; score time map
bar starts agree with the timeline; composition JSON and MIDI roundtrips keep tempo/meter maps and
note ticks; every `time/cases.json` entry reports its `code@path`. See [contracts/timeline.md](contracts/timeline.md).
