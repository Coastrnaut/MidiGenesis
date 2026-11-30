# Research: MG-194 Transactional edit tools

## R1 Patch format and atomicity

- Decision: reuse the MG-159 patch document and `mgl::applyTransaction` (runs all operations on a copy, replaces the project only
  when every operation succeeds; locks refused with typed codes). Apply goes through `WorkspaceSessions::createCandidate`, which
  applies to a copy and inserts the candidate only after a successful receipt; the storage limit is checked before any work.
- Rationale: one engine for CLI (`midigenesis mgl apply`), workspace and MCP; atomicity is already proven by MG-159 tests.
- Alternatives: a new MCP-specific patch format (rejected: duplicate validation surface); applying op by op (rejected: not atomic).

## R2 Stale detection

- Decision: optimistic concurrency with content revisions (`r1-` + SHA-256 of canonical plan + score). The patch names its base
  revision; the engine refuses a mismatch with `mgl.tx.stale_revision`; the tool reports `mcp.edit.stale_revision`. Undo takes an
  `expected_revision` compared with the candidate's revision.
- Rationale: content-addressed revisions cannot be forged by a client and need no counters or clocks.
- Alternatives: version counters (rejected: two sessions could share counters for different content).

## R3 Undo model

- Decision: candidates are immutable snapshots with a recorded parent. Undo removes the newest step and returns the parent; a
  candidate with descendants is refused. `mgl::undoTransaction` is not needed because the parent snapshot is already stored; the
  returned revision is checked equal to the removed candidate's base revision.
- Alternatives: storing `TxReceipt.undo` snapshots (rejected: duplicates the parent state in memory); cascading delete
  (rejected: would silently drop other work).

## R4 Comparison bounds

- Decision: `mgl::diffProjects` output, id lists capped at 256 each (`truncated` flags), plan paths at 100 (plus the library's own
  truncation flag), both revisions and `identical`.
- Rationale: stays well below the 256 KiB result guard (`kMaxToolResultBytes`).

## R5 Protocol facts

MCP tools page (docs/mcp/protocol.md P6/P8, accessed 2026-11-30): input validation failures and refusals are tool results with
`isError: true`; stateful tools use opaque handles. Annotations: candidate-writing tools are not read-only and not destructive.
No new protocol method is needed.
