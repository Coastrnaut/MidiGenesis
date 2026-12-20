# Research: tiered backup thinning

- Decision: grandfather-father-son style tiers as (window, spacing) pairs, buckets counted from the Unix epoch in UTC.
  Rationale: deterministic, no calendar or time zone, same result on every machine. Alternatives: local calendar days
  (depends on the machine's zone, rejected); "keep the backup closest to each interval boundary" (less predictable than
  newest per bucket, rejected).
- Decision: tiers replace the keep count when set; the quota step runs after. Rationale: the keep count and tiers answer
  the same question; running both would make tiers useless above the keep count. Alternative: apply both (rejected).
- Decision: reuse the existing removable() guard. Rationale: one definition of "unique history"; MG-348's oracle already
  covers it. Alternative: a separate guard for tiers (rejected: two rules could drift).
- Decision: limits 8 tiers, window <= 87600 hours (10 years). Rationale: bounded input, enough for hour/day/week/month/
  year schemes.
