# Research: MG-193 Evolution tools

## D1 Transaction genomes
- **Decision**: the search varies only what the transaction vocabulary can express: per gene `adjust_track {engine}` +
  `regenerate_phrase {seed, section | from..to}`. Evaluation applies the transaction to a copy of the target project (or
  candidate); storage uses the same transaction through `createCandidate`.
- **Rationale**: candidate writes must go through `mgl::applyTransaction` (locks, base revision); the mutation/crossover catalogs
  produce compositions outside that vocabulary, so they are offered as read-only previews.
- **Alternatives**: storing catalog-mutated compositions directly as candidates (rejected: bypasses the transaction engine).

## D2 Search loop
- **Decision**: seeded `RandomStream`; initial population of random genomes (truncated by the budget); each generation produces
  `population` offspring (tournament of two by rank; recombination with probability 0.5 when ≥ 2 members; then one-gene mutation:
  seed with probability 0.7 else strategy); survivors = first `population` of the ranked union; stop on budget, generations or tool
  deadline. Ranking: `rankCandidates` with the request objectives, incomparable policy; rejected individuals never survive.
- **Rationale**: small, auditable NSGA-II-style loop on top of the existing MG-274 ranking; every draw from one seeded stream gives
  deterministic replay.

## D3 Lineage and replay record
- **Decision**: every evaluated individual: `id` (`i<n>`), `parents`, `operation`, `generation`, `genome` [{track, strategy, seed}],
  `objectives` (values or absent), `rejected` (code) ; final population with `front`; stored candidates with `individual`,
  `candidate_id`, `revision` and full `transaction` JSON (not clipped; bounded by ≤ 8 ops).

## D4 Diversity
- **Decision**: report the mean nearest-neighbour `evo::descriptorDistance` of the final population's objective vectors (known
  values only) as `diversity.mean_nearest` and the count of distinct genomes.

## D5 Previews
- **Decision**: `evolve.mutate`: `applyMutation(copy, op, target, RandomStream(seed))`; `evolve.recombine`:
  `crossoverWithProvenance(a, "a", b, "b", kind, RandomStream(seed), {track})`; `evolve.refine`: `refine(copy, cfg, score)` with score =
  weighted mean of known objective values from `computeSymbolicMetrics` (0 when none known), `iterations` ≤ 100. Reports only, note id
  lists bounded to 256.
