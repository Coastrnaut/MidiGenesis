# Research: MG-186 Read-only inspection tools

## D1 Tool surface and capabilities
- **Decision**: seven tools; score tools carry `score.read` + `workspace.session`, catalog tools `catalog.read`; all `read_only`.
- **Rationale**: the closed capability set (MG-183) already contains these; read-only tools may not carry `candidate.write`.
- **Alternatives**: one generic `score.query` tool with a `view` enum (rejected: one output schema per view is clearer for
  models and allows exact output validation).

## D2 Paging
- **Decision**: offset/limit paging with `next_offset` (`-1` at end) and `total`.
- **Rationale**: MCP list methods use opaque cursors (P6), but tool results are plain structured content; offsets over an
  immutable in-memory score are deterministic, stateless (P3) and easy to verify by concatenation. Scores do not change during
  inspection (candidates are separate objects), so offsets are stable.
- **Alternatives**: opaque cursors (rejected: needs server state or signing, no benefit for immutable data).

## D3 Bounded context
- **Decision**: page maxima (notes 500, others 200), text fields cut to 512 bytes, total result <= 256 KiB measured on the
  compact JSON; a final guard refuses (`mcp.inspect.too_large`) any result above the bound instead of truncating silently.
- **Rationale**: a 500-note page is ~60 KiB; 200 engine records with 512-byte descriptions stay below ~150 KiB.

## D4 Target resolution
- **Decision**: (session, project[, candidate]) → const project pointer; project must be open; candidate must name the
  same project; no implicit open.
- **Rationale**: read-only tools must not change session state (open count is bounded by MG-185 limits).

## D5 Note positions
- **Decision**: notes report ticks plus 1-based bar and tick offset within the bar from the score's `TimeMap`; bar range filters
  by note start (`barToTick(from-1) <= start < barToTick(to)`).
- **Rationale**: exact integers, no rounding; 1-based bars match MGL.

## Sources
P3, P6 (docs/mcp/protocol.md source table); MG-183 registry contract; MG-185 workspace contract.
