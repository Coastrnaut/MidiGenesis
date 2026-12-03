# Research: Argument node C07

- **Decision**: Final-wording base = current `revised_claim` of `lit/C07.json`, shortened to one sentence: revision-
  aware, atomic edit contracts with lock checks can keep accepted composition state unchanged when proposals are
  stale or touch protected units, at the cost of refusing some valid proposals; invalid proposals are kept out
  only by general abort behaviour (a qualifier, matching the revised claim and X4's invalid class).
  **Rationale**: reviewed wording; preservation only. **Alternatives**: original claim ("under conflicting proposals")
  (rejected: over-broad, implies merging or completion).
- **Decision**: Warrant = R1 detects invalidated proposals at the checked granularity; R2 means a refused proposal
  leaves no partial change (in memory; storage only if correctly implemented); R3 keeps protected units out of reach;
  R4 follows from R1/R2 (refusal leaves the store as committed). Mechanism from transactions and groupware (indirect),
  observed in SeraEdit, IteraSong and MOODS (direct, narrow).
  **Rationale**: matches the four reasons' argument notes. **Alternatives**: list counts per reason (rejected: words).
- **Decision**: Strongest counterargument = `counterarguments.md` C07 (conservatism; protection-versus-completion;
  merging alternatives); response: concede cost (SeraEdit 34/110, 73 vs 105) and contention; rebut scope (claim is
  preservation, not completion or the only design); cite Bailis et al. "(unreviewed)" if RP-062 merged it.
  **Rationale**: umbrella rule (defeats most reasons, has music evidence). **Alternatives**: crash atomicity (Pillai)
  as strongest (rejected: bears on R2 only).
- **Decision**: Experiments = X4 only (stale 80/80, locked 80/80, invalid 80/80 refused and unchanged; controls 80/80;
  8/8 workspaces, Wilson 0.68-1.00); limits: single process, no AI actor, no concurrency, no crash test, false refusals
  under locks untested, harness committed after the run. **Rationale**: `experiments.md` ties only X4 to edit safety.
  **Alternatives**: X1 determinism (rejected: not about edits).
- **Decision**: Edges = C05 (depends on C07), C06 (relies on preserved state), C09 (shares Gray, Haerder-Reuter,
  Pillai: not independent; versioning complements refusal), C20 (P4 reproducible state).
  **Rationale**: `argument-map.md` P3-needs-P4 and pillar P4. **Alternatives**: C08 edge (only via P4 grouping; added
  only if words allow).
