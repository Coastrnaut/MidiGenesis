# Multiobjective ranking (MG-274, `mg.ranking.v1`)

API: `include/midigenesis/analysis/ranking.h` (Qt-free). Independent oracle: `tests/oracles/ranking_oracle.py`
(CTest `oracle.multiobjective_ranking`, via `metric_tool rank-synthetic`).

Ranking exposes trade-offs between chosen objectives instead of collapsing them into one number. A front is a set
of candidates none of which is beaten on every objective by another; it is not a quality verdict. The round-1
composite score, weight profiles and the MG-115 dashboard ranking are unchanged.

## Objectives and the common scale

Each objective names a registered metric, a direction and a weight (default 1). From the metric's normalized value
v (0..1): `more` -> v, `less` -> 1 - v, `target` [low, high] -> 1 inside, else max(0, 1 - d / max(0.1, high - low))
(the MG-273 calibrated fit; `objectivesFromCalibration(profile, style, ids)` builds target objectives from the
sufficient calibrated bands of a style). Higher always means closer to the stated preference.

## Dominance, unknowns and fronts

a dominates b when a >= b on every objective and a > b on at least one (Pareto dominance; Deb et al. 2002, register
S111). Unknown policy:

- `incomparable` (default): if either candidate has an unknown objective, neither dominates the other. Unknown
  values are never scored as 0; every unknown objective is listed per candidate.
- `pessimistic` (explicit): an unknown counts as -1, below every known value; two unknowns are equal.

Front 0 = candidates no one dominates; front k+1 = candidates dominated only by candidates in fronts <= k.

## Order, preference score and archive

- Crowding distance per front and objective (Deb et al. 2002): boundary members infinite, inner members add the
  gap between their neighbours on the 0..1 scale.
- Preference score = weighted mean of the known objective values (weights > 0); the known-weight share reports
  how much of the weight was actually known.
- Order (`kRankingOrder`, emitted as `"order"` in the JSON): front (ascending), preference score (descending; none
  last), crowding (descending), id. Inside a front the **weighted score decides first**; crowding distance only breaks
  exact score ties, so a high-scoring inner member ranks above a boundary member with infinite crowding (test
  `orderInsideFrontScoreFirst`). Weights never lift a candidate above one that dominates it (test
  `weightsNeverOverrideDominance`, 5 weight sets x 2 policies). This is not NSGA-II crowded-comparison selection:
  crowding does not retain diversity in the order itself; the archive below does.
- Diversity archive (a separate output; it never reorders the ranking): in rank order, accept a candidate whose RMS distance (over objectives known for both) to
  every archived candidate is >= the minimum distance (default 0.05); size limit default 5; candidates with no
  known objective are skipped.

Errors: `ranking.no_objectives`, `ranking.unknown_metric`, `ranking.bad_options`.

## Oracle fixture

`syntheticRankingCandidates()` draws 240 candidates with three objective values on a 0.1 grid (ties occur) and
about 10% unknown, from a fixed-seed integer LCG. The values are labelled with three registered metric ids only so
the objective ids validate; they are synthetic numbers, not metric computations. The oracle recomputes dominance by
brute force and fronts by definition under both policies: 0 mismatches required.

## Scale in the product

The MCP callers rank small pools: `evolve.rank` takes the project and at most 16 candidates, and `evolve.search` caps
the population at 16, generations at 8 and evaluations at 64 (`src/mcp/evolution_tools.cpp`). Fronts there hold few
members, so the in-front order is mostly the preference score; crowding rarely decides.

## Not used

Bradley-Terry paired-comparison models (register S039) need human comparisons; human evidence is pending, so no
preference model is fitted. Hypervolume ranking and epsilon-dominance archives were rejected (cost, extra
parameters).
