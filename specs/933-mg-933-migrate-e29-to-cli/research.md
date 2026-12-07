# Research: E29 migration (MG-933)

Shared: MG-930 D1-D9, MG-931 E1-E2. E29 decisions (reversible lead decisions, 2026-12-07):

## G1. Old `auto log` kept, `auto log --trace` added and declared
- Decision: after each `auto log --project P --run N` the step list calls `auto log --project P --run N --trace
  --trace-budget B` (B = 12, or 24 for the L24 and rerun runs); the expected call plan declares it. The analysis
  reads seams, seam ids, guard flags, checks and faults from the old log, and per-run AUC, first_full, rule-D stop and
  plan_ok_at_first from the trace; a test shows the trace values equal the old Python values computed from the same
  log (MG-922 equivalence log, extended to every D run here).
- Rationale: O10 byte identity of today's recorded files; one source of the trace logic.
- Alternatives: `--trace` on the old call (rejected: changed argv and file); no trace call, recompute in e29.cpp
  (rejected: duplicates MG-922 logic; the plan names `auto log --trace`).

## G2. Census k in the analysis command
- Decision: k = briefs whose O note shares (all O realisations of every seed) take more than one distinct value,
  computed in e29.cpp with the MG-922 census rule over recorded trace evaluations.
- Rationale: O runs live in separate workspaces; `--census-runs` covers one workspace only.

## G3. Development inputs on a planted root with a SONG_IDS override
- Decision: development plans (tests/fixtures/mgl/genres/*.mgl) copied to `<root>/tests/fixtures/r6/main/songs/
  dev-NN.mgl` and synthetic sidecars (non-registered seeds 9300..9302) to `.../sidecars/dev-NN.targets.json`;
  SONG_IDS overridden to the dev ids on both sides; development runner seeds 9201..9202.
- Rationale: SONG_IDS names the R6-004 briefs (registered inputs) and the incomplete-brief rule needs the list.

## G4. "Ties reported" pin and byte identity
- Decision: no field is added. The pin test checks the old tie handling (zeros dropped, mid-ranks, equal p) and that
  the raw table holds every brief difference (tie count and effective n countable). e29.md proposes to research that
  the paper reports the count from the raw table (limitations L9).
- Rationale: result.json must stay byte-identical; entry and pre-run rows are frozen.

## G5. Recorded-plan stratum
- Decision: record selection (corpus.load, LLM arms, sha mismatch, bindable grade, brief targets) stays in the step
  list through corpus.py calls; each selected record's L and O runs are recorded like the main cells with tag
  `recorded`; the grouping and means move to e29.cpp. When corpus sources are absent, the step list passes
  `absent` in steps.json and the analysis writes the old not_estimable stratum.
- Rationale: corpus.py is a shared module migrated by its own group; the step list stays within 120 lines.

## G6. Keys read (condition 9)
- Decision: key list in contracts/entry-e29.md; real captures from offline runs on a development plan (loop, resample,
  greedy, single, budget 12 and 24) include log records with `check` and `locate` steps, the trace, and the curve.
