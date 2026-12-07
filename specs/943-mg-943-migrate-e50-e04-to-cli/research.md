# Research: E50 and E04 migration (MG-943)

Base: M1 D1-D9 and MG-942 R1 (`--root`, `--stage`), R8 (analysis_error), R12 (registered method seeds vs the
comparator), T005 (raw-table writer). Each decision below is a reversible lead decision of 2026-12-07.

## S1. E50 call order and stages

- Decision: the recorded call order is the old one: `--help`; `mgl diagnostics --list`; per error code in code order
  (stopping at MAX_CODES reachable codes): `--explain`, example validate, and when reachable the 24 song-candidate
  validates in sorted song order; then repairs item by item, arms A-D. The `seed` stage reads the recorded explain,
  applies the old rule (exit 0, example_kind "plan", non-empty example; `\xNN` unescaping; body = lines not starting
  with "MGL ", stripped of newlines; song text rstrip("\n") + "\n" + body + "\n") and writes the candidate files with
  the old names (safe(code)--origin.mgl, `[^A-Za-z0-9._-]+` -> `_`); it returns `{seedable, reason, files}`. The
  `reachable` stage reads the example validate (exit 0, 4 or 5; first diagnostic with severity "error"; code equal).
  Song-candidate drops and timeouts are applied by the full analysis from the recorded validates.
- Note: the old script writes every song candidate file before validating the example; the `seed` stage writes them at
  the same point, so the items/ folder is identical.

## S2. E50 repairer pin and taxonomy

- Decision: the pin is sha256 of each REPAIRER file under `--root` with CRLF replaced by LF (null when absent); mined
  codes from tests/r6/mgl/taxonomy/taxonomy.json `codes[].code` under `--root` (empty set when absent), exactly as
  before.

## S3. E50 statistics and raw table

- Decision: contrast() = mean of code means, `xstats::clusterMeanT(clusters)` one-sided greater, sign-test fallback on
  the code means when fallback_active or the t test gives a reason, `clusterBootstrapCi(clusters, mean, RESAMPLES,
  kBootstrapSeed)` interval and item mean; McNemar via `mcnemarExact(b, c)`; raw.json via the shared writer with
  preregistered RAW_LEVELS_HL plus test "permutation" and skipped ["aggregation"]. The cluster counts of every
  cluster bootstrap are returned in the envelope (`cluster_bootstraps`) for the runner's MG-721 gate (M1 H5).

## S4. E04 plan stage

- Decision: `--stage plan` reads the seed fixture, the genre list (sorted *.mgl under GENRES), and the recorded
  `corpus census` (missing local sources -> the old reason "MG-286 evidence absent from this checkout: ...") and `corpus
  read --kind cell` (records with source starting "mg286", plan_file and plan_sha256_ok, sorted by id; none -> "no
  accepted MG-286 plan"), and writes plan.json listing for each case its id, song, transform, level, seed and folder,
  and for each (song, transform) the negatives (source, id, against, file, related). The step list iterates plan.json.
- Rationale: corpus.py's missing_local_sources and load are replaced by MG-913's commands (D3 declared calls); the
  selection arithmetic moves to C++.
- Equivalence note: plan.json is a new run file; it is listed in the path map as a code-identity addition (section
  5.3), and every old run file stays byte-identical.

## S5. E04 studio-written files

- Decision: labels.json (written by `lab plant --labels-out`) is read by the full analysis from the run folder (cases/
  <id>/labels.json) for the targets; its sha256 is reported in the envelope's `inputs_read` so the manifest lists it; a
  path outside the run folder is refused. The step list's one control check reads only `occurrences` length.

## S6. E04 statistics

- Decision: recall rows via `clusterBootstrapCi(per-song flag lists, mean, RESAMPLES, kBootstrapSeed, 0.95, "<det>
  recall")`; AUC rows via `bootClusterIndexed` over the (label, score) units with the oracle's mid-rank AUC and the
  port's limits and effect row (the same pieces cluster_bootstrap_ci composes); Wilson via `wilson`; primary via
  `clusterMeanT([[v] ...], 0.8)` with the limit p rule (>= 2 values all equal); calibration Youden over sorted distinct
  scores with ties resolved by `>=` (last best kept), as before.

## S7. Keys read (condition 9/10)

| source | key | class | emitter |
|---|---|---|---|
| catalog | result.commands[].id | required | studio help envelope (cited at implementation) |
| `mgl diagnostics --list` | result.codes[].code, .severity | required; .stage optional (old `c.get("stage")`) | src/mgl/diagnostic_census.cpp (cited at implementation) |
| `--explain` | result.entry, entry.example_kind, entry.example | optional: example_kind/example absent -> not_seedable (old default kept) | src/mgl/diagnostic_census.cpp:745 |
| `mgl validate` | result.diagnostics[].severity, .code | required | src/cli/studio_mgl.cpp (cited at implementation) |
| | diagnostics[].fixes | optional: omitted when empty (src/cli/studio_mgl.cpp:75), old default [] | |
| | fixes[].edits[].start, .end, .replacement | required inside a fix (mgl::fixesToJson) | cited at implementation |
| `mgl repair` | result.errors_after, .outcome | required (src/cli/studio_mgl.cpp:289/318, output schema :413) | |
| | result.reply_sha256 | optional: omitted on the errors_before == 0 path (studio_mgl.cpp:288-292), old default None | studio_mgl.cpp:316 |
| labels.json | occurrences[].track, .start_tick, .end_tick | required per occurrence; occurrences optional (old default []) | src/analysis/transform_suite.cpp:487 |
| `lab detect` | result.matches[].bar, .source, .score; report.occurrences[].bar, .source, .track, .start_tick, .end_tick | matches and report required (src/evolution/lab_commands.cpp:400 and its report); score optional (old default 0.0; lab_commands.cpp:373 always writes it, so treated as required in the census unless a path omits it) | |
| `screen` | result.outcome, result.max_overlap | outcome required; max_overlap old `or 0.0` default kept (src/analysis/originality_screen.cpp:160) | |
| `corpus census|read` | as MG-913's contract | required | MG-913 |

## S8. E04 pre-run-row gap

- Finding (for the lead, not fixed here): the 2026-12-05 pre-run row requires refused plantings to be listed by song in
  the E04 result and counted as misses in a sensitivity view (denominator 672). The oracle excludes them only (ctx
  exclusion records). Adding the listing or the sensitivity view changes result.json, so it needs its own id (reserved
  MG-994..999 or a chore) before E04's run of record. The migration ports the old behaviour exactly.

## S9. E50 freeze sizing and oracle raises

- Decision: the migration does not touch freeze; E50's `size_entry(..., searches=False)` stays not_sized (McNemar
  without p_b and p_c), and freeze --check passes. A statistic that raises in the oracle gives the R8 record.

## S10. Inputs and oracle

- Decision: oracle = merge-base before each rewrite; old tests point at the export (load path only; E04's test is also
  loaded by E32's test for the folds, so the E32 old test keeps pointing at the E04 export of the same revision).
  E50 S: three dev songs (tests/fixtures/mgl/genres) placed as the SONGS folder of a planted root with the full code
  registry (so the 25-code minimum is reachable and the contrasts are compared), RESAMPLES 200 in test mode, plus a
  MAX_CODES 3 run for the too-few-codes path; E50 P: recordings of the old test's simulated outcomes; E04 D: dev songs on a planted root with a planted seed fixture, BRIEFS 2 songs, USE_TRANSFORMS 2,
  LEVELS [1, 2]; P: recordings of the old tests' simulated studio cases. Never the 24 R6-004 songs, never `--bin-root`.
