# Quickstart: MG-189

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "mcp|melody"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R mcp
```

Expected: `test_mcp_melody` passes (exact spans and registers across tools/seeds/meters, determinism, constrained and counterpoint
rules, apply_motif candidate and refusals); `core.mcp_standalone` prints `MG-189 melody: ...`.

Manual: `melody.motif {"seed":5,"start_bar":3,"bars":1,"low":60,"high":72}` → notes inside bar 3 and C4..C5, plus `pitch_names`
and `rhythm` to pass to `melody.apply_motif`.
