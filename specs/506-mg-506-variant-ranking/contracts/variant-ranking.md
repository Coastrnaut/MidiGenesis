# Contract: variant ranking (`midigenesis/orchestration/variant_ranking.h`, namespace `mg::orch`)

- `rankVariants(song, candidates, criteria)` — orch.rank.count, orch.rank.duplicate, orch.rank.task, orch.rank.criteria,
  orch.rank.metric, orch.rank.weight, cand.*, orch.preference.record, ws.*. Writes nothing.
- `rankTaskVariants(song, task, criteria)` — every stored candidate of the task (storage order = tie-break order).
- `VariantRanking::toJson()` (schema `mg.variant.ranking/1`), `text()`.
- No function approves, promotes, stages or stores anything.
