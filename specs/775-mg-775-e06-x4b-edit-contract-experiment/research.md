# Research: E06

## R1 MCP principal path
- Decision: `midigenesis_ws_mcp --workspace W --grant-propose --grant-merge main`, tools `song.read` (include_score),
  `song.propose`, `song.promote` with apply and the head token.
- Rationale: the only MCP path that changes main; the person grants it at launch; propose checks locks against the base,
  promote stages the studio's merge with lock and scope conflicts. Probed on the slot build: an adjacent velocity edit
  proposes and promotes (applied true).
- Alternatives: `studio toolsafety propose-only` (mocked roles, measures approvals, not lock grain); in-process tool
  loop (no studio entry point).

## R2 Lock definition
- Decision: the documented region-lock rule (include/midigenesis/core/region_locks.h): a note on a covered track is
  protected when [start, start + max(duration, 1)) overlaps [lock start, lock end). The analysis computes it from the
  snapshot, independent of the product's per-note flag (which is false for region-locked notes in the snapshot).
- Alternatives: note locks (`--kind note`): a second lock kind would halve each cell; deferred.

## R3 Refusal classes
- Decision: lock_scope = {ws.service.locked, ws.service.lock_override_required, ws.service.out_of_scope,
  ws.service.scope, ws.merge.locked, ws.merge.conflicts, ws.merge.out_of_scope, ws.merge.scope}; stale =
  {ws.service.stale}; other = everything else (named). Probed: an overlapping CLI edit is refused with
  ws.service.locked.

## R4 Statistics
- Decision: stats.binomial_exact(k, n, 0.10)["p_less"], stats.wilson, stats.binomial_mde(n, 0.10) (as E05/E08).
  Secondary p values are raw, listed in `secondaries` with ids `E06.secondary.<name>`; no adjusted value is recorded
  (runner rule MG-709).

## R5 Run time
- Decision: each pair about 10 process starts (import, info, snapshot x3, lock, two edits, MCP 3 starts); 990 pairs is
  about an hour, acceptable for an offline run of record. The test bounds the dry run to 4 pairs.
