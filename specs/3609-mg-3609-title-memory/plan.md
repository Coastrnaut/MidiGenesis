# MG-3609 plan

One Qt-free unit in mg_core (`include/midigenesis/workspace/title_memory.h`, `src/workspace/title_memory.cpp`). The
journal is the authority: each write takes one process lock per root, replays the journal, validates the new event
against the replayed state with the same `apply` used on replay, appends it durably (MG-1079 `appendDurable`) and then
rewrites `index.json` with the MG-1025 atomic writer. The index is a pure function of the journal, so a crash between
the append and the index write is repaired by `memory rebuild`. A torn last line is closed by the next append and
skipped on replay.

The 9A decision is a pure function `check(state, request)`. The title is found by the parent digests; questions compare
by a normalised key; a closed question repeats when the request's parent equals the route's parent or is a private step
below it. No-gain closures since the last gain in the current epoch give primary, follow-up or rotate. A declared input
digest new for that question opens the next epoch. 10A lives in `apply`: O cannot take step digests, a step cannot be O
or carry the status original, O changes only with a supersede reason.

The CLI (`src/cli/memory_cli.cpp`) and the MCP tool (`src/mcp/tools/memory_tools.cpp`, root from the server's
`--memory-root` or MG_ROOT through `ToolContext::memoryRoot`) call the same core. Import reads steps.tsv and
revoked.tsv (Python csv quoting) and hashes the store files, never writing Music's folder. Checks:
`workspace.title_memory` (acceptance a-f and the MCP tool) and `cli.memory` (end to end).
