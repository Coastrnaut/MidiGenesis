# Contract: E17 analysis (scripts/experiments/e17/analysis.py)

Entry point: `analyze(ctx) -> dict`, called by `run_experiment.py E17`. Studio calls only through
`ctx.studio("release", "midigenesis_ws", args)`.

## Order of checks (each refusal returns before any realisation unless stated)

1. No release binaries: `not_estimable`, reason `no_binaries`.
2. Seeds: the first five of `ctx.seeds` must be 20261203..20261207, else `not_estimable` (`seeds_differ`).
3. Route: `studio_route(catalog)` finds `studio snapshot` (with `--engine-mode`, `--out`) and `studio analyze` (with
   `--all`, `--engine-mode`); else `not_estimable` (`studio_route_missing`).
4. Realise and analyse 24 x 5 x 2 (crash/timeout: `ctx.exclude`, technical).
5. M4a: any scored realisation without humanize false, groove 0 and `scored_notes.notes_sha256`: `not_estimable`
   (`m4a_assertion_missing`).
6. Note identity: per song, seed and arm, per track `identity_sha256` of the unhumanised realisation equals that of the
   default (humanised) realisation, else the song is void (listed).
7. `sep/1`: polyphonic songs and no `sep/1`: `not_estimable` (`sep1_missing`) with strata diagnostics.
8. Grade (R2 of research.md), definability may turn support into null (`definability_confound`).

## Result fields (always present when graded)

`primary` (one p: `p_raw`), `definability`, `defined_only`, `bounds` {worst_case, best_case}, `sensitivity`
{without_pairs: [main-02, main-03, main-13, main-15], ...}, `secondaries` (ids `E17.secondary.*`), `exploratory`
(no p; status `run`, `not_run` or `refused`), `voids`, `by_construction` {closing_tonic, closing_long_note: boundary-aware
arm; density_step: songs changed by MG-766}, `attribution` ("R6-200 melody engine; R6-201 present, inactive on N of 24
plans"), `adapter`.

## Simulated CLI (test)

The test's `Sim` answers `--help` with a catalog, `studio snapshot ... --out F` by writing planted SMF bytes, and
`studio analyze --all ...` with an envelope `{ok, result: {seams: mg.seam_report/2, metrics: {...}, realisation: {...},
transition_counts: {...}, warnings: [...]}}`.
