# Contract: absolute shared-run rule (MG-1243)

Additive to `midigenesis.originality_screen/1`.
- `run_rule.exact`: "a step is the pitch interval, the onset distance and the two note lengths between neighbouring
  notes, on a 480-per-quarter grid; a shared run of k notes is k-1 equal consecutive steps, at any pitch level and start
  time".
- `matches[].shared_run`, `matches[].run_hit`, `run_rule` as in data-model.md.
- Outcome: `hit` when an overlap reaches the threshold or a run hits.
- Order of matches: overlap descending, then source, reference track, track (MG-669 order; zero-overlap run rows sort last).
