# Contract: E59 analysis result

| Situation | outcome |
|-----------|---------|
| composite reported, all primary items observed, max one-sided p < 0.05 and every AUC > 0.75 | support |
| a generator's composite AUC 95% interval wholly below 0.5 | contrary (generator named) |
| otherwise (composite reported, all observed) | null |
| no composite in the studio analysis, or a song/control not observed | not_estimable (coverage table, reason) |

Exactly one p in `primary` (`p_raw`, the intersection-union maximum); secondary p values carry an `id`; no adjusted
value anywhere. Recorded-plan sets are reported per provider, never pooled; absent sources make them `not_estimable`
inside `secondary.recorded` without changing the primary. No prompt or reply text in any output.
