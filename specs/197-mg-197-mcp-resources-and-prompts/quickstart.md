# Quickstart: MG-197 MCP resources and prompts

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "mcp|export"
```

Expected: `test_mcp_resources` (capabilities in both eras, resource content equals the library, summaries by opaque ids, injection
corpus stays inside data blocks, errors), `mcp.stdio_resources` (golden session), `mcp.stdio_legacy`/`mcp.stdio_modern` (refreshed
goldens), `core.mcp_standalone` (MG-197 step).

Manual: send `resources/list` then `resources/read` with `midigenesis://guide/mgl/v1`; `prompts/get` with
`compose_with_midigenesis` and a goal. See [contract](contracts/resources-prompts.md).
