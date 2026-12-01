# Contract: MCP song-workspace tools

```cpp
namespace mg::mcp {
void registerSongWorkspaceTools(ToolRegistry& r);   // not part of builtinRegistry()
struct ServerOptions { /* ... */ ws::WorkspaceService* songWorkspace = nullptr; };   // host binds
struct ToolContext   { /* ... */ ws::WorkspaceService* songWorkspace = nullptr; };   // set by the server
}
```

| Tool | Capability | Side effect | Arguments | Result / refusals |
|---|---|---|---|---|
| `song.info` | score.read | read only | none | workspace (command `workspace.info`), branches (`branch.list`), read_only |
| `song.read` | score.read | read only | branch?, include_score? | branch, revision, revision_token, plan_state, summary, score? (canonical JSON text) |
| `song.history` | score.read | read only | branch?, limit 1..200 | history (command `history.list`) |
| `song.propose` | candidate.write | candidate write | base_revision, score (canonical JSON text, 2..1 MiB), reason? | candidate_revision/hash/branch; refusals: `mcp.permission.denied` (no grant), `ws.service.read_only`, `ws.service.stale`, `ws.service.locked`, `ws.envelope.*`, schema errors |

All tools: unbound server -> `mcp.song.unavailable`; caller = `ws::hostActor(Host::Mcp)` (agent "assistant"); audit
records each call without arguments; no tool approves, restores, merges, changes locks or writes main. The person
approves a candidate with `StudioDocument::acceptStoredCandidate` (base token, locks, hash).
