# Research: E44 (MG-801)

## R1 Realisation source

- Decision: `studio validity matrix --input <song> --seed <s> --json`, one call per song and seed.
- Rationale: MG-722 built it for E44 (one song head per call, `columns`, `pieces` with piece sha256, `song`, `unknown`,
  `skipped`, a manifest with registry size). Probed 2026-12-06: the seed changes the realisation (three seeds, three
  piece hashes); 117 columns of the 124-metric registry; 0.45 s per call.
- Alternatives: `studio analyze --all --mgl --seeds` (124 metrics, but values only as means over the seed list and no
  piece hash); rejected.

## R2 Engine families

- Decision: none; 24 songs x 5 seeds = 120 realisations (spec mismatch 1).
- Rationale: no studio command selects an engine family for an MGL song; only `--engine-mode default|boundary-aware`
  exists on reproduce/compile, which is a boundary policy, not a family.

## R3 Bootstrap cost

- Decision: participation ratio in the bootstrap as k^2 / sum of squared matrix entries over the kept metrics, with
  ranks computed once per column per resample and rho as dot products of standardised ranks; pairs with a column that
  has unknown values in the resample fall back to the toolkit's `spearman` on common rows; per-resample exclusions
  (unknown > 20%, constant) follow `correlation_matrix`.
- Rationale: the matrix has unit diagonal, so the eigenvalue sum is k and the sum of squared eigenvalues is the
  squared Frobenius norm; the toolkit's matrix plus Jacobi per resample takes seconds (10,000 resamples about 15 h).
  The test shows the fast form equal to `effective_number(correlation_matrix(...))` to 1e-9 on planted tables with
  unknown, constant, tied and duplicated rows.
- Alternatives: fewer resamples (breaks the entry's 10,000); song-level means (breaks unit = realisation).

## R4 Control, null and stability

- Decision: control = first kept metric by name copied under `control.duplicate`; holds when |rho| = 1 to 1e-12 and
  both share a cluster at 0.8. Null = 1,000 independent column shuffles (Fisher-Yates on `RandomStream(20261203)`).
  Stability = per seed matrix over that seed's realisations, its clusters, and the Rand index against the pooled
  clusters (pairs of metrics together or apart in both).
- Rationale: the entry fixes the control's rule and the null's kind but not the counts; lead decisions, stated.

## R5 Recorded-plan stratum

- Decision: as E07: `corpus.missing_local_sources` first (any missing source: stratum not_estimable, listed), then
  accepted (bindable) cells of `corpus.LLM_ARMS`, each plan realised once at seed 20261203; point estimate only.
- Rationale: the entry asks for its effective number beside the primary; plans cluster by prompt, which the entry does
  not specify for an interval.
