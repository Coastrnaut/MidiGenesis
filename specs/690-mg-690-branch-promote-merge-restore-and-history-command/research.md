# Research: MG-690 branch, promote, merge, restore and history commands

## R1 One merge-and-promote implementation
- Decision: move the staging/commit sequence of `midigenesis_ws merge|promote` and MCP `song.merge|song.promote` into one
  mg_core action (`ws::runMergeAction`) and call it from the studio family too.
- Rationale: the ledger scope forbids a second promotion implementation; today the sequence exists twice (ws_cli.cpp
  and song_workspace_tools.cpp). One function makes "same revisions" hold by construction; the R6-025 tests
  (`cli.r6_ws_promote_merge`, `mcp.r6_promote_merge`) guard that nothing changed for the existing callers.
- Alternatives: calling stageMerge/commitMerge directly from the studio handler (a third copy of the sequence; rejected).

## R2 Conflict report in the envelope
- Decision: exit 7 `ws.merge.conflicts` with the staged report in `result` beside `error`.
- Rationale: same exit and diagnostic as R6-025's apply; the envelope schema allows `result` on an error; a runner gets
  the conflicts as JSON in one call. A dry run gives the same exit (clarification Q2).
- Alternatives: exit 0 with `result.outcome = conflicts` (would differ from R6-025 and treat a refused write as a
  verdict; rejected).

## R3 Explicit promotion
- Decision: `--branch <target>` (never defaulted for promote/merge) and the value-less flag `--promote`; both missing or
  either missing -> `studio.usage.*` exit 2 before anything opens for writing. Commit as the person (DocumentBridge,
  Actor::user()) with a promote decision, as the studio does.
- Rationale: R6-025 clarification "explicit flag naming the branch, as user promotion"; R6-068 names the flag pair.

## R4 Base revision
- Decision: merge/promote need `--base-revision` unless `--dry-run`; R6-061's compare-and-run already refuses a stale
  base with `ws.service.stale` (exit 7) before the handler runs; the handler passes the head token to the service so the
  compare-and-commit holds as well.

## R5 Branch switch on the command line
- Decision: read-only verification (head, undo state, pending work); nothing is written.
- Rationale: MG-382 defines switching as view state of one studio window (writes nothing to the song history); a
  stateless CLI call has no window. Reversible: a later feature may persist a view preference.

## R6 Exit codes for existing workspace diagnostics
- Decision: exact mappings in `exitCodeFor` (no new code): unknown targets -> 2, nothing to restore / archived -> 7.
- Rationale: without them these diagnostics fall through to I/O (3), which is wrong for a usage or refusal case.

## Basis
Missier et al. 2016, doi:10.1002/cpe.3035: recorded provenance lets two runs be differenced (history list/search, revision show).
