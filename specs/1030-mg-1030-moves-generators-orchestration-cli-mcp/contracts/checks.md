# Contract: MG-1030

## Extended check (MG-1029 contract, unchanged except the scanned subsystems)

`tests/governance/r8/source_paths.cmake` scans references to `src/(analysis|ai|midi|export|generators|orchestration|cli|mcp)/`
with the same rules and output lines; the self-test adds one planted missing `src/cli/studio/x.cpp` (fail) case:
`source paths self-test: OK (5 cases)`.

## Unchanged

- Target names, link libraries and the configure-time architecture checks of `src/CMakeLists.txt`.
- CLI commands, exit codes, MCP tool names and schemas, MGL, project format (AC06).
- `tests/governance/r8/module_edges.cmake` and `module-edges.tsv` (no new edge).
