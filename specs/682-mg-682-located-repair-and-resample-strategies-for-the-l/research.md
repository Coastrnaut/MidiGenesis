# Research: MG-682

- Decision: located repair uses the existing MGL transaction `regenerate_phrase` (fresh compile with the round seed,
  notes replaced only in the track's bar range). Rationale: the product already guarantees the region replacement;
  the arm adds the independent span hash. Alternative (a new partial compiler) rejected: product change.
- Decision: resample = whole-plan compile with a new seed. Rationale: the E29 ablation R definition.
- Decision: budget = round limit, every round one evaluation, refused rounds included. Rationale: matched budgets
  must not depend on how often a strategy fails.
- Decision: greedy best-so-far acceptance (lower distance, gate passed). Rationale: the loop's default selector
  (MG-758) is greedy; the selector is not part of this feature.
- Self-critique arm: removed with E21 (no content without a model).
