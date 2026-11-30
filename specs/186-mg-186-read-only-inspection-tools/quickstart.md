# Quickstart: MG-186

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "mcp|inspection"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R mcp
```

Expected: `test_mcp_inspection` passes (summary/sections/chords/motifs equal the independently compiled score, notes pages
concatenate to the full track, >= 12 schema refusals, every result <= 256 KiB, revisions unchanged); `core.mcp_standalone` prints
`MG-186 inspection: ...`; `mcp.stdio_*` goldens match after the reviewed refresh.

Manual: start `midigenesis_mcp --root <folder>`, call `workspace.open_session`, `workspace.list_projects`,
`workspace.open_project`, then `score.summary` and `score.notes` with `limit` 5 and follow `next_offset`.
