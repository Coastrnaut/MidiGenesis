# Quickstart: MG-193

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "mcp|evolution"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "mcp|core"
```

Expected: `test_mcp_evolution` passes (budget caps, lineage, deterministic replay, locks, ranking and previews equal the
library); `core.mcp_standalone` prints `MG-193 evolution: ...`.

Manual: open a project, `evolve.search` with one gene (LEAD, section B, strategies contour_arch and contour_wave), one objective,
`max_evaluations` 8, `seed` 1 → at most 8 individuals with lineage, one stored candidate and its transaction; repeating the call in
a fresh session gives the same revision. See [contracts/evolution-tools.md](contracts/evolution-tools.md).
