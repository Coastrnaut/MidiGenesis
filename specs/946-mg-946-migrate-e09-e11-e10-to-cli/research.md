# Research: E09, E11 and E10 migration (MG-946)

The shared M1 design D1-D9 (specs/930-mg-930-migrate-e02-to-cli/research.md) and MG-945 research Y8 (the M6 test
folder and the failing-verdict guard) apply unchanged. The decisions below (Z1-Z9) are the MG-946 specifics. Each is a
reversible lead decision of 2026-12-07.

## Z1. E09 call flow and analysis

- Decision: the step list makes the catalog check, copies the BRIEFS songs into `<run>/pool/` (argv input), then per
  seed one `lab rank --pool <run>/pool --ranker composite --compile-seed S` and per brief one `metrics --input SONG
  --seeds S`, recording each call with its seed and brief in steps.json; it never branches on reply content (the old
  loop makes every metrics call whatever the rank reply). The analysis computes composite cells, metric values,
  per-metric rows, per-metric.json, insensitivity, coverage, the ICC(1) with brief-cluster bootstrap (mg_core `icc1`,
  stats.py default resamples and seed), the sensitivity and the outcome.
- Per-metric seed SD: the within-brief mean square is summed in the old order (groups in brief order, values in seed
  order) so the float result and its 9-place rounding match; the per-metric ICC uses `icc1` with resamples 1 as today.
- Pinned (seed list handling): a test reads the call log and steps.json: one rank call per seed in SEEDS order, one
  metrics call per brief per seed, each with exactly that seed; insensitivity requires all SEEDS observed with one value.

## Z2. E11 on C28 and C29

- Decision: E11's tasks start only when C28 and C29 are on main and merged into the branch; the oracle is the first
  branch revision with both, before E11's rewrite (spec Clarifications). The step list makes exactly the calls of that
  revision's old script (catalog, per pool one `adherence` and four `lab rank` calls in RANKERS order in C28's pool
  form) and writes the pool argv files the C28 form needs. The C29 rule: a rank reply whose result has no
  `objectives` key gives `entry.validation.missing_key` (exit 5, the key and the recorded file); an empty list is kept.
- Pool list: `entry step --entry E11 --step pools --run DIR` writes `<run>/pools-plan.json` (id, song, seeds) from the
  constants (and overrides), so the step list does no seed arithmetic.
- prompt_attributes.json: the analysis reads only listed files; a test greps the run listing, every recorded argv and
  the step list for `prompt_attributes` and fails on a hit (C28 guarantees the rank command never opens it).
- Discordant: computed and reported exactly as today (0 by construction, descriptive); no rule change.

## Z3. E11 census details

- Decision: `cand_id` (candidate, else seed, else id, as a string), the `values` zip with the objective names, the
  sense map (more, less, target all `max`; any other sense: the old KeyError, which the new code reports as a run
  technical failure with the same unit class, condition 5), `non_dominated` over complete candidates with the old
  dominance test, `tau` over complete pairs through mg_core `kendallTauB` (NaN to null, 6 places), missingness and
  random expectation rounding (6 places), and the paper comparison over `sorted(FIGURES.items())`.
- FIGURES: the step list imports the optional research-owned `paper_figures.py` beside it (as the old script) and writes
  `figures` (or null) into steps.json; the analysis compares.

## Z4. E10 campaign configurations in C++

- Decision: `entry step --entry E10 --step campaigns --root DIR --run DIR` reads the sidecars (listed with sha256 in
  the step's output) and writes `<run>/campaigns/<arm>.json` byte-identical to the old (json.dumps indent 1, sort_keys,
  shared D8 writer): request title, preset via GENRE_PRESET, seed, tempo as float, key {tonic via TONIC, lowercase
  scale}, meter, form `name:bars` joined by commas; jobs in SONG_IDS-then-SEEDS order; the arm's evolution settings.
  A sidecar missing `key` (or another read field) is a run technical failure as the old KeyError (condition 5).
- Pinned (random-search arm budget equality): `describe` reports ARMS with expected evaluations (start 1, random 24,
  unguarded 24, guarded 24) and a test recomputes them from each written configuration (evaluations =
  population + generations x (population - survivors): start 1 + 0, random 24 + 0, campaigns 8 + 4 x (8 - 4) = 24),
  and that `generationsRun` of each job equals the arm's expected generations (0, 0, 4, 4) or is listed as a mismatch.

## Z5. E10 call flow, job files and analysis

- Decision: the step list makes the studio catalog and legacy `--help` checks, calls `entry step --step campaigns`,
  then per arm the legacy `campaign` call and per song and seed: if the job's result.json parses and best.mid exists,
  `ctx.keep_song` and the `adherence --score` call; it lists each job result.json with its sha256 in steps.json `jobs`
  (or `missing`). The analysis reads those listed files and the adherence replies and computes cells, events, shares,
  the Wilcoxon, Hodges-Lehmann with percentile bootstrap, McNemar, mean changes, flagged totals, raw.json, cells.json,
  coverage and outcome.
- Raw table: the C13 `raw_row` and `write_raw_table` port from MG-904 if present on main, else ported in the shared
  entry code (D4), byte-identical raw.json.
- Legacy help: the check is a substring test on the legacy help text (`campaign` and `--guard`); the text is recorded
  and the analysis repeats the test for the not_estimable record.

## Z6. Inputs and bounds

- E09 (S): development songs under main-01, main-02, main-03, main-15; SEEDS 31300000, 31300001.
- E11 (S): development songs under main-01, main-02 with committed test sidecars; POOL_SIZE 4; SEED_BASE 31400000.
- E10 (D): development songs under main-01..03 with the committed sidecars (genres from the frozen map); SEEDS
  31500000..31500002.
- P: the old tests' simulated studios (E09 brief-dominated, seed-dominated, constant, crashes, missing command; E11
  planted rankings incl. the C29 missing-objectives and empty-objectives cases and a non-compiling pool file; E10
  planted campaign results and adherence replies) as test-only planted studios in tests/evidence/entries/m6/shims/
  that both sides call.
- Old side: module-constant shims; new side `--test-overrides`. Not_run: missing predecessor. Never `--bin-root`,
  never registered mode.

## Z7. Sidecars as committed development fixtures

- Decision: tests/evidence/entries/m6/fixtures/sidecars/main-NN.targets.json, written once from each development
  song's header (tempo, metre, key, sections, a genre hint from the frozen map) and committed with a sha256 manifest;
  used by E11 and E10 on planted roots. They are development fixtures (class D), never R6-004 sidecars.

## Z8. Required versus optional keys (condition 10)

- Decision: classed from the emitters in the contract table; the implementing agent confirms each line at the
  merge-base (E11: at the C28/C29 revision). Preliminary: `lab rank` `result.objectives`, `result.ranking`,
  `result.missing_objectives` written on every success path (src/evolution/lab_commands.cpp:466-473): required (the
  old `res.get("objectives") or []` becomes exit 5 under C29; `missing_objectives` default `[]` becomes exit 5 on
  planted inputs only); `ranking.order[].id`, `.score`, `.values` written for every candidate (src/analysis/
  ranking.cpp:557-571), `score` and value entries may be null (kept as unknown); `metrics` `result.values` (src/cli/
  studio_album_export.cpp:434): required, null values kept; `adherence` `result.outcome`, `result.score_vs_plan`
  required by the output schema (src/cli/studio_adherence.cpp:85-93; src/analysis/brief_adherence.cpp:813, 843), field
  `pass` may be null (brief_adherence.cpp:378, kept as unknown); legacy job result.json `bestScore`, `generationsRun`,
  `flagged` written for every job (src/evolution/campaign.cpp:48-50): required, so the old `.get` defaults become exit
  5 on planted missing-key inputs only (declared difference).
- Plan text note: round7-plan.md names `studio stats association` and shared helpers; per D4 the analyses call the
  same mg_core functions in process, so no `studio stats` call is added (O10 would flag it).

## Z9. Old tests and B2

- tests/r6/e09, e11 and e10 change only `ANALYSIS =` to the exported oracle (E11: the C28/C29 oracle). The old e10
  test's bounded dry run reads two R6-004 songs; it stays as is (old test, unchanged assertions, existing behaviour),
  and no new test or equivalence run reads registered songs.
