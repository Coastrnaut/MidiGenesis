# Contract: role tool draft binding (MG-1955)

`buildRoleClientTools(registry, role, song, run, scope, binding = {})`

| Binding | Core song tools read | song.read / song.history read | Read note | Guard watches | Main-only tools (song-bound, song.propose) |
|---------|----------------------|-------------------------------|-----------|---------------|------------------|
| none / "main" | main head | main (unchanged input) | none | main (`mcp.roletools.main_changed`) | offered |
| draft "d" | head of d | branch d (set by the bridge) | `read_from` {branch d, revision} | d (`mcp.roletools.draft_changed`) | not offered |
| missing branch | - | - | - | - | build refused: `mcp.roletools.branch`, 0 tools |

Tool classes unchanged: read, analyse, propose; at most 20 per role. No CLI command, MCP tool or schema literal added.
