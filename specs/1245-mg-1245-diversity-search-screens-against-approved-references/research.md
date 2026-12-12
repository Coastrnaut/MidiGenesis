# Research: screening the diversity search

## R1 Where to screen
- Decision: after the search, on the final set; references validated before the search.
- Rationale: the final set is what callers use; screening every evaluation changes cost and search dynamics.
- Alternatives: penalising fitness by overlap (steers the search) deferred to a later feature.

## R2 What a flag is
- Decision: the MG-669 screen outcome `hit` (overlap at the default threshold or an MG-1243 run hit).
- Rationale: one definition shared with `studio screen`.

## R3 Unchanged output without references
- Decision: the report field is optional and written only when references were given.
- Rationale: AC-2 requires byte-identical goldens; existing callers pass default options.

## R4 Exclude bookkeeping
- Decision: remove flagged members, then recompute final-set size, descriptor mean nearest distance, distinct
  descriptors and the fingerprint batch figures over the kept members; the report lists `excluded`.
