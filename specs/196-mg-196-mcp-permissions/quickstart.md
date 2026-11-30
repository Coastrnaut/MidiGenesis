# Quickstart: MG-196 MCP permissions

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "mcp|export"
```

Expected: `test_mcp_permissions` (denials by class, grants, session narrowing, audit without arguments, forbidden names),
`mcp.stdio_bad_grant` and `mcp.stdio_grant_project_mutate` (exit 2), `core.mcp_standalone` (MG-196 step), goldens.

Manual: `midigenesis_mcp --root <dir>` lets an assistant read and open sessions; `candidate.create` returns
`mcp.permission.denied`; restart with `--grant candidate.write` to allow candidates; `permissions.status` shows grants and the
audit. See [contract](contracts/permissions.md).
