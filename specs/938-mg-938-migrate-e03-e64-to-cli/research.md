# Research: E03 and E64 migration (MG-938)

The shared migration design D1-D9 of group M1 (specs/930-mg-930-migrate-e02-to-cli/research.md on
feat/mg-930-934-migration-wave1) applies unchanged: `mg_evidence entry describe|analyze|step`, steps.json, recorded-input
reader rules, declared new calls, in-process mg_core statistics, constants table with test-only overrides, merge-base
oracle with the old test's load path changed only, D/S/P/I inputs on planted roots, Python-compatible JSON, real
captures with key-presence tests. The items below are E03/E64-specific; each is a reversible lead decision of
2026-12-07.

## J1. E03 measures from recorded `smf dump --notes`

- Decision: after each observed export the step list makes one declared `studio smf dump --input <cell>/song.mid
  --notes` call. The analysis reads `notes` ([track, onset, pitch, duration, velocity, channel]), `tracks[].name`,
  `ppq` and `input.sha256` from the recorded dump. Dead zones compare `input.sha256` of adjacent levels per seed
  (sha256 equality is the old byte equality).
- Rationale: section 5.5 requires the analysis to read only listed recorded files of the same run; reading the realised
  .mid directly would bypass the listing. `smf dump` is the MG-917 port of smf.py's reader (byte-parity tested there).
- Alternatives: list the realised .mid files in the recorded listing as non-stdout inputs (rejected: MG-909 records
  stdout only); a C++ SMF reader in mg_evidence (rejected: duplicates src/midi and the MG-917 reader).

## J2. E03 plan edits from `studio plan set`

- Decision: per song, parameter and level one `plan set --input <song> --param P --value <num(level)> --probe --out
  <tmp>/<P>/<song>-<num(level)>/plan.mgl` call, and per interaction cell `plan set --param tension --value T --energy E
  --out <tmp>/cross/<song>-t<T>-e<E>/plan.mgl` (no probe, as edit_plan adds none for tension). `--probe` is passed for
  every parameter: the command itself adds the swing probe always and the velocity probe only without a drum track,
  exactly as edit_plan; the analysis takes the old `probe` flag from the recorded `probe_track` (non-null = true).
  The plan folders and file names stay the old ones, so the shortened export argv is unchanged.
- Rationale: MG-918 ports edit_plan with this probe rule (src/mgl/plan_rewrite.cpp); the old plan text is written once
  per arm and unit, as is the plan set call.
- Check: the equivalence run compares each plan.mgl byte for byte with the old edit (class I-safe: plan text only).

## J3. E03 numerics

- Decision: Spearman, mid-ranks, mean (stats.mean plain loop), median, Wilcoxon signed-rank, sign test, permutation
  test (default flips and seed), percentile bootstrap of the median (default resamples and seed, effect "median rho")
  and the MDE search over `powerWilcoxon(n, d, 0.05).power ^ 5` (bound 5.0, cached per n) come from mg_core
  experiment_stats. Python `round(x, 9)` and `round(x, 6)` use a decimal-correct rounding helper (pyRound6 exists;
  a general `pyRound(x, ndigits)` is added beside it in the entry common code if no shared one exists at
  implementation).
- Rationale: D4; these are the MG-899/901/902 ports validated on the MG-721 fixtures.

## J4. E64 step mode for decisions that pick the next call

- Decision: two `mg_evidence entry step --entry E64` steps: `perturbations` (after the recorded `metrics card --all`,
  writes perturbations.json from the card result before any arm, exactly as today) and `writer --song S` (after the
  identity's `analyze --all`, prints `observed`, `writer_moved` or the failure status; the step list runs the nine
  perturbation calls only on `observed`, as the old script does).
- Rationale: the old perturbation calls depend on a metric comparison (moved), which is analysis logic; the plan says
  such entries keep the loop in Python and call the C++ per step.

## J5. E64 writer identity and perturbations

- Decision: identity: declared `smf dump --input smf1/<name> --notes`, then the step list writes `{"notes": <dump
  notes>}` unchanged to `work/identity-notes.json` and calls `smf write --from work/identity-notes.json --like
  smf1/<name> --out work/writer-identity.mid`. Perturbations: `lab perturb --input smf1/<name> --kind displace|
  transpose-top|jitter --strength L --seed <20261203 + song number> --out work/<old kind>-<L>.mid` (old kind name
  `transpose` in the file name). `not_applicable` maps to the old cell status `not_applicable`; `moved` gives
  `notes_changed`.
- Rationale: MG-917/919 port smf.write(rebuild(...)) and the E64 perturbations with Python random.Random(seed) per cell.
- Check: written files compared byte for byte old vs new (kept songs, condition 5).

## J6. Equivalence inputs and bounds

- Decision: E03 uses D = the MG-894 ENERGY fixtures (tests/fixtures/mgl/energy/grid.mgl.in with ENERGY removed) and two
  non-registered dev plans (tests/fixtures/mgl/genres), planted under main-NN names on a planted root; S = synthetic
  plans filled from a template with a non-registered seed (7). E64 uses S only: synthetic plans from the same template
  generator (seeds 7 and 11), and P = planted cases on them. Both sides get the same overrides (SONGS to 2-3 planted
  ids, E03 SEEDS to 2 non-registered seeds and the grids reduced to 3 levels; E64 KINDS kept full on 2 songs): new
  side `--test-overrides`, old side the planted copy of the exported oracle bounded by line replacement as
  research.r6_e64 already does (old file in git never edited).
- Rationale: rows E03 (D, S) and E64 (S); bounded runs fit the 900 s CTest timeout.

## J7. Test files disjoint from M1/M2

- Decision: M3's tests live in tests/evidence/entries/m3/ (test_e03_e64.cpp program, fixtures, equiv cmake) and are
  registered from one include line; entry registrations add one line each to the shared entry table.
- Rationale: groups run in parallel on disjoint files; only one-line registration hunks can conflict.
