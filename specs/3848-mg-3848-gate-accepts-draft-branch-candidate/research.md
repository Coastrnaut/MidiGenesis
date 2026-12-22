# Research: MG-3848

## R1 New argument on the existing tool vs a new tool
- Decision: optional `branch` on `evaluate.gate`; `session_id`/`project_id` no longer schema-required, checked in the handler.
- Rationale: one gate for all targets; the role tool subsets and docs keep one name.
- Alternatives: `song.gate` (rejected: duplicates the gate's options and answer shape).

## R2 Lock reference
- Decision: main's head snapshot score (Clarifications Q1); for `branch: "main"` no lock reference (nothing can differ).

## R3 Planted silent promotion
- Decision: the check submits the gated candidate's envelope to main as the MCP agent through the workspace service
  (`saveCandidate`-style commit on branch main) and requires `ws.service.not_permitted` with main's head unchanged; it also
  calls `song.export` and requires `mcp.song.not_approved`.

## R4 Equality with the session gate
- Decision: open the same score as a session project + candidate in an in-memory workspace session in the same server and
  compare `passed`, `errors`, `warnings` and `diagnostics` (codes, ticks, note ids).
