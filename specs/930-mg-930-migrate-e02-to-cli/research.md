# Research: E02 migration (MG-930) and the shared M1 design

The decisions D1-D9 are shared by the five M1 features (MG-930..MG-934); the other features refer to this file.
Each is a reversible lead decision of 2026-12-07.

## D1. Where the entry's C++ analysis command lives

- Decision: `mg_evidence entry describe --entry Exx` and `mg_evidence entry analyze --entry Exx --run DIR
  [--test-overrides FILE]`, code in tools/evidence/entries/ (entry.cpp, recorded.cpp, eNN.cpp).
- Rationale: the plan's input-file contract names "the entry's C++ analysis command"; mg_evidence already links mg_core
  (statistics, JSON, sha256) and owns the Python-compatible JSON writer (canonjson) the run files need; the
  orchestration groups (OA) move the runner into mg_evidence too, so `mg_evidence run` can call it in process later.
- Alternatives: a `studio lab entry` command (rejected: entry analyses are evidence tooling, not musical tools, and
  the studio catalog would carry 42 entry-specific commands); keeping the analysis in Python over `studio stats`
  (rejected: B1 needs a C++ source of constants and the owner asked for heavy logic in C++).

## D2. How the analysis knows which recorded call is which

- Decision: the step list writes `steps.json` in the run folder: `{schema: "mg.entry.steps/1", run_id, entry,
  context: {seeds, fallback_active, dry_run}, units: [...], calls: [{call, unit, arm, seed, step}]}`, where `call` is
  the MG-909 call number of the recorded listing. The analysis refuses steps.json whose run id differs from the
  listing's (`recorded.other_run`) or that is missing (`recorded.missing`).
- Rationale: keeps the Python control flow (branching on exit codes, loops) in Python as the plan requires for
  adaptive entries, while the C++ never parses argv.
- Alternatives: parse argv from the listing (rejected, fragile); one analysis call per step (kept only for entries
  whose next call depends on the analysis, none in M1: E06/E17/E29 branch on studio results, not on analysis output).

## D3. Row O10 with new studio calls

- Decision: the old calls keep their argv, order and count per unit; calls that replace Python computation
  (`mgl ablate`, `analyze form-score`, `lab perturb`, `lab control`, `lab seam-table`, `lab lock-cases`,
  `auto log --trace`) are declared in the entry's expected call plan; the MG-909 call-log check compares the run's
  listing against old-calls-plus-declared and reports extra, missing, reordered or changed.
- Rationale: O10's purpose is that no call silently changes; replacing Python with a studio call is the migration.

## D4. Statistics in process

- Decision: the entry analysis calls the mg_core statistics functions (experiment_stats.h) directly; it does not spawn
  `studio stats`.
- Rationale: these are the same functions the `studio stats` commands wrap (MG-899/901/902 parity on MG-721
  fixtures); in process avoids a recording per statistic and keeps the analysis a pure function of recorded files.
- Note: stats.py `raw_arm_rows`/`write_raw_table` (C13 raw table) is ported in entry.cpp if MG-904 has not already
  ported it when implementation starts (check `rawArmRows` in src/analysis/experiment_stats*).

## D5. Constants and overrides (B1)

- Decision: each eNN.cpp holds its registered constants in one table; `describe` prints them as canonical JSON
  (`mg.entry.describe/1`). `--test-overrides FILE` (JSON object of constant name to value) applies only names the
  table marks overridable, writes `overrides` into result.json and an `overrides` block into the run folder's manifest.json (test mode only), and is
  refused (exit 7, `entry.refused.overrides_registered`) when the run folder's manifest says registered mode; `mg_evidence
  result check` rejection of a result with `overrides` is added where that command lives (MG-915, G6) or, if absent at
  implementation, as `mg_evidence entry check-result` with a divergence note.

## D6. Oracle and old test (B2)

- Decision: oracle = merge-base revision before the script rewrite; `mg_evidence equiv export --old-rev REV --out
  DIR --path scripts/experiments` gives the old copy; tests/r6/eNN/test_eNN.py changes only its `ANALYSIS =` path to an
  export made by a small CTest fixture step (`EP.REPO` relative export folder under the build tree), no assertion edits.

## D7. Inputs for equivalence

- Decision: D = non-registered dev songs/plans (tests/fixtures/mgl/genres/*.mgl and similar) placed on a planted root
  at the paths the entry reads, dev seeds not on any registered list; S = generated cases from non-registered seeds;
  P = the old test's planted cases and planted recorded files; I = R6-004 intermediates only (no statistic). Runs via
  `mg_evidence equiv run --inputs dev|synthetic|planted --dev-bin` only; never `--bin-root`.

## D8. Python-compatible output

- Decision: run files are written with canonjson's Python writer (json.dumps indent=1, sort_keys, ensure_ascii,
  float repr) and the old `clean` rule (non-finite -> null); text written with LF as Python's write_text does on the
  same platform settings the runner uses.

## D9. Real-shaped fixtures (condition 9)

- Decision: each entry's test fixtures include recorded files captured from the slot's real studio on D inputs with a
  manifest (sha256 per file); a key-presence test lists every key the eNN.cpp reader reads and fails if no real
  capture contains it.

## E02-specific findings

- `mgl ablate` (MG-918) equals E02's rewrites byte for byte on dev plans (G3 report); its `not_applicable` maps to the
  old `not_ablatable` status in ablations.json (the analysis writes the old name).
- `analyze form-score` (MG-920) leaves brief token normalisation to the caller: the step list keeps the one-line
  `brief_order` (lowercase, trailing digits stripped, first-occurrence canon) and passes `--target`.
- The old `adherence` call stays (same argv) because O10 needs it and RT-C17-1 reads it; `key_met` uses the MG-923
  core rule in process instead of corpus.key_met (same rule, MG-923 FR-003).
- The swap file name stays `swap-<unit>.mid`, snapshot names `<stratum>-<unit>-<arm>-<seed>.mid`, so shortened argv
  are equal.
- `analysis_sha256` (ablations.json) and the runner's scripts hash change only because the code moved: code-identity
  fields for the path map (checklist 5.3).
