# Research: MG-1376

## R1 Price of one attempt
- Decision: reuse the spendSoFar rule (src/ai/factory/factory_run.cpp:308-329): `cost_usd_eq` counts only with
  `budget.settled == true`; else `caps.cell_worst_usd_eq` from run.json; with no caps, unknown.
- Rationale: the run cap already trusts this rule; two rules would let the report and the cap disagree. Note: API-route
  records never write `settled` (only subscription routes do, line 776-790), so their attempts count at the worst case,
  exactly as the cap counts them today.
- Alternatives: trusting `cost_usd_eq` without a receipt (rejected: amendment 002 forbids it); zero for unknown
  (rejected: FR-002).

## R2 Which cells are accepted
- Decision: the latest state from `cellStates` is `replied` (the rule of `completion`, factory.h:304-318,
  src/ai/factory/factory_watch.cpp:242; cellStates applies recovery.json, so an uncertain send is never accepted); with `--picks`, the cells of
  `readPicks` that are also delivered.
- Alternatives: the owner song ledger TSV in MidiGenesis-out (rejected: outside the repo and outside the run folder).

## R3 Fallbacks
- Decision: `route_match == false` (record field since MG-3681; line 703). New runs refuse such sends, so on new runs the
  count is 0; older folders are still counted.
- Alternatives: offline fallback (has no cost and no attempt record in a factory run).

## R4 Location
- Decision: src/orchestration (readPicks is there; ai does not depend on orchestration). Names avoid MG-1378's
  `song-usage` / `factory_song_usage` and MG-1314's `spendSplit`.
