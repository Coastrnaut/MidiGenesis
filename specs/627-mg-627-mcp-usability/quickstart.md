# Quickstart: validating MG-627

Prerequisites: configured slot (`cmake --preset windows-msvc`, `cmake --preset windows-msvc-core`).

1. Build: `cmake --build --preset windows-msvc-release -j 16`; `cmake --build --preset windows-msvc-core-release -j 16`.
2. Contract + journey check: `ctest --preset windows-msvc-core-release -R core.mcp_usability_standalone -V`.
   Expected: `mcp_usability_check: OK` and a journey line naming the song, metric, before/after fit, call count (≤ 8)
   and gate result.
3. Regressions: `ctest --preset windows-msvc-core-release -R "mcp|candidate|workspace"` and
   `ctest --preset windows-msvc-release -R "mcp|role"` all pass.
4. Goldens: `mcp.stdio_legacy`/`mcp.stdio_modern` pass with regenerated fixtures; only the `tools/list` line differs
   from main. Catalog: `midigenesis_mcp --print-catalog` equals `docs/mcp/tool-catalog.md`.
See [contracts/mcp-usability.md](contracts/mcp-usability.md) for the field contracts.
