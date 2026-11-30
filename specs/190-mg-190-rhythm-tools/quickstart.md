# Quickstart: MG-190

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "mcp|rhythm"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "mcp|core"
```

Expected: `test_mcp_rhythm` passes (passage oracle across tools/seeds/meters, accent and groove preservation, polyrhythm and fill
layout, apply candidate with unchanged meters/sections/bars and refusals); `core.mcp_standalone` prints `MG-190 rhythm: ...`.

Manual: `rhythm.drums {"seed":1,"style":"rock","meter":{"numerator":3,"denominator":4},"start_bar":2,"bars":2}` → notes within
ticks 1440..4320, `passage.bars` 2, meter 3/4. See [contracts/rhythm-tools.md](contracts/rhythm-tools.md).
