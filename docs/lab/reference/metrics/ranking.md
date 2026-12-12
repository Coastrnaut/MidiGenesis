# Multiobjective ranking (MG-274, `mg.ranking.v1`)

API: `include/midigenesis/analysis/ranking.h` (Qt-free). Independent oracle: `mg_oracle_stats check ranking` (`tests/oracles/stats/`, C++ since MG-863)
(CTest `oracle.multiobjective_ranking`, via `metric_tool rank-synthetic`).

Ranking exposes trade-offs between chosen objectives instead of collapsing them into one number. A front is a set
of candidates none of which is beaten on every objective by another; it is not a quality verdict. The original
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
- Preference score = weighted mean of the policy-resolved objective values (weights > 0): under the default policy
  the known values only; under `pessimistic` an unknown counts as -1 here too (MG-647). The known-weight share reports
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

## Unknown policy, conflict diagnostic and rankers (MG-647)

**One unknown policy.** Every ranker and the diagnostic obtain the value they use for an objective through one function,
`policyValue`. Default `incomparable` follows the **exclude** rule: an unknown value is left out of its objective and
counted, never imputed as 0 (Pareto: a pair with an unknown on either side is incomparable; scalarising rankers: the
objective is dropped from that candidate's score; diagnostic: the candidate is left out of that pair). `exclude` is
accepted as an alias name. `pessimistic` (legacy, explicit only) maps an unknown to -1 in every ranker. Reports name the
policy and print the rule text.

**Conflict diagnostic** (computed before the Pareto sort, carried by `rankingJson` as `diagnostic` and by every
selection report): per objective pair (a < b) the Kendall tau-b over candidates resolved in both, with n, `conflicting`
(tau < 0) and a not-estimable reason (`too_few` for n < 2, `constant` when either side has no variation; tau is then
null, never 0); the first-front size; the pool size; per objective the known and unknown counts and the missingness
rate (unknown / pool size); the overall missingness rate (all unknowns / (pool size x objectives)). Tau near 1 means
the objectives agree and the front collapses; negative tau means they trade off and the front is large.

**Rankers** (`selectCandidates`, report `mg.selection.v1` via `selectionJson`):

| Ranker | Order |
|--------|-------|
| `pareto` (default, unchanged until E11 reports) | the order above |
| `composite` | preference score descending, none last, id |
| `chebyshev` | max over weighted objectives of w_k (1 - v_k) with weights normalised to sum 1; ascending, none last, more resolved objectives first, id |
| `sweep` | Chebyshev for every simplex-grid weight vector (multiples of 1/steps summing to 1, default 4 steps, C(steps + m - 1, m - 1) vectors, at most 10000); most wins first, then mean rank, id |

Refusals use `ranking.bad_options` (unknown ranker or policy name, all-zero Chebyshev weights, sweep steps 0 or an
oversize grid). Under the exclude rule Chebyshev scores a candidate on its resolved objectives only, which can favour
candidates with fewer known objectives; the tie-break and the per-candidate `resolved_objectives` make this visible.
Checks: `core.r6_objective_conflict`, `core.r6_chebyshev`, `core.r6_unknown_policy` (synthetic pools with known tau,
fronts and missingness). Sources: Kendall tau-b (Kendall 1945); Chebyshev scalarisation (Miettinen 1999); simplex
lattice weights (Das and Dennis 1998); own implementation.

## Oracle fixture

`syntheticRankingCandidates()` draws 240 candidates with three objective values on a 0.1 grid (ties occur) and
about 10% unknown, from a fixed-seed integer LCG. The values are labelled with three registered metric ids only so
the objective ids validate; they are synthetic numbers, not metric computations. The oracle recomputes dominance by
brute force and fronts by definition under both policies: 0 mismatches required.

## Scale in the product

The MCP callers rank small pools: `evolve.rank` takes the project and at most 16 candidates, and `evolve.search` caps
the population at 16, generations at 8 and evaluations at 64 (`src/mcp/tools/evolution_tools.cpp`). Fronts there hold few
members, so the in-front order is mostly the preference score; crowding rarely decides.

## Not used

Bradley-Terry paired-comparison models (register S039) need human comparisons; human evidence is pending, so no
preference model is fitted. Hypervolume ranking and epsilon-dominance archives were rejected (cost, extra
parameters).
