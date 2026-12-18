# Research: Supplied comparison protocol (MG-3625)

## D1 Unknown is not false
- Decision: a pending, failed or invalid prior leaves the dependant unresolved.
- Rationale: takeover "Decision trace" section: an absent observation could become a skipped branch at 27fd91429; missing proof must not remove an obligation.
- Alternatives: skip with reason (the old behaviour; rejected), fail the run (too strong; blocks independent rows).

## D2 Unresolved control blocks the recommendation
- Decision: stop "required control unresolved".
- Rationale: an unexecuted safety control must not count as passed.

## D3 Groups judged as a whole
- Decision: primary tested intact; required arms close the group; open optional arms make attribution unknown.
- Rationale: F18 text ("test each declared linked primary intact, even when its components tie or lose").
- Alternatives: infer group effect from single arms (rejected: interactions).

## D4 Two 10A records, never summed
- Decision: two strict records of the same final pair; pass only if both pass.
- Rationale: F18 text ("never infer the second proof by adding intermediate score deltas").

## D5 Additive schema
- Decision: keep mg.experiment/1; add only optional keys.
- Rationale: ledger acceptance ("existing mg.experiment/1 plans still run").
