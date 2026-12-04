# Data model: MG-647

| Entity | Fields | Rules |
|--------|--------|-------|
| UnknownPolicy | `incomparable` (rule exclude, default), `pessimistic` | resolved through one function `policyValue`; `exclude` accepted as alias name |
| KendallTau | `n`, `tau` (optional), `reason` (`""`, `too_few`, `constant`) | n = candidates resolved on both; tau absent iff reason non-empty |
| ObjectivePairConflict | `a`, `b` (objective indices, a < b), `metricA`, `metricB`, `n`, `tau`, `conflicting`, `reason` | conflicting iff tau present and < 0; pairs ordered (a, b) ascending |
| ObjectiveMissingness | `metricId`, `known`, `unknown`, `rate` | known + unknown = pool size; rate = unknown / pool size, 0 for empty pool; counts raw unknowns (independent of policy) |
| ConflictDiagnostic | `candidates`, `frontSize`, `pairs`, `missingness`, `missingRate`, `policy`, `rule` | always present in RankingResult and every selection report; missingRate = sum unknown / (n x m), 0 when n x m = 0 |
| RankerKind | `pareto` (default), `composite`, `chebyshev`, `sweep` | other names: `ranking.bad_options` |
| SelectionOptions | `ranking` (RankingOptions), `ranker`, `sweepSteps` (default 4) | sweepSteps >= 1 and grid <= 10000 vectors for sweep |
| SelectedCandidate | `index`, `id`, `rank`, `front`, `score`, `resolvedObjectives`, `values`, `unknownObjectives`, `sweepWins`, `sweepMeanRank` | `values` are the policy-resolved values (identical across rankers) |
| SelectionReport | `ranker`, `policy`, `order`, `diagnostic`, `sweepVectors`, `pareto` (full RankingResult) | deterministic; serialised by `selectionJson` |
