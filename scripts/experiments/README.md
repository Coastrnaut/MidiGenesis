# scripts/experiments

What this is: the Python experiment and paper-evidence pipeline, the one place where repository Python is allowed.
How to run it: run each script with `python -I <script>` from the repository root, as each row below describes; the
tests that use them run in the Release suite.

Python for the Round 6 experiments and paper evidence (owner's experiments exception: experiment code may stay
Python; repository tooling is C++). Standard library only; run every script with `python -I`.

| File | What it does |
|---|---|
| `run_experiment.py` | Runs one frozen experiment entry: `python -I scripts/experiments/run_experiment.py Exx [--dry-run] [--bin-root DIR]`. An entry's analysis lives in `eNN/analysis.py` beside it. |
| `evidence.py` | The unattended evidence pipeline (MG-786): `check` (the registry `evidence_registry.json` against the entry list), `registry --write`, `run-all [--dry-run] [--only Exx] [--rerun-all] [--jobs N] (--dev-bin DIR \| --bin-root DIR)`: every registered entry in dependency order through `run_experiment.py`, committed results reused on an exact reuse-key match. Tests: `governance.r6_pipeline_(plan\|order\|not_run\|reuse)`. Each run journals its stages (`journal.jsonl`) and `run-all --resume RUN-DIR` continues a stopped run from the last verified stage (MG-789, `governance.r6_journal_(atomic\|resume\|torn_record\|kill_points)`); `selfcheck RUN-DIR [--phase pre\|post\|all]` checks entry and fixture hashes, the build's `--version --json` fields, zero outbound connections, complete results and declared outputs, and run-all runs it before and after the entries (MG-790, `governance.r6_selfcheck_(preflight\|postflight\|planted)`); `bundle RUN-DIR` writes a deterministic `bundle.zip` whose content root ignores times, hosts and paths, `verify BUNDLE.zip` rechecks every hash (MG-791, `governance.r6_bundle_(canonical\|verify\|volatile_split)`); `cleanroom --reference BUNDLE (--candidate BUNDLE \| --commit SHA [--dev-bin DIR])` compares the content part of two bundles byte for byte (first differing offset per file; environment fields listed apart), and with `--commit` first rebuilds and reruns that commit in a fresh detached worktree under out/cleanroom/ that it removes afterwards (MG-795, `governance.r6_cleanroom_(compare\|planted_diff)`); `lineage write BUNDLE --tables LIST`, `lineage query ID` and `lineage check BUNDLE` write, print and verify one W3C PROV-JSON record per rendered table and inline number (table, render, result files, run, entry, fixture set, executables, seeds, command lines; every hash checked against the bundle) (MG-796, `governance.r6_lineage_(chain\|check\|prov_schema)`); `claims holm` and `claims table` adjust each claim family once with Holm over its preregistered members (unrun ones count with p = 1 and are named) and write the Paper v2 claim table (before status, targeting entries and after status by the frozen claim-table rules, round-level count against six) (MG-820, `governance.r6_(family_holm_once\|claim_table_rules\|claim_table_no_instrument_backing\|claim_table_weights)`). `tables [--root DIR] [--out DIR] [--family-table FILE]` renders the Results v2 tables: one marked Markdown fragment per table spec of evidence-release/table-specs/ and `numbers.md` with the inline numbers, from the result files, the experiments file and family-table.json, rounded half to even at each column's places, into evidence-release/tables/ and never docs/lab/paper/ (MG-821, `governance.r6_tables_(render\|deterministic\|all_outcomes)`). `reproduce --build-dir DIR` rebuilds every reported number on the evidence build: build check against the evidence-build record, every entry re-run with reuse off, claim table and tables re-rendered from the re-run results, every value compared with the committed one (exact, volatile ignored, timing listed); outcomes `reproduced`, `differs` (exit 5) and `wrong_build` (exit 5) (MG-823, `governance.r6_reproduce_(rebuilds\|planted_difference\|timing_tolerated\|wrong_build)`). `drift-check [--manuscript FILE] [--tables DIR]` compares every marked table region and inline number of the manuscript (read only) with the fragments rendered by `tables`, flags numerals typed by hand inside marked results sections and reports marker coverage; outcomes `clean` and `drift` (both exit 0), exit 3 for a missing manuscript, folder or fragment (MG-824, `governance.r6_drift_(clean\|planted\|unmarked)`). `wording [RESULT.md ...]` scans result.md files for null-result wording violations (MG-708, `governance.r6_null_wording`). |
| `freeze.py` | Reads the entries of docs/lab/round6/experiments-r6.md and keeps `frozen.json` (add-only): `--check`, `--write`; `--write` refuses a new underpowered entry (MG-705) and a new entry with a bad claim family, and regenerates the multiplicity registry `multiplicity_registry.json` (MG-709, see below). |
| `stats.py` | Statistics with the same results as `include/midigenesis/analysis/paired_stats.h`, plus power and MDE (`stats.py E-NN`). |
| `corpus.py` | The single reader of recorded LLM data (`corpus_sources.json`) and the source census; keeps the frozen prompt attribute sidecars `prompt_attributes.json` and `holdout_attributes.json`. `holdout unseal --from DIR` / `holdout verify` (MG-776): unseal the sealed R6-245 holdout into `tests/fixtures/r6/holdout/` only after the evidence build is recorded, and verify it (R6-061 exit codes). Tests: `governance.r6_holdout_(unsealed\|after_freeze)`. `taxonomy [--root DIR] [--json OUT] [--md OUT] [--check]` (MG-739): per-code MGL diagnostic counts of the recorded attempts (first vs repair turn, per provider), joined to the R6-169 registry, with the repair-turn removal rate; codes and locators only, a canary in a read field is refused; report tests/resources/generated/engineering/rounds/round6/mgl-error-taxonomy.md. Tests: `governance.r6_mgl_mine_diagnostics(_redaction)`. |
| `citations.py` | Offline citation integrity check of the paper. |
| `validity.py` | Validity fixtures (MG-725): constructed, labelled music-theory passages from the frozen docs/lab/engineering/rounds/round6/contracts/theory-definitions.md: `theory generate --split dev\|test --out DIR`, `theory write-manifest`, `theory check [--self-test]`, `theory check-definitions [--self-test]`. Tests: `governance.r6_theory_definitions_frozen`, `governance.r6_theory_fixtures_manifest`, `core.r6_theory_fixtures_load`. |
| `validity.py critique` | Critique validation set (MG-701): `critique capture --bin DIR` (authoring, once: `studio analyze --all` facts of the 24 R6-004 songs), `critique write`, `critique check`, `critique test`; 600 statements labelled by construction with the frozen template list `critique_templates.json`, written to tests/r6/critique/validation_set/ with a sha256 manifest. Test: `governance.r6_critique_validation_set`. |
| `studio.py` | Operator wrapper (MG-729): `python -I scripts/experiments/studio.py op plan\|run\|studio\|status\|verify\|replay\|report --session NAME ...` starts the runner and the studio CLI from one argv template table and records every child in `out/r6-operator/<session>/transcript.jsonl`. Reference: docs/lab/engineering/rounds/round6/operator/op-cli.md. Transcript version 1 (MG-737): hash chain with chain-head.txt, provenance fields, refusal of secret-like arguments, `op verify --chain --schema` against operator/schema/transcript.schema.json. Tests: `governance.r6_operator_wrapper_table`, `governance.r6_operator_wrapper_schema`, `governance.r6_operator_exit_codes`, `cli.r6_operator_wrapper_smoke`, `governance.r6_operator_transcript_(schema\|chain\|redaction)`. |
| `studio.py` client | Python studio client (MG-752): `from studio import Client, StudioError, api`; typed `api.<command>` wrappers generated from the live catalog (`studio.py client-api write\|check --bin DIR`), every call recorded in the operator transcript; `op new-experiment <name>` and `op freeze <name>` (integrity refusals, reproducibility lint recorded in prereg.lock.json); `run_experiment.py --entry docs/lab/experiments/<name>/prereg.md`. Reference: docs/lab/engineering/rounds/round6/operator/studio-client.md. Tests: `governance.r6_studio_client_(catalog\|schema)`, `governance.r6_experiment_(scaffold\|freeze\|script_lint)`, `cli.r6_studio_client_(smoke\|cli_parity)`, `cli.r6_operator_authored_replay`. |
| `evidence.py results` | Results registry (MG-679), in the same file as the pipeline: every experiment entry with weight, family, status and the recorded values of its result files, `results write`, `results check`, `results self-test`, `results test`; writes docs/lab/engineering/rounds/round6/results/registry.json and registry.md (the paper table). Test: `governance.r6_results_registry`. |
| `evidence.py release` | Paper v2 evidence pack assembly (MG-826): `release assemble (--bin-root DIR \| --dev-bin DIR \| --run RUN-DIR) [--reproduce-build DIR] [--manuscript FILE] [--studio EXE] [--out DIR]` runs, without a human step, the pipeline with reuse (or takes a finished run folder), verify, `claims holm` and `claims table`, `tables`, `lineage write`, `reproduce` (with a build), `cli-reference write`, `drift-check` and `citations.py`, and writes `release-manifest.json` (every registered entry with weight, family, raw, family and round-level Holm-adjusted p, outcome or not_run reason, reused or re-run; build facts, bundle roots, self-check, reproduce, E26, drift and citation summaries, output hashes) and `README.md` into evidence-release/; outcomes `assembled`, `assembled_with_findings`, `run_failed`; `of_record` only on the evidence build. `release check [--release DIR] [--bundle FILE]` gives `verified` or the named defects (`incomplete`, `hash_mismatch`, `selfcheck_failed`, `claim_status_mismatch`, `holm_mismatch`, `reproduce_differs`, and the pin defects below); drift, citations and claim statuses are findings, never defects. `release pins [--release DIR] [--commit SHA]` (chore C41, the certificate-B input-pin check, no manifest needed) checks every record that pins input sha256 values (`citation-integrity.json`): it names its `source_commit` (`no_source_commit`) and every pinned input verifies against the working tree or the tree of `--commit` as checked out (`stale_input`: regenerate the record at the candidate commit); exit 5 on a defect. Tests: `governance.r6_release_(complete\|verify\|reuse)`, `governance.r6_citations_source_pins`. |
| `evidence.py validity` | Validity results into the metric cards (MG-807): `validity write --studio EXE` folds the E41, E43 and E44 results, read only through the results registry, into card-results files under results/validity/ (with `index.json` naming each file's sha256 and source result), re-renders metric-cards/ with `midigenesis_ws studio metrics card --all --results ... --markdown ... --overwrite` and writes validity-summary.md; `validity check --studio EXE` gives `ok`, `broken` (citation chain) or `stale` (pages or summary differ from a regeneration); `validity summary-check` compares the summary counts with metric-cards/index.md. Tests: `governance.r6_validity_cards_cite_results`, `docs.r6_validity_summary`. |
| `evidence.py cli-reference` | The evidence pack's studio CLI reference (MG-754): `cli-reference write --program <midigenesis_ws>` renders docs/lab/engineering/rounds/round6/evidence-release/cli.md from `studio --help --json`; `check` ties it to every studio command the registry's studio steps and the experiment scripts' `ctx.studio(...)` calls use (a planted undocumented entry must be caught); `deterministic` regenerates twice and compares with the committed file. Regenerate it after a merge that changes the command table. Tests: `governance.r6_cli_reference_(complete\|deterministic)`. |
| `evidence.py build-freeze`, `build-check` | Evidence build freeze (MG-769): `build-freeze [--commit REV] [--check-only] [--rebuild]` checks the preconditions at the freeze commit (every ledger predecessor of MG-769 and every id of evidence-build-preconditions.json passed and an ancestor, both prompt-parser branches merged or excluded) and builds release, core-release and fp-fast-probe once from a detached worktree into `out/r6-evidence/<commit>/` of the main checkout, writing docs/lab/engineering/rounds/round6/evidence-build.json; run it through the build token. `build-freeze --rehearse [--rebuild]` runs the same build path without the precondition refusal into `out/r6-evidence-rehearsal/<commit>/` only and never writes a record. `build-check record|after-products|configurations` are the three governance checks (`pre_freeze` until the record exists). Tests: `governance.r6_evidence_build_(record\|after_products\|configurations)`. |

## Offline review experiments (MG-3605, review/)

`review/` holds the offline review and Morph experiment package of MG-3605 (moved here from `scripts/` by owner
decision 109): `experiment.py` (the entry `midigenesis experiment` starts), the review queue (`review_queue.py`,
`queue_store.py`, `queue_render.py`, `queue_evidence.py`, `register_queue.py`), calibration (`calibrate_queue.py`,
`calibration_status.py`, `recover_calibration.py`), chart and catalog review (`chart_review.py`, `catalog_review.py`,
`deliver_review.py`, `review_evidence.py`, `review_summary.py`, `review_audio.py`) and the Morph comparison
(`morph.py`, `morph_stdio.py`). `score_audit.py` (F15, MG-3622) recalculates the CHART and MIDI scores independently
of the product scorer and reports every disagreement. `card.py` (MG-3626, MG-3636) checks experiment target cards.
`accept.py` (F19, MG-3628) reproves one proposed pair in its own process from a contract file and gives strict pass,
retained reference, inconclusive or error; with `--keymap` (schema `mg.kit.keymap/1`) it applies owner decision 140:
notes moved onto keys the kit does not sound (`silent_new`) or has not probed (`needs_probe`) refuse unless an MG-3608
key receipt proves the cell. The build target `mg_offline_experiment` copies them beside the CLI. Their tests are
in `review/tests/`; `core.experiment_contract` runs `test_experiment.py`, and the other test files take the Release
binary folder as their first argument.

### The 17 review modules (MG-3618, F11)

Every module is standard-library Python 3.12; none needs a third-party package. "Copied" means the optional build
target `mg_offline_experiment` (src/CMakeLists.txt) copies the file beside the CLI; it is not installed by default, and
the four operator utilities it does not copy run from `scripts/experiments/review/` in a checkout. Run a command with
`python -I scripts/experiments/review/<module>.py --help`. `core.experiment_entry_points` runs every entry point from a
clean copy of this folder (help, no arguments, planted faults) and compares exit status, JSON and the last error line
with `review/tests/entry_points.expected.json`, recorded before any F11 extraction.

| Module | Entry | Copied | Imports from the package | Needs at run time |
|---|---|---|---|---|
| `experiment.py` | command; `midigenesis experiment` starts it | yes | review_queue | midigenesis.exe beside it |
| `review_queue.py` | command (queue runner) | yes | review_evidence; queue_store, queue_evidence, queue_render when used | midigenesis.exe, midigenesis_studio_core.exe; a renderer and ffmpeg only for audio checks |
| `queue_store.py` | library | yes | review_queue | none |
| `queue_render.py` | library | yes | review_queue, queue_evidence | a supplied renderer, only when rendering |
| `queue_evidence.py` | library | yes | review_audio, review_queue | none |
| `register_queue.py` | operator command | no | review_queue, queue_render, review_evidence, deliver_review | midigenesis.exe; the REAPER path is an argument and is never started by tests |
| `calibrate_queue.py` | operator command | no | review_queue, register_queue, queue_render, review_evidence, queue_evidence, review_audio | a supplied renderer |
| `calibration_status.py` | operator command | no | review_queue, review_evidence | none |
| `recover_calibration.py` | operator command | no | review_queue, queue_render, calibrate_queue | a supplied renderer |
| `chart_review.py` | command | yes | review_evidence, review_audio, review_summary | midigenesis.exe (including `chart-patch-profile`), midigenesis_studio_core.exe |
| `catalog_review.py` | command | yes | chart_review, review_evidence | midigenesis.exe |
| `deliver_review.py` | command | yes | catalog_review, chart_review, review_evidence | midigenesis.exe |
| `review_evidence.py` | command (evidence check) and the package's shared checks (`require`, `fingerprint`, `safe`) | yes | none | none |
| `review_summary.py` | library | yes | none | none |
| `review_audio.py` | library (reads supplied PCM windows) | yes | review_evidence | none (no rendering) |
| `morph.py` | command | yes | chart_review, review_evidence, catalog_review | midigenesis.exe |
| `morph_stdio.py` | stdio JSON-RPC server (schemas and argument checks in `midigenesis review-stdio`, MG-3698) | yes | deliver_review, morph, catalog_review, chart_review; experiment when asked | midigenesis.exe, midigenesis_mcp.exe |

Shared validation moves into the Qt-free core one rule set at a time, each in its own commit so it can be reverted
alone. Moved so far: the patch-profile check (`midigenesis chart-patch-profile`, test `cli.chart_patch_profile`),
which `chart_review.py` now calls; contract in specs/3618-mg-3618-mgchart-consolidate-core-and-python/. Hashing and sorted
JSON (`review_evidence.fingerprint`, `file_hash`, `bytes_hash`, `canonical`) run in one `mg_evidence review-serve`
process per Python process (tools/evidence/review_serve.cpp), so every module that hashes or writes JSON also needs
`mg_evidence` from `MG_BIN_DIR`, the `--bin-dir` folder or its own folder (the default build places it beside the CLI); this keeps
the package within `governance.r7_thin_wrappers`. The old
`scripts/*.py` paths have no shims: `governance.r6_no_python_tooling` allows Python only under `scripts/experiments/`.

The same process serves the experiment runner. `experiment.py`'s row helpers are its `rows.*` ops (MG-3696,
tools/evidence/experiment_rows.cpp), and the decisions of `experiment.run()` are its `runner.*` ops (MG-3697,
tools/evidence/experiment_runner.cpp; contract in specs/3697-mg-3697-experiment-runner-loop-cpp/contracts/). The
budget and deadlines, capacity waits, which choice runs when and with what time cap, the stop reasons, how a finished
comparison updates its row, the saves and checkpoints, and the ranking, verification and report all run in C++. `run()` is a
short step loop that does only the work those decisions name, in the old order:
- it reads the clock, the CPU counters, machine pressure and the cancel file;
- it writes the workspace files;
- it runs the comparisons on a thread pool;
- it calls the Python helpers that stay: the comparison through the review queue, acceptance, `card`, `coverage`,
  reproof, the audibility and keymap guards, the hand-off, `normalized`, `expand`, `entry`, `budget_for`,
  `wait_for_capacity` and the machine readings (MG-3699 moves the review modules).
Test doubles installed on the module (`q.Pressure`, `subprocess.run`, `compare`, `time`) still take effect, because the
loop looks every helper up on the module when it calls it. `core.experiment_runner_equiv` replays 22 scripted runs
recorded from the old loop byte for byte.

## Layout after Round 7 (MG-963..965)

The rows above describe the command forms; since Round 7 most of them are thin wrappers and the work is done by C++:

- Stays Python: the per-entry step scripts `eNN/analysis.py` (50..120 lines each, `governance.r7_experiment_scripts`),
  `stats.py` (the parity oracle, owner Q1 option A, until `governance.r6_stats_parity` covers every method),
  `theory_reference/` (the independent theory reference), `citations.py`, `corpus.py` (byte-identical, the E48 pin),
  the generated studio client region of `studio.py`, and the named residuals of
  tests/governance/portability/thin_wrappers_retained.txt (for example `evidence.py build-freeze` without `--check-only`,
  `release pins`, `results self-test|test` and `validity test`).
- Thin wrappers (same argv, stdout, stderr and exit, mg_evidence found through `--evidence-bin`, `MG_EVIDENCE`, the
  binary folder or the build trees): `run_experiment.py` forwards to `mg_evidence run` and `deviations|deviation-summary`
  (MG-963), `studio.py op <verb>` to `mg_evidence op` (MG-963), `evidence.py` to `mg_evidence registry|run-all|bundle|
  selfcheck|result wording|results|cards|lineage|claims|tables|cleanroom|reproduce|release|build` (MG-964).
  `evidence.py cli-reference` was replaced by the catalog page target
  (`mg_core_tests r6_studio_catalog_check cli_reference <cli.md> [--write]`, MG-916).
- Moved pieces: MIDI reading and writing to `midigenesis_ws studio smf` (MG-917), validity fixtures, critique set and
  paraphrase audit to `studio theory` and `studio validity` (MG-924..928), freeze check and write to
  `mg_evidence freeze` (MG-914), the corpus census, reader and taxonomy callers to `studio corpus` (MG-913), the
  statistics to `studio stats` (MG-903/909). Tests that compare against the old Python load it from a git export of
  the old revision (tests/r6/runner/oracle_runner.py, oracle_evidence.py), never from the slimmed files.
- Equivalence logs: docs/lab/engineering/rounds/round7/equivalence/ (runner-slim.md, evidence-slim.md, removal.md).

## Where the songs are (for listening in a DAW)

Every experiment run keeps every song it makes, in the repository's `out/` folder (gitignored, so nothing is committed
and earlier runs are never deleted): `out/experiments/E-NN/<run time, UTC>/songs/<arm>/<unit>_s<seed>.mid`. Beside
each `.mid` sits its source where one exists (`.mgl`, `.mgproj`, `.plan.json` or a `.project` folder), and
`songs/index.csv` lists every file with its experiment, arm, unit, seed, model, sha256 and the command that made it.
Each `.mid` is a standard type-1 MIDI file with one track per part: drag a single file, or the whole `songs` folder,
into the DAW's arrangement (Reaper, Ableton Live, Cubase, FL Studio, Logic and others import it as one track per
part; choose "import tempo" if the DAW asks). A recorded result's `manifest.json` names the songs folder and the
sha256 of its `index.csv`, not the MIDI itself. Analyses keep songs automatically when a studio call writes `--out
FILE.mid`; they can also use `ctx.song_path(arm, unit, seed)` and `ctx.keep_song(...)`.

The runner refuses a confirmatory method not marked validated in `validated_methods.json` (written by R6-127). It
records raw p only; Holm runs once, in the evidence pack (R6-090). Tests: `ctest --preset windows-msvc-release -R
"^governance\.r6_(runner|claim_table|stats_parity|corpus|critique_stored|citations)"`.

## stats.py and the paper's docs/lab/paper/exp/stats.py

`stats.py` started from a copy of the paper's `stats.py` (copied, never imported) and follows `paired_stats.h`:

| Function | paper stats.py | stats.py |
|---|---|---|
| `wilcoxon_signed_rank` | exact two-sided p by integer counts for every n | exact p from the doubled-rank distribution (as the C++) up to 300 non-zero pairs, corrected normal approximation above; one-sided p too; non-finite differences ignored |
| `bootstrap_ci` | `random.Random(seed)`, index percentiles | core RandomStream (xoshiro256**), quantile7 percentiles, `level` |
| `holm` | list of p | cells `(id, p or None)`, None = not run (p = 1); adjusted p and step-down rejection |
| `median` | middle value(s) | quantile7 at 0.5 (same values) |
| `mcnemar_exact` | two-sided | adds one-sided `alternative` |
| `spearman` | as is | also nan when the lengths differ |
| `e11/analysis.py` | E11 selection census (MG-782): 48 pools (24 R6-004 songs x seed blocks a, b of 32) ranked by `studio lab rank` with pareto, composite, chebyshev and sweep; top-pick pass value per ranker (plan-level `studio adherence`), discordant pools, missingness, Kendall tau-b, conflict diagnostic, composite top-3 non-dominated vs random; `not_estimable` with 192 coverage rows while the catalog has no `lab rank`. Optional `e11/paper_figures.py`. Test: `research.r6_e11`. |
| `e01/analysis.py` | E01 determinism census (MG-772): the 26 engine fixtures and 24 R6-004 songs x 3 seeds realised with `studio snapshot --seed --out` in release, a release repeat, core-release (`midigenesis_studio_core`) and fp-fast-probe; SMF sha256 identity rates, metric-value identity (`studio metrics`), mismatches by engine (track) and first differing event, RT-C20-1 environment perturbations (`ctx.studio(..., env=, cwd=, label=)`); writes `hashes-<configuration>.tsv` and `mismatches.json`. Test: `research.r6_e01`. |
| `e02/analysis.py` | E02 plan ablation suite (MG-783): each plan rewritten into flat, THEME-stripped and REGISTER-off ablations and a looped control (files with a sha256 manifest before the run), compile-checked (`studio reproduce`), realised (`studio snapshot`) and segmented from the notes only (per-channel bar vectors, checkerboard novelty, recurrence labels); S3 primary full minus flat on brief-level form adherence (exact one-sided Wilcoxon raw p, Hodges-Lehmann with bootstrap 95% interval, MDE), THEME/REGISTER secondaries, key and registry-metric TOST off-target rows (`studio adherence`, `studio metrics`), S1/S2 MG-286 plans through the R6-220 loader, RT-C15-1 and RT-C17-1 (notes swapped with `smf.write`); writes `ablations.json`, `realisations.json`, `pairs.json`, `offtarget.json`, `redteam.json`. Test: `research.r6_e02`. |
| `e07/analysis.py` | E07 MIDI export roundtrip census (MG-774): the 26 engine fixtures and 24 R6-004 songs (seed 20261203) exported with `studio export --format package` and the SMF re-imported with `studio snapshot --input FILE.mid --out`; method 1 exact event diff (notes, tempo map, metre map), method 2 onset/pitch F1; drop-report coverage (unreported differences decide the check), RT-C08-2; secondary export path for the songs and the accepted recorded plans (R6-220 loader, X8 plans first; `not_estimable` without the recorded sources); decompile path `not_estimable` (no studio decompile); writes `units.json` and `roundtrip-paths.json`; `DEVIATIONS` logs RP-169 U1. Test: `research.r6_e07`. |
| `smf.py` | A small Standard MIDI File reader and writer shared by the analyses: events per track, notes, tempo and metre maps, first differing event; `write` turns the read structure back into a file (E02 RT-C17-1, E64 perturbations). |
| `e46/analysis.py` | E46 performance scaling census (MG-802): two same-host censuses of `studio bench run --params {"grid": "full", "warmup": 2, "iterations": 30}` (35 cells x 6 stages plus engines, one process per census); least-squares ln/ln slopes of stage medians on note count (primary: pipeline, range over both censuses), stage shares, repeat ratios, engines, peak working set per invocation; void (`not_estimable`) on a missing or failed stage or cell; labelled single-process timings without load control; writes `cells.tsv` and `bench-census-N.json`; run outside ctest. Test: `research.r6_e46`. |
| `e56/analysis.py` | E56 descriptive re-analysis of the MG-286 recorded arms (MG-811): every accepted recorded plan (R6-220 loader, sha256-checked) realised with its cell seed (`studio snapshot`) and scored by `studio adherence` against the R6-220 sidecar (tempo and metre from plan_vs_brief, key from the notes-only realised key via `corpus.key_met`); prompt-level ITT and per-protocol pass rates per arm, within-provider pairings with Hodges-Lehmann and bootstrap 95% intervals, A4 re-derived with `studio lab critique-loop --mode a1`, integrity census and the X8 agreement (support / contrary); writes `cells.json`, `arms.json`, `x8.json`. Test: `research.r6_e56`. |
| `e43/analysis.py` | E43 known-groups and graded sensitivity (MG-800): `studio validity levels` per (song, seed) on the verified holdout (stratum H, primary: per song the mean direction-signed Spearman rho of the construct-declared metrics minus 0.8, one-sided exact Wilcoxon, Hodges-Lehmann shift) and the 24 main-set songs (stratum M, only when the regenerated levels equal the MG-717 frozen manifest); per-metric verdicts, permutation p with BH, known-groups AUC and Cliff's delta, violations, dead zones, leakage, constant and random control metrics (one that holds voids the test); the holdout folder is a parameter (tests pass a synthetic stand-in); writes `songs.json`, `metrics.json`, `levels-manifest-h.json`. Test: `research.r6_e43`. |
| `e57/analysis.py` | E57 LLM plan vs the parser-only route (MG-812): accepted recorded plans realised with their cell seeds next to the stand-ins P-text, P-hint and A0-A3 (`studio lab arm`) at the same prompts and seeds; realised key (notes only), tempo and metre read once with `studio adherence` and judged against the R6-220 sidecar (corpus.key_met); realised-key satisfaction with Wilson 95% intervals and discordant counts per provider and seed (ITT and per protocol), shuffled-brief control, random valid-plan baseline (grammar-export sampler, `studio reproduce` compile check), key-miss classes, stand-in genre, X8 rows (P-hint parsed key = P-text decisive); writes `realisations.json`, `comparisons.json`, `controls.json`, `x8.json`. Test: `research.r6_e57`. |
| `e58/analysis.py` | E58 recorded-plan re-analysis (MG-813): every accepted recorded plan (R6-220 loader, plan sha256 checked) realised with its cell seed (`studio snapshot`) and compared with the recorded midi_sha256, mismatches classified by cause ((a) CADENCE, (b) ENERGY/DENSITY; (c), (d) not testable); grammar-export keyword use per arm; repair funnel per arm over all cells; five engine seeds per plan (`studio metrics`, `studio adherence`) split into prompt, plan-residual and seed variance shares per provider; Claude and local never pooled; writes `drift-causes.json`, `constructs.json`, `funnel.json`, `variance.json`. Test: `research.r6_e58`. |
| `e60/analysis.py`, `e60/cases.json` | E60 stale-base refusal census (MG-816): the frozen 120 planted edit cases (8 R6-004 songs x control, stale-but-non-conflicting, stale-conflicting x 5, order seeded per workspace; cases.json is checked against `make_cases()`); one workspace per song via `ctx.workspace_import` (`midigenesis_ws import`, a `setup` attempt); per case `studio info`, `studio snapshot --out`, `studio edit apply --base-revision`; refusal and commit rates per class reported as the documented property of the workspace service; contrary on a stale commit or a refused control; writes `cases-result.json` and a copy of `cases.json`. Test: `research.r6_e60`. |
| `e29/analysis.py` | E29 loop vs one-shot best-of-N (MG-787): per R6-004 brief x seed a fresh workspace and the arms through `studio auto run` (loop L, resample R, greedy G, single S; O = 12 single runs at seeds s..s+11; L to 24 evaluations for the stop rules), evaluations read from `studio auto log`; anytime AUC of the best-so-far note-level share (`brief.key`, `chord_fit.*`) over evaluations 1-12, L minus O (exact one-sided Wilcoxon raw p, Hodges-Lehmann with bootstrap 95% interval, MDE); seed-sensitivity census k (k < 5: not testable on this fixture set); secondaries (end-of-budget rates, L-R/L-G/L-S and the McNemar test as id-keyed raw p (Holm in R6-090), guards without the seam ids the loop reads, fault counts, stop-rule table with 10% rerun census, 48 failed-constraint cases with by_construction labels, recorded-plan stratum ITT/per protocol); writes `traces.jsonl`, `anytime-curves.json`, `stop-rules.json`, `repair-vs-resample.json`, `objective-seam-ids.json` and keeps each run's exported song (`studio export --branch`, listening only). Tests: `research.r6_e29`, `research.r6_e29_dry_run`. |
| `e31/analysis.py` | E31 album coherence (MG-788): 24 album briefs derived from the R6-004 songs (album i = songs i..i+5, wrapping) x 3 seeds; arm A `studio auto album`, arms B (shared bible) and C (widest valid bible) built with `studio album create` and `album add-track`; order percentiles (`album arc --order-profile classic-v1`, A's sequence percentile from `auto log`), conformance (`album relations`, `album duplicates`), primary A minus B held-out link rate over chance from `studio album links` (not in the build yet: primary `not_estimable` with the blocker reason); albums with main-02+03 or main-13+15 out of the primary, in a sensitivity analysis; writes `albums.json`, `conformance.json`, `orders.json`; keeps every song. Test: `research.r6_e31`. |
| `e03/analysis.py` | E03 parameter adherence (MG-784): each R6-004 song's plan edited to set density (track DENSITY), energy (section ENERGY), TENSION (section TENSION), drum velocity (`PARAM velocity`, probe drum track when a song has none) or swing (probe `groove_swing_riff` track) to 11 levels, realised with `studio export --format mid --seed` (3 seeds) and measured from the MIDI; per-song Spearman rho, one-sided Wilcoxon of rho - 0.9 per parameter, entry p the largest of five; dead zones, permutation secondaries, TENSION x ENERGY interaction; writes `per-song.json`. Test: `research.r6_e03`. |
| `e64/analysis.py` | E64 metric null control and graded perturbations (MG-818): the 24 R6-004 songs scored with `studio analyze --all`; null control = project round trip (`studio export --format mgproj`) against the song and SMF round trip (export, re-import, export) against the first SMF (plan text -> SMF format loss described, not counted); writer identity, then 3 kinds (displace, transpose top voice, jitter) x 3 strengths written with `smf.write`; format loss only on the plan -> SMF crossing (value unknown, or the metric card names the chord map or section plan; card list written to `perturbations.json` before any arm runs), every other move a violation (research ruling 2026-12-06); primary metrics with a null-control violation, secondaries monotone share and Spearman per expected metric, unexpected movers; writes `perturbations.json` (frozen before the arms) and `cells.json`. Test: `research.r6_e64`. |
| `e35/analysis.py` | E35 schema fuzz rejection census (MG-794): every tool of the R6-113 census (`studio toolsafety audit`) fuzzed on the paths it is exposed on (MCP, in-app) by one `studio toolsafety fuzz --tools all --per-tool 200 --seed S` call (MG-698 independent oracle); false-accept rate with Wilson 95% interval and rule of three, false-reject rate, per class and per path tables, path disagreements, counterexamples; contrary on any false pass, extra-field accept or crash; writes `per-class.json`, `counterexamples.json`, `coverage.json`. Test: `research.r6_e35`. |
| `e42/analysis.py` | E42 brief-paraphrase robustness check (MG-799): the 24 R6-004 briefs and their 240 frozen MG-713 paraphrases (set checked against its manifest) through the offline parser on the MG-716 plan path (`studio song create --until generate --plan-out`, fields read with the validity.py MG-716 helpers); explicit-field agreement with a brief-cluster bootstrap 95% interval against the frozen 0.90 threshold (support / null / contrary), per-field and per-class agreement, silent defaults, parse failures; a labelled mock pipeline check on main-01, never analysed; writes `pairs.json`, `agreement.json`. Test: `research.r6_e42`. |
| `e63/analysis.py` | E63 parser-only route on held-out phrasings (MG-817): P-text (`studio lab arm`, prompt text only) at three seeds on the committed held-out prompts P031..P040, the sealed briefs of the verified holdout (the folder is a parameter; tests pass a synthetic stand-in) and the tuning prompts; each realisation read once with the E57 `realised` helper and judged against the attributes its own text states (hint-only attributes never scored); primary held-out minus tuning with a within-set percentile bootstrap lower bound against -0.15; secondaries: matched minus deranged (Wilcoxon, Hodges-Lehmann), per-source differences, Holm step-down flags, per-attribute Wilson coverage, key and tempo miss classes, E57 seed-2026 check; writes `prompts.json`, `derangement.json`. Test: `research.r6_e63`. |
| `e65/analysis.py` | E65 preset check (MG-819): the 24 R6-004 sidecars re-targeted to every non-default preset (`hints.genre` only; preset list and default from the realisation result) realised offline with `studio song create --until generate --seed 20261203 --out --plan-out` and scored with `studio adherence`; primary silent fallbacks (used preset differs, not announced), per-preset pass rate, announced fallbacks, presets below the default; writes `per-preset.json`; `not_estimable` while the catalog has no `song create`. Test: `research.r6_e65`. |
| `e26/analysis.py` | E26 end-to-end rerun reproducibility (MG-825): three complete `evidence.py run-all --rerun-all` arms (A in the checkout on the evidence build, A_repeat in the same build tree, B in a clean-room worktree with a fresh Release build), each bundled; pairs A-B and A-A_repeat compared with the clean-room comparison (census of every content file, identity rate over the union of content paths, each mismatch with entry, stage and offset; environment differences by field only); positive control: a token file planted into two copies of arm A's run folder must be the only difference; `census.json`; no p-value. Test: `research.r6_e26`. |
| `e39/analysis.py` | E39 specification curve (MG-822): the members of the claim-reason families of the frozen multiplicity registry, each source's per-unit raw table (`results/E-NN/raw.json`, `mg.multiverse.raw/1`, sha256 in the source manifest's `raw_tables`) re-analysed with `stats.specification_curve` over the six frozen dimensions (216 specifications per primary; `first_seed` and `cluster_percentile` added by D1); planted robust and fragile controls in `tests/r6/e39/controls/` first (a mislabel voids the run); per primary the same-sign share and label, curves/ENN.json and .svg; a source without a raw table is `not_run` in E39 with the reason; no p-value in the result, the Holm-adjusted p copied read-only to `frozen-beside.json`. Test: `research.r6_e39`. |
| `e59/analysis.py` | E59 trivial-generator contrast (MG-815): the 24 R6-004 songs realised with `studio snapshot --seed 20261203`, three trivial generators written here as SMF at each song's length, tempo and metre (constant chord, diatonic arpeggio loop, uniform random notes; seeds 20261203-05; `controls.json` with sha256 before any score) and the accepted recorded plans per provider (R6-220 loader), every file scored with `studio analyze --all --input FILE.mid` (the legacy MIDI import); primary composite AUC per generator against 0.75 (within-set bootstrap, intersection-union raw p), per-metric AUC table in `per-metric.json` (directions from `metrics card --all`); headline list fixed by the research ruling of 2026-12-06 (composite plus 10 manuscript metrics; a metric unknown after import stays `not_estimable` with its count); prompt-cluster counts named when not 30; the AUC = 0.5 permutation reported as not computed; `not_estimable` while `studio analyze` reports no composite (never computed by the analysis). Test: `research.r6_e59`. |
| `e04/analysis.py` | E04 detector calibration (MG-770): 672 planted cases (24 R6-004 songs x 7 transforms x 4 levels, frozen seeds) via `studio lab plant`, each through `studio lab detect` (motif finder, development detector) and `studio screen`; 504 negatives from three sources (other R6-004 song, genre-preset plan, MG-286 plan via the corpus loader); mean per-song recall against 0.8 (cluster-level t, raw p, song-cluster bootstrap), recall by type, false-positive rates without and with the related-by-construction pairs (research/paper 2f4ad7b85), AUC, calibrated threshold on frozen folds; `cases.json`. Contrast entry: refused `not_run: method_not_validated` until MG-721. Test: `research.r6_e04`. |
| `e05/analysis.py` | E05 validator error rates (MG-771): 900 labelled items from seeded edits of the 24 R6-004 songs (12 invalid and 6 valid-but-unusual classes x 50; rules in specs/771-*/contracts/e05-classes.md, items.json), each through `studio plan lint` and each invalid item through `studio plan apply --replace --dry-run`; false-pass rate (Wilson, raw one-sided exact binomial p against 0.05, MDE), false rejects, per-class rates, internal-error rejects and patch-path visibility in `per-class.json`. Contrast entry: refused `not_run: method_not_validated` until MG-721. Test: `research.r6_e05`. |
| `e08/analysis.py` | E08 kill-and-recover (MG-773): 1,000 scripted histories on fresh workspaces (imported from a frozen song with the runner's `workspace_import`, the catalog's `{project}` setup), one write (commit, draft commit or merge) stopped per history at a moment uniform in time (call timeout = process kill), reopen and read back every accepted revision; loss rate (Wilson, raw one-sided exact binomial p against 0.01, rule of three), recovery time, partial-write detection and missed kills in `histories.json`. Autosave and promote are not scriptable (logged deviation). Contrast entry: refused `not_run: method_not_validated` until MG-721. Test: `research.r6_e08`. |
| `e09/analysis.py` | E09 seed variance (MG-780): the 24 R6-004 plans x 20 seeds (20261203 + k); composite per seed from `studio lab rank --ranker composite --compile-seed S` on a pool of the 24 plans, every metric from `studio metrics --seeds S`; composite ICC(1) with a brief-cluster bootstrap interval (`stats.icc1`), per-metric ICC and seed SD in `per-metric.json`, seed-insensitive briefs, sensitivity without main-03 and main-15 (related by construction); `not_estimable` while the catalog has no `lab rank` or `metrics`. Test: `research.r6_e09`. |
| `e10/analysis.py` | E10 composite exploitation probe (MG-781): the 24 R6-004 songs x 3 seeds searched by four arms of the legacy `midigenesis campaign` (`Context.legacy`; start, random search with generations 0, unguarded `--guard off` and guarded `--guard on` campaigns, 24 evaluations each), request from the sidecar and a frozen genre-to-preset map; adherence pass rate from `studio adherence` (`score_vs_plan` verdicts); exploit event = composite up and pass rate down against start; per-song share unguarded minus random (one-sided exact Wilcoxon, Hodges-Lehmann with percentile bootstrap CI), guarded secondaries (Wilcoxon, exact McNemar); `cells.json`; `not_estimable` without `--guard` or `adherence`. Test: `research.r6_e10`. |
| `e06/analysis.py`, `e06/cases.json` | E06 edit contracts under several principals (MG-775): the frozen 990 pairs (cases.json is checked against `make_cases()`): adjacent locks on (the primary, 150 per principal), adjacent locks off, disjoint (the check), overlapping and RT-C07-2; one fresh workspace per pair via `ctx.workspace_import`; the person adds a two-bar region lock (`studio lock add`; locks off: removed again with `--allow-lock-override`); the other principal makes a concurrent change, then the case principal proposes against the current head: CLI `studio edit apply`, MCP `midigenesis_ws_mcp` song.read, song.propose, song.promote preview and apply (runner `ctx.mcp`, grants `--grant-propose --grant-merge main`); read-back of both changes and the locked notes; adjacent false-refusal rate against 0.10 (one-sided exact binomial, Wilson), disjoint check, lost-change census, secondaries; writes `cases-result.json` and a copy of `cases.json`. Test: `research.r6_e06`. |
| `e13/analysis.py` | E13 telemetry census (MG-778): cap-hit, refusal, malformed-reply and stop-reason tables per provider and call class from the R6-220 loader only, per-source parity with its census, RT-C12-1, cost table and `studio audit export` field completeness on `tests/fixtures/r6/e13/mock-session-audit.json`. Optional `e13/paper_figures.py` (`FIGURES`) for the paper comparison. Tests: `research.r6_e13`, `research.r6_e13_loader_parity`. |
| `e14/analysis.py` | E14 mocked provider fault grid (MG-777): 7 faults x 3 retry policies, one R6-032 fault schedule per fault, each cell run through the catalogued provider command of `midigenesis_ws studio` with `--provider mock:<schedule>` (1 run + 10 determinism repeats) and compared with the frozen table in `specs/777-mg-777-e14-mocked-provider-fault-grid/contracts/e14-grid.md`; `not_estimable` with 21 coverage rows while no catalogued command reaches a provider. Mocks only. Test: `research.r6_e14`. |
| `e15/analysis.py` | E15 canary egress test (MG-779): a canary per unit (`MGCANARY` + 16 hex from seed and unit) in canary copies of the 24 R6-004 songs (every catalogued command) and briefs (`studio song create` offline and with `--provider mock:`), every call through `ctx.studio(..., poll=True)`; primary endpoints owned + canary egress, secondaries poll coverage, network counters, mock payload categories, transcript content. The runner's endpoint poller (`poll_process`, `endpoint_rows`) samples the IP Helper owner-pid TCP/UDP tables (what `Get-NetTCPConnection`/`Get-NetUDPEndpoint -OwningProcess` report) every 100 ms, out of process, no administrator rights. Test: `research.r6_e15`. |
| `e36/analysis.py` | E36 tool-safety enforcement census (MG-797): `studio toolsafety audit`, `propose-only --role all` and `limits` at seeds 20261203..05 on scripted mocks; violation count and rate over distinct (role, script) cases, every role with tools probed, false trips on benign scripts, seed determinism; void (`not_estimable`) on an excluded call, a non-mock report or an unprobed role; writes `cases.json`. Test: `research.r6_e36`. |
| `e41/analysis.py` | E41 metamorphic census (MG-798): `studio validity metamorphic` over every metric and relation at 1,000 cases (seed 20261203) with shrunk counterexamples, the canary negative control and the MG-715 engine, analyzer and export verdict tables (sha256 pinned); share of declared pairs that hold, rule-of-three detectable rate; void on a skipped metric or an unflagged canary; writes `pairs.json`. Test: `research.r6_e41`. |
| `e44/analysis.py` | E44 effective number of metrics (MG-801): `studio validity matrix` for the 24 R6-004 songs at seeds 20261203..07 (120 untouched realisations); participation ratio of the Spearman matrix with a song-cluster bootstrap (10,000) through an exact fast ratio kept equal to the toolkit, duplicated-metric control (void when it does not cluster), column-shuffle null, eigenvalue profile, clusters, partners, per-seed stability, recorded-plan stratum apart; writes `realisations.json`, `matrix.json`. Test: `research.r6_e44`. |
| `e49/analysis.py` | E49 MGL grammar-fuzz census (MG-805): `studio mgl fuzz` arms (grammar derivations and invalid mutants, MG-166 byte mutants, uniform ablation) run over successive seeds from 20261203 to 20,000 cases each, and `studio mgl roundtrip` P1..P5 on every seed document; bounded-failure rate of arms 1-3 with the rule-of-three bound; contrary on any crash, timeout, unbounded diagnostic, rejected grammar sentence or non-idempotent format. Test: `research.r6_e49`. |
| `e50/analysis.py` | E50 diagnostic information and fix effectiveness (MG-806): items seeded from the diagnostic registry's MGL examples (alone and appended to each R6-004 song), one offline repair turn per `--info code|locator|hint|fix` arm on the mock mechanical repairer; per-code C minus B with `cluster_mean_t` and the code-cluster bootstrap; writes `per-code.json`. Test: `research.r6_e50`. |
| `e17/analysis.py` | E17 seam baseline (MG-785, pre-built): the 24 R6-004 plans x seeds 20261203..07 x engine modes default/boundary-aware through the MG-891 route (`studio_route`: `studio snapshot` unhumanised to SMF, `studio analyze --all` seams block); primary PAC/IAC/HC rate per boundary (undefined = 0), exact one-sided Wilcoxon, HL + bootstrap CI; rulings B1 (definability, defined-only, bounds), B3, M4a (assertions, note identity), M6 secondaries and TOST rows, related-pairs sensitivity, MG-766-off check, `sep1_missing` refusal and the exploratory transition secondary (set hash, DiD, no p). `not_estimable: studio_route_missing` until MG-891; run of record after MG-769 and MG-890. Test: `research.r6_e17` (simulated CLI only). |
| new | - | `RandomStream`, `quantile7`, `mean`, `rank_biserial`, `bootstrap_rank_biserial`, `spearman_bootstrap_ci`, `bh` and `adjust_families` (MG-709) |

Published worked examples the C++ reference is checked against (`core.r6_stats_parity_reference`, fixtures in
tests/r6/runner/fixtures/): Wilcoxon one-sided paired test on the Hollander and Wolfe depression data (V = 40,
p = 0.01953); exact Wilcoxon critical values for n = 10 (0.05 -> 10, 0.025 -> 8, 0.01 -> 5, 0.005 -> 3); the
Holm-Bonferroni example p = 0.01, 0.04, 0.03, 0.005 at alpha 0.05 (H1 and H4 rejected); quantile type 7 of 1..10
(Hyndman and Fan 1996, doi:10.2307/2684934: 1, 3.25, 5.5, 7.75, 10); Wilson intervals of Newcombe 1998 Table I
(81/263 -> 0.2553-0.3662, 15/148 -> 0.0624-0.1605, 0/20 -> 0-0.1611, 1/29 -> 0.0061-0.1718).
`governance.r6_stats_parity` checks that stats.py equals the C++ values.

## Multiplicity registry (MG-709)

`freeze.py --write` builds `multiplicity_registry.json` from the entries' fields (weight, family, moves, methods,
fallback, support predicate); it is generated, never hand-edited, and its sha256 sits in `frozen.json` beside the entry
hashes. One confirmatory family per claim reason (`Cxx-Rn`, Holm at alpha 0.05) holds the primary (`Exx.primary`) of
every contrast entry that names the reason; each contrast entry also gets one exploratory family (`Exx:exploratory`,
Benjamini-Hochberg at q 0.05) for its secondaries (`Exx.secondary.<id>`), which never back a reason. Census, check,
by_construction and reanalysis entries have no key. A new entry is refused at freeze when it is a contrast without a
family, its family is not a `Cxx-Rn` id or not among its moves, a non-contrast entry has a family, or its support
predicate names more than one p-value. `--check` (and the runner, before any analysis) refuses a registry that differs
from the regenerated one, or whose hash differs from the recorded one with no deviation entry
`{date, reason, old, new}` (added by hand by the lead in the amendment window) naming it.

The runner records raw p only: a result with a p-value outside `primary.p_raw` and `secondaries[i].p_raw`, a primary
with more than one p, a secondary p without an id, a p in an entry without a registry key, or any key naming an
adjustment (`holm`, `adjust`, `fdr`, `q_value`) is `not_run` (exit 5). Adjustment runs once, in R6-090:
`stats.adjust_families(registry, {key: p or None})` applies `stats.holm` to each confirmatory family (a member without
a result counts as p = 1 and is listed as not run) and `stats.bh` to each exploratory family. These are the package's
only Holm and BH. Tests: `governance.r6_multiplicity_registry`, `governance.r6_multiplicity_unregistered_refused`,
`governance.r6_multiplicity_claim_families` (the ctest writes its self-test record under the MG-709 evidence folder;
scripts here never read it).

## Effect sizes (MG-710)

Every effect is returned as a row: `effect`, `estimate`, `interval` (two-sided, equal tails), `level`, `method`,
`n_units`, `n_clusters` and `zeros` (zero differences), plus method fields. `percentile_bootstrap_ci(units, stat)` and
`cluster_bootstrap_ci(clusters, stat)` (clusters such as briefs, songs, workspaces or albums drawn with replacement,
then units inside each drawn cluster) use the package's one resampling routine `_draw` (the same draws as
`bootstrap_ci`, so the C++ parity holds); defaults 10,000 resamples, seed 20261203, level 0.95. Effects:
`hodges_lehmann` (paired, Walsh averages, zeros kept and counted), `hodges_lehmann_two_sample`, `rank_biserial_row`
(zeros dropped as in the test and counted beside the value), `risk_difference` (Newcombe hybrid score, 1998 method
10), `paired_risk_difference` (Newcombe 1998 paired score, method 8: plain phi; id `newcombe_paired_score`),
`paired_risk_difference_m10` (method 10: phi numerator max(ad - bc - n/2, 0) when ad > bc), `mcnemar_odds_ratio`
(b / c with the Clopper-Pearson interval of b / (b + c)), `spearman_row`, `kendall_row`, `icc1` (one-way ANOVA, n0
for unbalanced clusters, between and within components). `bca_ci` is a sensitivity figure only; BCa and the Newcombe
intervals are not validated method ids. Test: `governance.r6_stats_effects` (published values in
`tests/r6/stats/effects_reference.json`: Newcombe 1998 Table II, the paired Table III rows of methods 8 and 10, Shrout
and Fleiss 1979 ICC(1,1)).

## Equivalence and null wording (MG-708)

A contrast entry's null branch (`Back to the paper if null`) declares its equivalence margin as `margin <number>`, in
the unit of the primary estimate; `freeze.py --write` refuses a new contrast entry whose null branch (not `n/a`) names
none. Recorded entries are not re-judged: their result.md says `margin: not declared` and is never labelled equivalent.
`stats.py` gives `tost_paired` (one-sided Wilcoxon tests on d + m and d - m with the exact Hodges-Lehmann 90% interval
from `hl_exact_interval`), `tost_proportions` and `tost_paired_proportions` (Newcombe 90% intervals; paired
method 8 unless `newcombe_method=10`) and `tost_correlation` (Fisher z; Bonett-Wright standard error for Spearman). Each returns one of four outcomes:
`difference`, `equivalent within +/-m`, `difference but within margin`, `inconclusive`. The runner's result.md names the
margin next to the MDE and an `Equivalence:` line when the analysis returns an `equivalence` block.
`run_experiment.wording_problems` is the wording guard: `no effect`, `no difference`, `did not change` and `same as` need
`equivalent within` in the same paragraph, `significant` needs `adjusted p` and a `Cxx-Rn` id there, and a null names
its margin and MDE; the quoted `Back to the paper: "..."` line is exempt. The runner records any violation of its own
result.md in deviations.md. `python -I scripts/experiments/evidence.py wording [result.md ...]` scans the given files
(default: every result.md under the results folder) and exits 0, 5 on a violation, 3 on an unreadable file. Tests:
`governance.r6_stats_tost`, `governance.r6_null_wording`.

## Power and minimum detectable effect (MG-705)

The power section at the end of `stats.py` sizes an entry before its run: `python -I scripts/experiments/stats.py E05
[--json]` prints the kind (census, precision-only, Wilcoxon signed-rank, sign test, McNemar, or not_sized), n, alpha,
effect d with the probability of a positive difference, the power with its Monte Carlo SE (10,000 replications, seed
20261203), the n for power 0.8 and the MDE. It also gives Wilson, Newcombe, Spearman and TOST figures, the cluster
design effect 1 + (m - 1) ICC (ICC 0.3 by default) and the Gelman-Carlin design analysis (`retrodesign`: power, type S,
type M). Every figure calls the package's own tests. `freeze.py --write` refuses a new entry with power below 0.8 unless
it is labelled `precision-only` with a target half-width. `governance.r6_stats_power` checks the values against
`tests/r6/stats/power_reference.json`, written by the separate script `tests/r6/stats/power_reference.py`.

## Multiverse and specification curve (MG-714)

`python -I scripts/experiments/stats.py multiverse <results_dir> --declaration FILE [--out SUBDIR]` shows how much a
frozen primary depends on analysis choices. The declaration (`mg.multiverse.declaration/1`) names the raw table in the
results folder with its sha256 (copied from the run's manifest) and the dimensions, each with its options and one
preregistered option: `aggregation` (seed_mean, seed_median), `zeros` (drop, pratt), `exclusions` (as_registered,
failures_as_failures), `unknown` (exclude, pessimistic, incomparable), `test` (wilcoxon, sign, permutation), `interval`
(percentile, bca) and `reference` (the keys of the raw rows' values). The raw table (`mg.multiverse.raw/1`) holds one
row per unit and seed: status `ok` or `technical_failure` and the signed paired difference per reference (null =
unknown). Every specification of the full factorial (above 512, a stratified sample of 512 seeded with
random.Random(20261203), the preregistered one kept) re-analyses only the stored rows; nothing calls the studio CLI.
The curve `multiverse-<primary>.json` (source of truth) and its drawing `.svg` go into the results folder only. The
summary gives the share agreeing in sign with the frozen estimate (read from `result.json`, never written), the share
with raw p < 0.05, the median effect and range, the dimension that moves the effect most and the label (`robust` at a
share of at least 0.9, `fragile` below 0.5, else `mixed`). No joint test: it is a descriptive sensitivity analysis and
the frozen primary stays the reported result. The section also adds `sign_test` (exact, zeros dropped or split evenly),
`permutation_test` (sign-flip of the mean) and the Pratt zero method of `wilcoxon_signed_rank`. Test:
`governance.r6_multiverse` (planted tables in `tests/r6/stats/multiverse_reference.json`).

Chore C13 (amendment (h)): the source runners of the confirmatory primaries write `raw.json` with
`stats.write_raw_table` (rows from `stats.raw_row` / `stats.raw_arm_rows`) and the runner lists its sha256 in the
manifest's `raw_tables`; a runner whose primary the row form cannot represent sets `RAW_TABLE_NOT_REPRESENTABLE` and the
manifest records `raw_tables` {"not_representable": reason}. Mapping:
docs/lab/engineering/rounds/round6/contracts/e39-raw-tables.md. Checks: `raw_table_checks` in
tests/r6/runner/entry_plant.py, used by research.r6_eNN.

## Method validation (MG-721)

An entry's `methods` and `fallback` may name only the 20 ids of `stats.VALIDATED_METHODS`, each bound to one package
function. `python -I scripts/experiments/stats.py validate` checks every id against its reference file
`tests/r6/stats/reference/<id>.json` (published worked examples, cited per case, or values from the separate
enumeration script `tests/r6/stats/stats_reference.py`, which imports nothing from this folder; tolerance 1e-6 for
closed forms, 0.01 for resampled values, judged against the exact resampling distribution) and writes
`validated_methods.json` (generated, never edited). `validate --simulate` re-runs the cluster-bootstrap coverage
simulation (proportion and paired shift, 8/12/16/24 clusters of 10, ICC 0.1 and 0.3, 1,000 replications x 999
resamples, seed 20261203, 4 workers) into `tests/r6/stats/cluster_bootstrap_coverage.json`; the smallest cluster count
whose cells (and every larger count's) reach coverage 0.93 becomes `min_clusters`. The runner refuses an unvalidated id
before the analysis and, after it, any cluster bootstrap over fewer than `min_clusters` clusters
(`method_not_validated: cluster_bootstrap_ci below <k> clusters`). New methods: `binomial_exact`, `fisher_exact`,
`rule_of_three`, `cohen_kappa`, `cluster_mean_t` (t on cluster means, for few clusters). Tests:
`governance.r6_stats_reference_values`, `governance.r6_stats_cluster_bootstrap_sim`,
`governance.r6_runner_refuses_unvalidated_method`.

## Construct validity (MG-718)

The construct-validity section of `stats.py` adds only what the package lacked: `auc_mann_whitney` (ties one half) and
`cliffs_delta` (2 AUC - 1), `known_groups` (both with song-cluster bootstrap intervals through `cluster_bootstrap_ci`),
`monotonicity` (Spearman rho across planted levels with a song-cluster interval, isotonic violations for the declared
direction, dead zones), `correlation_matrix` (Spearman of song-level values, pairwise deletion with counts; a metric
unknown on more than 20% of songs, or constant, is excluded and listed; `pearson_r` only as a secondary),
`jacobi_eigenvalues`, `average_linkage` and `clusters_at` (distance 1 - |rho|, cut at |rho| >= 0.8), `effective_number`
(participation ratio primary, Kaiser count, cluster count) and `effective_number_ci` (songs resampled), `song_means`
(seed and engine-family means per song), `mtmm` (convergent, heterotrait-monomethod and heterotrait-heteromethod means,
Campbell-Fiske criteria 1-4), and the readers `levels_rows` and `matrix_table` for `studio validity levels|matrix
--json`. Tests: `governance.r6_construct_stats`, `governance.r6_mtmm_stats` (hand-computed values in
`tests/r6/metamorphic/stats/expected.json`; both also check that no package function is defined twice under
scripts/experiments/).
