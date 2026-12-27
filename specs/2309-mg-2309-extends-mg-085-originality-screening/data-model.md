# Data Model: MG-2309

- PlanSongs: file (last path component), sha256 (of the plan file), seeds (1..N, equal for every plan), songs (one per seed).
- Pair: kind (between_seed | between_plan), plan_a, seed_a, plan_b, seed_b (plan indices in the order named, spec first), distance (0..1 or null).
- Group: pairs (count), unknown (count), mean, min, max (null when no known pair).
- Comparison: distance "invariant_fingerprint", version "1", unit_steps 4, voices "top", statement, seeds, plans, pairs, between_seed {pooled, per_plan}, between_plan {pooled, per_pair}, difference (pooled between-plan mean minus pooled between-seed mean, or null).
