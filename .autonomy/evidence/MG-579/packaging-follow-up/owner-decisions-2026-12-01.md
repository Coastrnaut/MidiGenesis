# Owner decisions 2026-12-01 (packaging follow-up)

Both decisions were given by the owner in chat on 2026-12-01 and relayed to the packaging follow-up agent.

| Decision | Owner's words | Applied as |
|---|---|---|
| OD-3 Qt third-party attribution completeness (claim DC-15) | "Generate full page" | Generate a complete Qt third-party attribution file from the deployed release tree: every Qt module and plugin actually shipped, including the optional Qt OpenGL / OpenGLWidgets modules that MG-429 links; verify it with a test; OD-3 is resolved by this decision. |
| Package contents | "Add both tools, keep DLLs" | Install `midigenesis_ws` (workspace CLI) and `midigenesis_mcp` (MCP stdio server) in the Windows package with their Qt dependencies, keep the app-local VC++ runtime DLLs (OD-2), update the license and distributable lists. |

Unchanged: OD-4 (2026-11-30, hold). The release stays on hold: no tag, no release, no publication. OD-1, OD-2 and
OD-5 are unchanged.
