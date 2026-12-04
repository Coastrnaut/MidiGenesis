# Round 6 claim-table rules (frozen by MG-666, R6-002)

Frozen before any registered run. The sha256 of this file (UTF-8, LF) is recorded in `scripts/r6/runner/frozen.json`;
the runner (`python -I scripts/r6/run_experiment.py`) refuses a registered run while this file is missing or its hash
differs (`not_run: rules_not_frozen`). A change needs a new MG id and is reported as a deviation of every run made
after it. The evidence pack (R6-090) applies these rules; the runner records raw values only.

## R1 Support threshold per entry

The support threshold of an entry is its `Support predicate` (`support_rule`), evaluated by R6-090 on the
Holm-adjusted p of the entry's primary. The runner records the raw p of each inferential primary and the raw outcome
of the predicate evaluated on it; it never computes Holm.

## R2 Status of a claim reason

- `newly backed` needs at least one contrast entry with that family whose rule holds on the Holm-adjusted p and no
  contrast entry of that family whose outcome is contrary.
- Any contrary outcome gives `measured: contrary`.
- Only null outcomes give `measured: null`.
- Census, check, by_construction and reanalysis entries never change a status; they are reported as descriptions or
  checks. A contrast entry without a claim family moves nothing; an entry moves only the reasons in its `moves` field.
- `not_estimable` and `not_run` outcomes are reported with their reasons and never as null.

## R3 Multiplicity

- Holm is computed once, in the evidence pack R6-090, over each family's preregistered members, so no recorded
  outcome flips when another entry finishes.
- Holm's m is the preregistered number of members: a member that ended not_run or not_estimable counts with p = 1 and
  is named.

## R4 Round-level threshold

- The round-level threshold: at least six reasons newly backed (RP-175 expects about 6-8 non-trivial primaries to
  pass).
- Any round-level statement uses Holm across all registered primaries (m = the number of registered primaries with a
  claim family); the per-reason families stay as they are.

## R5 Records

No recorded result is ever re-evaluated or edited; the pack reports the adjusted decision beside the raw p.
