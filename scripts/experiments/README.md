# scripts/experiments

Python for the Round 6 experiments and paper evidence (owner's experiments exception: experiment code may stay
Python; repository tooling is C++). Standard library only; run every script with `python -I`.

| File | What it does |
|---|---|
| `run_experiment.py` | Runs one frozen experiment entry: `python -I scripts/experiments/run_experiment.py Exx [--dry-run] [--bin-root DIR]`. An entry's analysis lives in `eNN/analysis.py` beside it. |
| `evidence.py` | The unattended evidence pipeline (MG-786): `check` (the registry `evidence_registry.json` against the entry list), `registry --write`, `run-all [--dry-run] [--only Exx] [--rerun-all] [--jobs N] (--dev-bin DIR \| --bin-root DIR)`: every registered entry in dependency order through `run_experiment.py`, committed results reused on an exact reuse-key match. Tests: `governance.r6_pipeline_(plan\|order\|not_run\|reuse)`. Each run journals its stages (`journal.jsonl`) and `run-all --resume RUN-DIR` continues a stopped run from the last verified stage (MG-789, `governance.r6_journal_(atomic\|resume\|torn_record\|kill_points)`); `selfcheck RUN-DIR [--phase pre\|post\|all]` checks entry and fixture hashes, the build's `--version --json` fields, zero outbound connections, complete results and declared outputs, and run-all runs it before and after the entries (MG-790, `governance.r6_selfcheck_(preflight\|postflight\|planted)`); `bundle RUN-DIR` writes a deterministic `bundle.zip` whose content root ignores times, hosts and paths, `verify BUNDLE.zip` rechecks every hash (MG-791, `governance.r6_bundle_(canonical\|verify\|volatile_split)`); `cleanroom --reference BUNDLE (--candidate BUNDLE \| --commit SHA [--dev-bin DIR])` compares the content part of two bundles byte for byte (first differing offset per file; environment fields listed apart), and with `--commit` first rebuilds and reruns that commit in a fresh detached worktree under out/cleanroom/ that it removes afterwards (MG-795, `governance.r6_cleanroom_(compare\|planted_diff)`); `lineage write BUNDLE --tables LIST`, `lineage query ID` and `lineage check BUNDLE` write, print and verify one W3C PROV-JSON record per rendered table and inline number (table, render, result files, run, entry, fixture set, executables, seeds, command lines; every hash checked against the bundle) (MG-796, `governance.r6_lineage_(chain\|check\|prov_schema)`); `claims holm` and `claims table` adjust each claim family once with Holm over its preregistered members (unrun ones count with p = 1 and are named) and write the Paper v2 claim table (before status, targeting entries and after status by the frozen claim-table rules, round-level count against six) (MG-820, `governance.r6_(family_holm_once\|claim_table_rules\|claim_table_no_instrument_backing\|claim_table_weights)`). `wording [RESULT.md ...]` scans result.md files for null-result wording violations (MG-708, `governance.r6_null_wording`). |
| `freeze.py` | Reads the entries of docs/lab/round6/experiments-r6.md and keeps `frozen.json` (add-only): `--check`, `--write`; `--write` refuses a new underpowered entry (MG-705) and a new entry with a bad claim family, and regenerates the multiplicity registry `multiplicity_registry.json` (MG-709, see below). |
| `stats.py` | Statistics with the same results as `include/midigenesis/analysis/paired_stats.h`, plus power and MDE (`stats.py E-NN`). |
| `corpus.py` | The single reader of recorded LLM data (`corpus_sources.json`) and the source census; keeps the frozen prompt attribute sidecars `prompt_attributes.json` and `holdout_attributes.json`. `holdout unseal --from DIR` / `holdout verify` (MG-776): unseal the sealed R6-245 holdout into `tests/fixtures/r6/holdout/` only after the evidence build is recorded, and verify it (R6-061 exit codes). Tests: `governance.r6_holdout_(unsealed\|after_freeze)`. `taxonomy [--root DIR] [--json OUT] [--md OUT] [--check]` (MG-739): per-code MGL diagnostic counts of the recorded attempts (first vs repair turn, per provider), joined to the R6-169 registry, with the repair-turn removal rate; codes and locators only, a canary in a read field is refused; report docs/lab/engineering/rounds/round6/mgl-error-taxonomy.md. Tests: `governance.r6_mgl_mine_diagnostics(_redaction)`. |
| `citations.py` | Offline citation integrity check of the paper. |
| `validity.py` | Validity fixtures (MG-725): constructed, labelled music-theory passages from the frozen docs/lab/engineering/rounds/round6/contracts/theory-definitions.md: `theory generate --split dev\|test --out DIR`, `theory write-manifest`, `theory check [--self-test]`, `theory check-definitions [--self-test]`. Tests: `governance.r6_theory_definitions_frozen`, `governance.r6_theory_fixtures_manifest`, `core.r6_theory_fixtures_load`. |
| `validity.py critique` | Critique validation set (MG-701): `critique capture --bin DIR` (authoring, once: `studio analyze --all` facts of the 24 R6-004 songs), `critique write`, `critique check`, `critique test`; 600 statements labelled by construction with the frozen template list `critique_templates.json`, written to tests/r6/critique/validation_set/ with a sha256 manifest. Test: `governance.r6_critique_validation_set`. |
| `studio.py` | Operator wrapper (MG-729): `python -I scripts/experiments/studio.py op plan\|run\|studio\|status\|verify\|replay\|report --session NAME ...` starts the runner and the studio CLI from one argv template table and records every child in `out/r6-operator/<session>/transcript.jsonl`. Reference: docs/lab/engineering/rounds/round6/operator/op-cli.md. Transcript version 1 (MG-737): hash chain with chain-head.txt, provenance fields, refusal of secret-like arguments, `op verify --chain --schema` against operator/schema/transcript.schema.json. Tests: `governance.r6_operator_wrapper_table`, `governance.r6_operator_wrapper_schema`, `governance.r6_operator_exit_codes`, `cli.r6_operator_wrapper_smoke`, `governance.r6_operator_transcript_(schema\|chain\|redaction)`. |
| `evidence.py results` | Results registry (MG-679), in the same file as the pipeline: every experiment entry with weight, family, status and the recorded values of its result files, `results write`, `results check`, `results self-test`, `results test`; writes docs/lab/engineering/rounds/round6/results/registry.json and registry.md (the paper table). Test: `governance.r6_results_registry`. |
| `evidence.py cli-reference` | The evidence pack's studio CLI reference (MG-754): `cli-reference write --program <midigenesis_ws>` renders docs/lab/engineering/rounds/round6/evidence-release/cli.md from `studio --help --json`; `check` ties it to every studio command the registry's studio steps and the experiment scripts' `ctx.studio(...)` calls use (a planted undocumented entry must be caught); `deterministic` regenerates twice and compares with the committed file. Regenerate it after a merge that changes the command table. Tests: `governance.r6_cli_reference_(complete\|deterministic)`. |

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
| `e07/analysis.py` | E07 MIDI export roundtrip census (MG-774): the 26 engine fixtures and 24 R6-004 songs (seed 20261203) exported with `studio export --format package` and the SMF re-imported with `studio snapshot --input FILE.mid --out`; method 1 exact event diff (notes, tempo map, metre map), method 2 onset/pitch F1; drop-report coverage (unreported differences decide the check), RT-C08-2; secondary export path for the songs and the accepted recorded plans (R6-220 loader, X8 plans first; `not_estimable` without the recorded sources); decompile path `not_estimable` (no studio decompile); writes `units.json` and `roundtrip-paths.json`; DEVIATIONS logs RP-169 U1. Test: `research.r6_e07`. |
| `smf.py` | A small Standard MIDI File reader and writer shared by the analyses: events per track, notes, tempo and metre maps, first differing event; `write` turns the read structure back into a file (E02 RT-C17-1, E64 perturbations). |
| `e46/analysis.py` | E46 performance scaling census (MG-802): two same-host censuses of `studio bench run --params {"grid": "full", "warmup": 2, "iterations": 30}` (35 cells x 6 stages plus engines, one process per census); least-squares ln/ln slopes of stage medians on note count (primary: pipeline, range over both censuses), stage shares, repeat ratios, engines, peak working set per invocation; void (`not_estimable`) on a missing or failed stage or cell; labelled single-process timings without load control; writes `cells.tsv` and `bench-census-N.json`; run outside ctest. Test: `research.r6_e46`. |
| `e56/analysis.py` | E56 descriptive re-analysis of the MG-286 recorded arms (MG-811): every accepted recorded plan (R6-220 loader, sha256-checked) realised with its cell seed (`studio snapshot`) and scored by `studio adherence` against the R6-220 sidecar (tempo and metre from plan_vs_brief, key from the notes-only realised key via `corpus.key_met`); prompt-level ITT and per-protocol pass rates per arm, within-provider pairings with Hodges-Lehmann and bootstrap 95% intervals, A4 re-derived with `studio lab critique-loop --mode a1`, integrity census and the X8 agreement (support / contrary); writes `cells.json`, `arms.json`, `x8.json`. Test: `research.r6_e56`. |
| `e57/analysis.py` | E57 LLM plan vs the parser-only route (MG-812): accepted recorded plans realised with their cell seeds next to the stand-ins P-text, P-hint and A0-A3 (`studio lab arm`) at the same prompts and seeds; realised key (notes only), tempo and metre read once with `studio adherence` and judged against the R6-220 sidecar (corpus.key_met); realised-key satisfaction with Wilson 95% intervals and discordant counts per provider and seed (ITT and per protocol), shuffled-brief control, random valid-plan baseline (grammar-export sampler, `studio reproduce` compile check), key-miss classes, stand-in genre, X8 rows (P-hint parsed key = P-text decisive); writes `realisations.json`, `comparisons.json`, `controls.json`, `x8.json`. Test: `research.r6_e57`. |
| `e58/analysis.py` | E58 recorded-plan re-analysis (MG-813): every accepted recorded plan (R6-220 loader, plan sha256 checked) realised with its cell seed (`studio snapshot`) and compared with the recorded midi_sha256, mismatches classified by cause ((a) CADENCE, (b) ENERGY/DENSITY; (c), (d) not testable); grammar-export keyword use per arm; repair funnel per arm over all cells; five engine seeds per plan (`studio metrics`, `studio adherence`) split into prompt, plan-residual and seed variance shares per provider; Claude and local never pooled; writes `drift-causes.json`, `constructs.json`, `funnel.json`, `variance.json`. Test: `research.r6_e58`. |
| `e60/analysis.py`, `e60/cases.json` | E60 stale-base refusal census (MG-816): the frozen 120 planted edit cases (8 R6-004 songs x control, stale-but-non-conflicting, stale-conflicting x 5, order seeded per workspace; cases.json is checked against `make_cases()`); one workspace per song via `ctx.workspace_import` (`midigenesis_ws import`, a `setup` attempt); per case `studio info`, `studio snapshot --out`, `studio edit apply --base-revision`; refusal and commit rates per class reported as the documented property of the workspace service; contrary on a stale commit or a refused control; writes `cases-result.json` and a copy of `cases.json`. Test: `research.r6_e60`. |
| `e03/analysis.py` | E03 parameter adherence (MG-784): each R6-004 song's plan edited to set density (track DENSITY), energy (section ENERGY), TENSION (section TENSION), drum velocity (`PARAM velocity`, probe drum track when a song has none) or swing (probe `groove_swing_riff` track) to 11 levels, realised with `studio export --format mid --seed` (3 seeds) and measured from the MIDI; per-song Spearman rho, one-sided Wilcoxon of rho - 0.9 per parameter, entry p the largest of five; dead zones, permutation secondaries, TENSION x ENERGY interaction; writes `per-song.json`. Test: `research.r6_e03`. |
| `e64/analysis.py` | E64 metric null control and graded perturbations (MG-818): the 24 R6-004 songs scored with `studio analyze --all`; null control = project round trip (`studio export --format mgproj`) against the song and SMF round trip (export, re-import, export) against the first SMF (plan text -> SMF format loss described, not counted); writer identity, then 3 kinds (displace, transpose top voice, jitter) x 3 strengths written with `smf.write`; primary metrics moved under the null control, secondaries monotone share and Spearman per expected metric, unexpected movers; writes `perturbations.json`. Test: `research.r6_e64`. |
| `e35/analysis.py` | E35 schema fuzz rejection census (MG-794): every tool of the R6-113 census (`studio toolsafety audit`) fuzzed on the paths it is exposed on (MCP, in-app) by one `studio toolsafety fuzz --tools all --per-tool 200 --seed S` call (MG-698 independent oracle); false-accept rate with Wilson 95% interval and rule of three, false-reject rate, per class and per path tables, path disagreements, counterexamples; contrary on any false pass, extra-field accept or crash; writes `per-class.json`, `counterexamples.json`, `coverage.json`. Test: `research.r6_e35`. |
| `e42/analysis.py` | E42 brief-paraphrase robustness check (MG-799): the 24 R6-004 briefs and their 240 frozen MG-713 paraphrases (set checked against its manifest) through the offline parser on the MG-716 plan path (`studio song create --until generate --plan-out`, fields read with the validity.py MG-716 helpers); explicit-field agreement with a brief-cluster bootstrap 95% interval against the frozen 0.90 threshold (support / null / contrary), per-field and per-class agreement, silent defaults, parse failures; a labelled mock pipeline check on main-01, never analysed; writes `pairs.json`, `agreement.json`. Test: `research.r6_e42`. |
| `e65/analysis.py` | E65 preset check (MG-819): the 24 R6-004 sidecars re-targeted to every non-default preset (`hints.genre` only; preset list and default from the realisation result) realised offline with `studio song create --until generate --seed 20261203 --out --plan-out` and scored with `studio adherence`; primary silent fallbacks (used preset differs, not announced), per-preset pass rate, announced fallbacks, presets below the default; writes `per-preset.json`; `not_estimable` while the catalog has no `song create`. Test: `research.r6_e65`. |
| `e59/analysis.py` | E59 trivial-generator contrast (MG-815): the 24 R6-004 songs realised with `studio snapshot --seed 20261203`, three trivial generators written here as SMF at each song's length, tempo and metre (constant chord, diatonic arpeggio loop, uniform random notes; seeds 20261203-05; `controls.json` with sha256 before any score) and the accepted recorded plans per provider (R6-220 loader), every file scored with `studio analyze --all --input FILE.mid` (the legacy MIDI import); primary composite AUC per generator against 0.75 (within-set bootstrap, intersection-union raw p), per-metric AUC table in `per-metric.json` (directions from `metrics card --all`); `not_estimable` while `studio analyze` reports no composite. Test: `research.r6_e59`. |
| `e04/analysis.py` | E04 detector calibration (MG-770): 672 planted cases (24 R6-004 songs x 7 transforms x 4 levels, frozen seeds) via `studio lab plant`, each through `studio lab detect` (motif finder, development detector) and `studio screen`; 504 negatives from three sources (other R6-004 song, genre-preset plan, MG-286 plan via the corpus loader); mean per-song recall against 0.8 (cluster-level t, raw p, song-cluster bootstrap), recall by type, false-positive rates without and with the related-by-construction pairs (research/paper 2f4ad7b85), AUC, calibrated threshold on frozen folds; `cases.json`. Contrast entry: refused `not_run: method_not_validated` until MG-721. Test: `research.r6_e04`. |
| `e05/analysis.py` | E05 validator error rates (MG-771): 900 labelled items from seeded edits of the 24 R6-004 songs (12 invalid and 6 valid-but-unusual classes x 50; rules in specs/771-*/contracts/e05-classes.md, items.json), each through `studio plan lint` and each invalid item through `studio plan apply --replace --dry-run`; false-pass rate (Wilson, raw one-sided exact binomial p against 0.05, MDE), false rejects, per-class rates, internal-error rejects and patch-path visibility in `per-class.json`. Contrast entry: refused `not_run: method_not_validated` until MG-721. Test: `research.r6_e05`. |
| `e08/analysis.py` | E08 kill-and-recover (MG-773): 1,000 scripted histories on fresh workspaces (imported from a frozen song with the runner's `workspace_import`, the catalog's `{project}` setup), one write (commit, draft commit or merge) stopped per history at a moment uniform in time (call timeout = process kill), reopen and read back every accepted revision; loss rate (Wilson, raw one-sided exact binomial p against 0.01, rule of three), recovery time, partial-write detection and missed kills in `histories.json`. Autosave and promote are not scriptable (logged deviation). Contrast entry: refused `not_run: method_not_validated` until MG-721. Test: `research.r6_e08`. |
| `e09/analysis.py` | E09 seed variance (MG-780): the 24 R6-004 plans x 20 seeds (20261203 + k); composite per seed from `studio lab rank --ranker composite --compile-seed S` on a pool of the 24 plans, every metric from `studio metrics --seeds S`; composite ICC(1) with a brief-cluster bootstrap interval (`stats.icc1`), per-metric ICC and seed SD in `per-metric.json`, seed-insensitive briefs, sensitivity without main-03 and main-15 (related by construction); `not_estimable` while the catalog has no `lab rank` or `metrics`. Test: `research.r6_e09`. |
| `e10/analysis.py` | E10 composite exploitation probe (MG-781): the 24 R6-004 songs x 3 seeds searched by four arms of the legacy `midigenesis campaign` (`Context.legacy`; start, random search with generations 0, unguarded `--guard off` and guarded `--guard on` campaigns, 24 evaluations each), request from the sidecar and a frozen genre-to-preset map; adherence pass rate from `studio adherence` (`score_vs_plan` verdicts); exploit event = composite up and pass rate down against start; per-song share unguarded minus random (one-sided exact Wilcoxon, Hodges-Lehmann with percentile bootstrap CI), guarded secondaries (Wilcoxon, exact McNemar); `cells.json`; `not_estimable` without `--guard` or `adherence`. Test: `research.r6_e10`. |
| `e06/analysis.py`, `e06/cases.json` | E06 edit contracts under several principals (MG-775): the frozen 990 pairs (cases.json is checked against `make_cases()`): adjacent locks on (the primary, 150 per principal), adjacent locks off, disjoint (the check), overlapping and RT-C07-2; one fresh workspace per pair via `ctx.workspace_import`; the person adds a two-bar region lock (`studio lock add`; locks off: removed again with `--allow-lock-override`); the other principal makes a concurrent change, then the case principal proposes against the current head: CLI `studio edit apply`, MCP `midigenesis_ws_mcp` song.read, song.propose, song.promote preview and apply (runner `ctx.mcp`, grants `--grant-propose --grant-merge main`); read-back of both changes and the locked notes; adjacent false-refusal rate against 0.10 (one-sided exact binomial, Wilson), disjoint check, lost-change census, secondaries; writes `cases-result.json` and a copy of `cases.json`. Test: `research.r6_e06`. |
| `e13/analysis.py` | E13 telemetry census (MG-778): cap-hit, refusal, malformed-reply and stop-reason tables per provider and call class from the R6-220 loader only, per-source parity with its census, RT-C12-1, cost table and `studio audit export` field completeness on `tests/fixtures/r6/e13/mock-session-audit.json`. Optional `e13/paper_figures.py` (`FIGURES`) for the paper comparison. Tests: `research.r6_e13`, `research.r6_e13_loader_parity`. |
| `e14/analysis.py` | E14 mocked provider fault grid (MG-777): 7 faults x 3 retry policies, one R6-032 fault schedule per fault, each cell run through the catalogued provider command of `midigenesis_ws studio` with `--provider mock:<schedule>` (1 run + 10 determinism repeats) and compared with the frozen table in `specs/777-mg-777-e14-mocked-provider-fault-grid/contracts/e14-grid.md`; `not_estimable` with 21 coverage rows while no catalogued command reaches a provider. Mocks only. Test: `research.r6_e14`. |
| `e15/analysis.py` | E15 canary egress test (MG-779): a canary per unit (MGCANARY + 16 hex from seed and unit) in canary copies of the 24 R6-004 songs (every catalogued command) and briefs (`studio song create` offline and with `--provider mock:`), every call through `ctx.studio(..., poll=True)`; primary endpoints owned + canary egress, secondaries poll coverage, network counters, mock payload categories, transcript content. The runner's endpoint poller (`poll_process`, `endpoint_rows`) samples the IP Helper owner-pid TCP/UDP tables (what `Get-NetTCPConnection`/`Get-NetUDPEndpoint -OwningProcess` report) every 100 ms, out of process, no administrator rights. Test: `research.r6_e15`. |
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
10), `paired_risk_difference` (Newcombe paired score, method 10, plain phi), `mcnemar_odds_ratio` (b / c with the
Clopper-Pearson interval of b / (b + c)), `spearman_row`, `kendall_row`, `icc1` (one-way ANOVA, n0 for unbalanced
clusters, between and within components). `bca_ci` is a sensitivity figure only; BCa and the Newcombe intervals are
not validated method ids. Test: `governance.r6_stats_effects` (published values in
`tests/r6/stats/effects_reference.json`: Newcombe 1998 Table II, Shrout and Fleiss 1979 ICC(1,1)).

## Equivalence and null wording (MG-708)

A contrast entry's null branch (`Back to the paper if null`) declares its equivalence margin as `margin <number>`, in
the unit of the primary estimate; `freeze.py --write` refuses a new contrast entry whose null branch (not `n/a`) names
none. Recorded entries are not re-judged: their result.md says `margin: not declared` and is never labelled equivalent.
`stats.py` gives `tost_paired` (one-sided Wilcoxon tests on d + m and d - m with the exact Hodges-Lehmann 90% interval
from `hl_exact_interval`), `tost_proportions` and `tost_paired_proportions` (Newcombe 90% intervals) and
`tost_correlation` (Fisher z; Bonett-Wright standard error for Spearman). Each returns one of four outcomes:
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
