# Research: MG-1375

## R1 - Where the growth check goes

- Decision: in `runToolLoop`, before `oneCall`, beside the MG-1954 `budgeted` check (toolloop.cpp:117-143), so the
  final turn of MG-1101 and journal replays pass through the same check.
- Rationale: only the loop sees every turn's request; a role-level guard (`LoopBudgetGuard`, role.cpp:51) sees requests
  but not replayed turns. Replayed turns (MG-494 `savedResponse`) count at their recorded usage.
- Alternatives: per-turn size check (rejected: AC-1's named failure); session-cap only (rejected: a cap is for the
  session, not one loop).

## R2 - The first-turn base

- Decision: `firstInput` = reported input + cache creation + cache read of the first request the loop sent or replayed,
  else `estimateInputTokensUpperBound` of that request. Limit = `maxInputMultiple x firstInput`. The next request is
  measured by the same estimate (MG-1374's conservative bound is not required; when it lands the loop may use it).
- Rationale: the estimate is what admission already uses; unreported usage never counts as zero.

## R3 - AC-2 is implemented

- Decision: no product change; test under the ledger name with a planted count-only comparator.
- Rationale: `outOfScopeNoteIds` (scope_check.cpp:76) matches notes by id and compares start, duration, pitch,
  velocity; r6_declared_scope_check.cpp:84-91 already refuses a pitch move outside the scope with the same note count.
- Song kinds: workspace-service commits with a declared scope (project-directory workspaces: scoped regeneration accept
  MG-1059, selective merge, CLI/MCP commits that declare a scope). Classic `.mgproj` hand edits skipped region locks until
  MG-3928; changes without a declared scope keep today's behaviour.

## R4 - Overrun statistics

- Decision: per dimension (input, output): comparable = attempts with `dispatched && usageKnown` and state completed or
  failed-after-send; excess = reported - reserved when > 0; sizes sorted ascending; median and p95 by nearest rank
  (rank = ceil(p x n)); frequency as `{overruns, comparable}` plus a percent with one decimal; `notComparable` counts
  the rest. Mean is also printed but never alone.
- Rationale: AC-3's named failure is "only the mean"; nearest rank needs no interpolation and is exact on small n.
- Alternatives: report over cost too (deferred: cost overruns depend on prices, MG-1314/1336 territory).
