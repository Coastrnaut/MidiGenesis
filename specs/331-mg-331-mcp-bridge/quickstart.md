# Quickstart: MG-331 MCP bridge

```powershell
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release -R "mcp_song_workspace|mcp|workspace_access"
cmake --build --preset windows-msvc-core-debug
ctest --test-dir build/windows-msvc-core -C Debug -R "mcp_song_workspace|mcp"
```

Expected: `mcp_song_workspace_check: OK` (reads with default grants; propose denied without candidate.write and
allowed with it; forbidden identity/path/SQL/branch arguments, stale, locked, invalid and read-only refused with nothing
written; person approves with hash equality; second approval stale; unbound server refuses); existing MCP tests and
the architecture check unchanged.
