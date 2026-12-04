# Critique iteration (MG-219)

`include/midigenesis/orchestration/critique_iteration.h` (mg_core, Qt-free).

## Loop

`iterateCritique(snapshot, options, cancel)` works on a private copy of the snapshot's project. It never changes the
shared composition state.

The initial candidate is measured with the MG-216 critic. Each round then runs these steps:

1. **Revise**: MG-217 `proposeRevisions` runs on the candidate's findings. Round `r` uses seeds
   `seed + 100000 x r`, so every round explores different variants.
2. **Patch**: the first revision candidate (best Pareto front) is applied to a copy of the candidate.
   The revision candidates are deterministic seeded regenerations of the finding's bars with the track's planned
   engine (generate and test, see [revision-specialist.md](revision-specialist.md#what-the-reviser-is-and-what-it-is-not)),
   not located note edits; a round can only improve what a different seed of the same engine happens to produce.
3. **Measure**: the critic measures the copy again with the same options.
4. **Decide**: the round is **accepted** when both of these hold:
   - the finding load (the sum of |deviation| over the critic's findings) drops by at least `margin`;
   - the number of findings does not grow.

   An accepted copy becomes the new candidate. Otherwise the round is **rejected** and the candidate rolls back to the
   previous one.

### Stop reasons

The loop stops at the first of these. Exactly one stop reason is reported.

| Reason | Condition |
|---|---|
| `cancelled` | the cancel flag is set |
| `time` | `maxMillis` is exceeded |
| `no_findings` | the critic reports no finding |
| `budget` | a provider is configured and its call or output-token budget is spent |
| `max_rounds` | the round limit is reached |
| `no_candidate` | the revision specialist returns no candidate (errors are quoted) |
| `stagnation` | `patience` consecutive rounds were rejected |

### Defaults

| Option | Default | Range |
|---|---|---|
| maxRounds | 3 | 1..8 |
| margin | 0.01 | >= 0 |
| patience | 1 | 1..3 |
| maxProviderCalls | 2 | 0..8 |
| maxOutputTokens | 2048 | 0..16384 |
| maxMillis | 0 (no limit) | 0..600000 |
| revision.candidatesPerFinding | 2 | 1..8 |

The critic and revision options follow MG-216 and MG-217. Any option out of range gives `orch.iter.bad_request`.

## Traceability and rollback

Each round records:

- the before and after measurements: finding count, load, unknown metrics and content revision;
- the patched finding, metric, track, bars and seed;
- the finding's deviation before and after, and the guarded objective values;
- the notes added, removed and modified;
- the transaction;
- the decision and its reason.

`iterationProposal(snapshot, result, k)` turns rounds into a single MG-202 transaction, authored by
`revision_specialist`:

- it holds the operations of every accepted round up to round `k`;
- a dry run must reproduce the recorded revision of round `k`, otherwise the call fails with
  `orch.iter.not_reproducible`;
- round 0, rejected rounds and unknown rounds fail with `orch.iter.bad_round`.

Rolling back means choosing an earlier accepted round. The score changes only when the user approves.

## Honest reporting

The basis statement in every result says the following:

- the deltas are measured symbolic deltas on registered metrics;
- a lower load means the material is closer to the metrics' typical values; it is not a judgment of musical value;
- no audio is rendered or evaluated;
- accepted rounds are candidates for the user's own audition.

## Sources

| Source | Basis for |
|---|---|
| S036 | the internal critic is a feedback mechanism, not self-certified value |
| S063 | results are candidates for audition, not quality claims |
