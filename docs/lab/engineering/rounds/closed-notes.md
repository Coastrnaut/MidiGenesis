# Closed working notes

Six working notes whose work is done: the plan for moving experiment logic from Python to C++, the ledger commands of one amendment
window, the Linux trial with its fix briefs, and the two reviews of old branches. Nobody needs to act on them. They stay because other records
name their findings (B1 to B11, T1 to T11, C45 to C48) or because they hold the owner's questions and answers of those days. The text
is the old text, word for word (commit 873e03360); only heading levels and links are changed. Commands, line numbers and
branch names are those of the day.

| Former page | Part |
|---|---|
| `round7/python-to-cpp-inventory.md` | [Round 7 design inventory: moving experiment logic from Python to C++ and the CLI](#round-7-design-inventory-moving-experiment-logic-from-python-to-c-and-the-cli) |
| `round7/amendments-2026-12-07.md` | [Round 7 amendment window 2026-12-07: ledger commands for the lead](#round-7-amendment-window-2026-12-07-ledger-commands-for-the-lead) |
| `round7/wsl-trial-2026-12-07.md` | [WSL Linux dev trial, 2026-12-07 (observation only)](#wsl-linux-dev-trial-2026-12-07-observation-only) |
| `round7/linux-fix-briefs.md` | [Linux fix briefs for chores C45-C48 (2026-12-07, read-only investigation)](#linux-fix-briefs-for-chores-c45-c48-2026-12-07-read-only-investigation) |
| `round8/planning/kept-branches-audit.md` | [Kept branches audit (Round 8 planning, 2026-12-09)](#kept-branches-audit-round-8-planning-2026-12-09) |
| `round8/planning/unique-branches-review.md` | [Unique branches review (Round 8 planning, 2026-12-09)](#unique-branches-review-round-8-planning-2026-12-09) |
| `rounds/round6/midi-for-ableton-plan.md` | [MIDI for Ableton: engineering-share run plan (exploratory, 2026-12-09)](#midi-for-ableton-engineering-share-run-plan-exploratory-2026-12-09) |
| `reports/final-report.md` | [MidiGenesis final reconciliation report (MG-136)](#midigenesis-final-reconciliation-report-mg-136) |
| `release/final-reconciliation-scope.md` | [Final reconciliation: scope and procedure (MG-301, MG-580)](#final-reconciliation-scope-and-procedure-mg-301-mg-580) |
| `research/native-inference.md` | [Native inference strategy (MG-075)](#native-inference-strategy-mg-075) |
| `chores/ledger-batch-amend.md` | [Chore: batch ledger edits (`allocate --from-tsv`, `amend-acceptance`, `note`)](#chore-batch-ledger-edits-allocate---from-tsv-amend-acceptance-note) |
| `rounds/round6/retired-checks-mg869.md` | [Retired checks (MG-869, R6-293)](#retired-checks-mg-869-r6-293) |

The last 6 parts were added later (commit 38bf53cae).

## Round 7 design inventory: moving experiment logic from Python to C++ and the CLI

Engineering design note, docs only. It creates no MG ids and changes no Round 6 registration, pre-run note, runner or
result. Proposals stay backlog until the owner starts Round 7.

- Owner direction (2026-12-06, PM session): "the python experiments are too complex to follow, add more c++ code to
  simplify the python scripting, the experiments should be easy to understand from the python scripts, if that means
  adding more cli then do it".
- Timing: superseded on 2026-12-06 late evening EST by the owner direction relayed by the PM, "change of plans, i want
  to execute all of round 7 before running the freeze and experiments", and CLAUDE.md e912ef9cf. Round 7 now runs
  **before the MG-769 freeze**; the firm plan is [round7-plan.md](round7/round7-plan.md) (MG-898..MG-993). (Research review R1,
  docs/lab/round7/inventory-review.md.)
- Research input: `docs/lab/round7/python-simplification-input.md` (research/paper, 4dfaf356b)
  (hardest scripts ranked, candidate CLI homes, a 50-120 line target per experiment script, and the reproduction
  condition). Track C is now the pre-freeze equivalence proof (reproduction-plan.md) and its per-entry acceptance list
  is docs/lab/paper/v2/equivalence-checklist.md (both research-owned; read only here; review R2).
- Measured on main at c9de1e5fb (2026-12-06) with `wc -l`.

Contents: 1 inventory, 2 classification, 3 proposed CLI surface, 4 worked examples, 5 migration and acceptance plan,
6 open questions.

---

### 1. Inventory of scripts/experiments/

Python total: **28,441 lines** in 52 files (10 shared modules, 41 experiment analyses, 1 reference test) at c9de1e5fb; main now
also has e32 (364 lines), so 42 analyses (review R3). JSON data
files (registries, frozen cases, attribute sidecars; 13,726 lines) are inputs, not code, and are out of scope except
where a generator of them moves.

#### 1.1 Shared modules

| Module | Lines | What it does today | Existing C++ / CLI it already calls |
|---|---:|---|---|
| `evidence.py` | 4,085 | The evidence pipeline and Paper v2 pack, one file with about 20 sub-tools. Registry `check`/`registry --write`, dependency `order` and reuse keys. `run-all` runs every entry through `run_experiment.py` with a stage journal (`Journal`, `--resume`). `selfcheck` covers pre/post flight hashes, `--version --json` fields and zero outbound connections. `bundle`/`verify` build the deterministic `bundle.zip` (canonical JSON, volatile split, content root). `cleanroom` does a byte compare of two bundles and can rebuild a commit in a detached worktree. `lineage` writes and checks W3C PROV-JSON records. `claims holm|table` runs Holm once per family and writes the claim table. `tables` renders Markdown fragments and `numbers.md`. `reproduce` re-runs everything on a build and compares. `drift-check` compares the manuscript with the fragments. `cli-reference` renders cli.md from the catalog. `release assemble|check` writes the manifest and README. `results write|check` maintains the results registry. `validity write|check` folds E41/E43/E44 into the metric cards. `build-freeze`/`build-check` cover MG-769 preconditions, the freeze build and its record. `wording` is the null-result wording lint. | `midigenesis_ws studio --help --json` (catalog), `studio metrics card --all ...`, `--version --json`, `run_experiment.py`, `citations.py`, git and cmake through subprocess. |
| `validity.py` | 3,846 | Generators and checkers of the validity fixtures. **Theory fixtures** (MG-725, about 2,070 lines): it builds labelled music-theory passages from the frozen theory definitions (`Plant`, `Passage`, voicing search, key progressions, its own `vlq`/`smf_bytes` SMF writer and MGL writer) and covers `generate`, `write-manifest`, `check`, `check-definitions` and the v2 relabelling (about 485 lines). **Paraphrase audit** (MG-713, about 376 lines): brief text analysis (tempo, metre and key wording). **Critique set** (MG-701, about 508 lines): 600 template statements labelled by construction, with a manifest. **MG-716 robustness helpers** (about 348 lines): plan field extraction and comparison, plus a small `Studio` runner. | `studio analyze --all` (critique capture), `studio song create --until generate --plan-out` (robustness). E42, E51 and E52 import it. |
| `stats.py` | 2,296 | The statistics package, and the only Holm and BH in the package. It has `RandomStream` (xoshiro256**, the same draws as core), Wilcoxon (exact up to 300 pairs), sign and permutation tests, McNemar, Wilson, Newcombe, Clopper-Pearson, exact binomial, Fisher, rule of three, Cohen's kappa, `cluster_mean_t`, Hodges-Lehmann, percentile/cluster/BCa bootstrap, ICC(1), Spearman, Kendall, AUC, Cliff's delta, correlation matrix, Jacobi eigenvalues, average linkage, effective number, MTMM, TOST and the equivalence outcome. It also covers power, MDE and retrodesign (MG-705), the multiverse / specification curve with SVG (MG-714), and method validation against reference files plus the cluster-bootstrap coverage simulation (MG-721). | None at run time. `governance.r6_stats_parity` checks it against `include/midigenesis/analysis/paired_stats.h` (Wilcoxon, rank-biserial, Holm, quantile7, bootstrap). |
| `studio.py` | 1,995 | The operator wrapper (MG-729/737). `op plan|run|studio|status|verify|replay|report` uses one argv template table, with a hash-chained `transcript.jsonl`, secret-like argument refusal, schema checks and agent-free replay with a normaliser. It also holds the **Python studio client** (MG-752): `Client.call` and the generated `api.<command>` wrappers (about 500 lines, written by `client-api write` from the live catalog), and `op new-experiment|freeze` with the reproducibility lint. | Every studio program (`midigenesis_ws`, `midigenesis_studio_core`) through `--json`, and the catalog `studio --help --json`. |
| `run_experiment.py` | 1,428 | The registered-entry runner. Before analysis it runs these checks: freeze hash, analysis hash, claim-table rules, evidence build, fixture manifest, clean tree and validated methods. It then runs the `Context` (`ctx.studio`, `workspace_import`, `mcp`, `legacy`, song keeping with `songs/index.csv`), the out-of-process endpoint poller (IP Helper tables, E15) and result validation (raw-p-only rule, registry keys, cluster minimum). It renders result.md, applies the wording guard, writes the deviation report and manifest, and runs `--entry` for MG-752 experiments. | Studio programs, `midigenesis_ws import`, `midigenesis_ws_mcp`, legacy `midigenesis campaign`, git. |
| `corpus.py` | 1,126 | The single reader of recorded LLM data (`corpus_sources.json`: MG-286 runs and reports, wire trees, MG-642 songs, client sessions) with duplicate and conflict detection, census and `key_met`. It also keeps the frozen prompt and holdout attribute sidecars, runs holdout `unseal`/`verify` (MG-776) and builds the MGL diagnostic taxonomy (MG-739, with a redaction guard). | git (holdout checks), the evidence-build record. |
| `citations.py` | 463 | Offline citation integrity check of the paper: BibTeX parse, DOI and arXiv normalisation, review verdicts, golden view, Markdown report. | None. |
| `freeze.py` | 377 | Parses the entries of docs/lab/round6/experiments-r6.md and keeps `frozen.json` add-only (`--check`/`--write`). It refuses underpowered entries (calls `stats.size_entry`) and bad claim families, and generates `multiplicity_registry.json`. | None (imports `stats`). |
| `smf.py` | 149 | A small SMF reader and writer: events, notes, tempo and metre maps, first differing event, `write`. | None. It duplicates `include/midigenesis/midi/smf.h` (`readSmf`/`writeSmf`). |
| `theory_reference/theory_reference.py` + `test_theory_reference.py` | 785 + 739 | The frozen **independent** reference theory checker (parallels, hidden outer, crossing, spacing, tendency tones, cadence classes, key finder) that E51/E52 compare the product checker with. | None. It is independent of the product by design. |

#### 1.2 Experiment analyses (42 folders; 11,152 lines measured at c9de1e5fb, plus e32 and the e48 correction)

Each `eNN/analysis.py` defines `analyze(ctx)` and is run by `run_experiment.py`. In the "calls" column, *s* is the
number of `ctx.studio(...)` call sites. "Built in Python" is the heavy work the script does itself.

| Folder | Lines | Calls (s) | What it measures | Built in Python (heavy part) |
|---|---:|---:|---|---|
| e01 | 216 | 4 | determinism census, SMF hash identity across configurations | SMF event diff (`smf.py`), hash tables |
| e02 | 616 | 2 | plan ablation suite (flat / theme / register / looped) | MGL plan rewriting, notes-only segmentation (bar vectors, checkerboard novelty, recurrence labels), form score, red-team note swap via `smf.write`, Wilcoxon + HL + MDE + TOST composition |
| e03 | 294 | 2 | parameter adherence at 11 levels | plan editing (`edit_plan`), MIDI measurement of density/energy/swing/velocity, Spearman per song, MDE |
| e04 | 294 | 2 | detector calibration (672 planted, 504 negatives) | negative-set assembly, recall/FP/AUC, fold thresholds |
| e05 | 249 | 3 | validator error rates (900 items) | seeded item edits, Wilson, exact binomial |
| e06 | 558 | 2 | edit contracts under several principals (990 pairs) | lock-case geometry (`make_cases`, windows, far targets), CLI vs MCP apply, refusal classes |
| e07 | 242 | 3 | MIDI export roundtrip | exact event diff, onset/pitch F1 (`smf.py`) |
| e08 | 261 | 2 | kill-and-recover (1,000 histories) | kill schedule, read-back, Wilson, rule of three |
| e09 | 141 | 3 | seed variance | ICC(1) with brief-cluster bootstrap |
| e10 | 232 | 2 | composite exploitation probe | exploit events, Wilcoxon, McNemar |
| e11 | 168 | 3 | selection census | Kendall tau-b, discordant pools |
| e13 | 196 | 1 | telemetry census | loader tables (corpus) |
| e14 | 244 | 2 | mocked provider fault grid | grid compare with frozen table |
| e15 | 296 | 3 | canary egress | canary copies, endpoint poll rows |
| e17 | 539 | 3 | seam baseline | seam rows, density per bar, realisation checks, MG-766 attribution, DiD |
| e26 | 259 | 0 | end-to-end rerun reproducibility | bundle census (calls `evidence.py`) |
| e29 | 488 | 1 | loop vs one-shot best-of-N | anytime AUC traces, stop rules, rerun census |
| e31 | 299 | 1 | album coherence | order percentiles, conformance tables |
| e32 | 364 | 2 | fold-threshold transfer (primary; imports the E04 fold structure) | planted pairs, 2-fold cross-fit, cluster_mean_t, secondaries (added after the measurement, review R3) |
| e34 | 156 | 2 | injection containment | counts only (already near target) |
| e35 | 153 | 2 | schema fuzz rejection census | Wilson per class (already near target) |
| e36 | 204 | 2 | tool-safety enforcement census | case table |
| e39 | 236 | 0 | specification curve | `stats.specification_curve`, raw-table hash checks |
| e41 | 154 | 2 | metamorphic census | share of holding pairs |
| e42 | 189 | 2 | brief paraphrase robustness | field agreement (validity.py MG-716 helpers), cluster bootstrap |
| e43 | 368 | 1 | known-groups and graded sensitivity | per-song signed Spearman, control metrics, level-set freeze check, Wilcoxon + HL + MDE |
| e44 | 273 | 2 | effective number of metrics | participation ratio, fast ratio bootstrap, shuffle null, clusters |
| e46 | 157 | 2 | performance scaling | ln/ln least squares |
| e47 | 200 | 2 | critique counterfactual recall | per-song recall minus random expectation, Wilcoxon |
| e48 | 288 | 4 | critique checker validity | statement census (line count corrected from 208, review R4) |
| e49 | 208 | 3 | MGL grammar fuzz | rule-of-three bounds |
| e50 | 247 | 5 | diagnostic fix effectiveness | items from the registry, `cluster_mean_t` |
| e51 | 289 | 3 | theory-checker precision/recall | match key, Wilson, kappa, cluster bootstrap (imports validity, theory_reference) |
| e52 | 347 | 2 | key-estimation accuracy | passage rebuild via `validity.make_item`, in-process reference key finder, exact binomial, McNemar |
| e56 | 232 | 3 | recorded-arm re-analysis | ITT/PP rates, HL, bootstrap |
| e57 | 349 | 4 | LLM plan vs parser-only route | realised key vs sidecar, Wilson, random valid-plan sampler |
| e58 | 177 | 3 | recorded-plan drift and variance shares | variance decomposition |
| e59 | 379 | 3 | trivial-generator contrast | **its own SMF writer** (`_vlq`, `write_smf`) for three trivial generators, AUC bootstrap |
| e60 | 162 | 1 | stale-base refusal census | case table (cases.json vs `make_cases()`) |
| e63 | 380 | 1 | parser-only route on held-out phrasings | attribute verdicts, derangement, two-set bootstrap |
| e64 | 284 | 3 | metric null control and perturbations | perturbations via `smf.write`, monotone share |
| e65 | 128 | 3 | preset check | silent-fallback counts |

Duplicated helpers found across analyses (copy, not import): `clean` (6 files), `realise` (8 files with different
bodies), `mde_at` (3), `one_sided` (2), `write` (4), plus private SMF writers (e59) next to `smf.py` and
`validity.py`'s own `vlq`/`smf_bytes`. Three analyses load sibling modules with `importlib.util` (e51, e52, e63).

---

### 2. Classification

The classes are (a) heavy logic to move to C++ (statistics, metric computation, MIDI/MGL parsing and generation,
hashing and manifests, registry and freeze checks, bundle assembly), (b) thin orchestration that stays in Python, and
(c) dead or duplicate code to delete. Line figures are estimates from function boundaries and are rounded to whole
functions.

| Module | (a) move | (b) stay | (c) delete | Notes |
|---|---:|---:|---:|---|
| `stats.py` | 2,200 | 96 | 0 | Everything except the CLI `main`. **This depends on the owner's choice in section 6, Q1.** Under option B it all stays as one reviewed Python module (it moves to column b). |
| `validity.py` | 3,300 | 400 | 146 | (a) theory fixture generator and v2 relabelling, paraphrase audit, critique set, plan-field compare. (b) the `Studio` runner and `main`. (c) private SMF/MGL writers replaced by core writers. |
| `evidence.py` | 2,825 | 1,062 | 198 | (a) registry check/reuse key, bundle/verify, selfcheck, wording lint, results registry, bundle compare, lineage, claims, tables, drift, validity fold, build freeze/check and the release manifest. (b) `run-all` and journal, the clean-room worktree driver, `reproduce` and `release assemble` orchestration, `main`. (c) `cli-reference` rendering, which duplicates the catalog page generator (`mg_core_tests r6_studio_catalog_check docs`). |
| `run_experiment.py` | 750 | 678 | 0 | (a) the seven pre-analysis checks, result validation (raw-p rule, registry keys, cluster minimum), wording guard, deviation report, endpoint poller. (b) `Context` (`ctx.studio` and friends), result.md rendering, `--entry`, `main`. |
| `studio.py` | 450 | 1,545 | 0 | (a) transcript hash-chain verification, schema check and replay normaliser, freeze hashing and lint. (b) `op plan|run|studio`, the `Client` and the generated `api` block (generated from the catalog and kept: research wants scripts to call through it). |
| `corpus.py` | 950 | 176 | 0 | (a) loader, census, duplicate/conflict rules, `key_met`, attribute sidecars, holdout verify, taxonomy with redaction. (b) CLI glue. |
| `citations.py` | 400 | 63 | 0 | (a) only if the owner wants paper tooling in C++ (section 6, Q5). Otherwise it is (b). |
| `freeze.py` | 330 | 47 | 0 | (a) entry parse, add-only frozen.json, multiplicity registry generation. |
| `smf.py` | 0 | 0 | 149 | Duplicate of core `smf.h`. It is replaced by `studio smf ...`. |
| `theory_reference/` | 0 | 1,524 | 0 | **It stays as it is.** It is the independent oracle for E51/E52. Moving it into the product code would make the product check itself. |
| `eNN/analysis.py` (41) | 6,700 | 3,552 | 900 | (a) plan rewriting, case geometry, SMF writing and perturbation, segmentation, seam tables, traces, attribute verdicts, statistic composition. (b) arm loops, outcome rules, result assembly: about 50-120 lines each, matching research's target (41 x 87 = 3,552). (c) the duplicated helpers listed in 1.2. |
| **Total** | **17,905** | **9,143** | **1,393** | 28,441 lines |

- **Option A (stats.py ported): 63% moves to C++**, 5% is deleted and 32% stays (about 9,100 lines, of which 1,524 is
  the independent theory reference and about 3,550 is the 41 slimmed analyses).
- **Option B (stats.py stays): 55% moves to C++** (15,705 lines), 5% is deleted and 40% stays.

What stays in Python is the part a reader should see: which arms, which units, which seeds, which CLI call per cell,
which registered statistic, which outcome rule.

---

### 3. Proposed CLI surface

#### 3.1 Placement rules

- **Musical logic** (MIDI, MGL, plans, analysis, generators, theory fixtures, recorded corpus reading) lives in `mg_core`
  (src/midi, src/mgl, src/analysis, src/theory) and is exposed as `studio` commands. They are registered in the studio
  catalog, so they appear in both `midigenesis_ws studio` and the Qt-free host `midigenesis_studio_core studio`, with
  the `mg.studio.cli/1` envelope, the exit-code table, the parameter schema, catalog docs and generated client
  wrappers. They never link Qt (configure-time link check and `governance.qt_free_core` unchanged).
- **Evidence governance** (registry, freeze, bundles, lineage, claims, tables, build records, transcripts) goes into a
  new tooling executable **`mg_evidence`** under tools/evidence/, built like `mg_ledger`. It links `mg_core` only for
  JSON, sha256 and statistics, and never Qt. It is repository tooling, not product, so it may run git as `mg_ledger`
  does (process.cpp). It makes no network connection.
- **Every output is deterministic.** It is canonical JSON (sorted keys, LF, fixed float format), contains no clock
  time, host or absolute path except in an explicit `environment` block, and every random draw is seeded through core
  `RandomStream`. Each command gets the same `--json` envelope and a schema file under docs/cli/schema/.

#### 3.2 Studio commands (mg_core, both hosts)

`new` means a new command, `ext` an extension of an existing one. Schemas are sketches. Every result also carries
`schema`, `inputs` (path label plus sha256) and `outcome`.

| # | Command | Inputs | Result sketch | Replaces | Core module |
|---|---|---|---|---|---|
| 1 | new `studio smf dump` | `--input F.mid [--notes] [--maps]` | `{tracks:[{events}], notes:[{tick,dur,ch,pitch,vel,track}], tempo_map, metre_map, ppq}` | `smf.read/notes/tempo_map/metre_map` (e01, e02, e07, e17, e64) | src/midi/smf.cpp |
| 2 | new `studio smf diff` | `--a F --b G [--what events\|notes\|maps]` | `{identical, first_difference:{track,index,a,b}, f1:{onset,pitch}}` | `smf.first_difference`, e07 diff and F1 | src/midi |
| 3 | new `studio smf write` | `--from notes.json --out F.mid [--like SONG]` | `{out, sha256, tracks, notes}` | `smf.write`, e59 `write_smf`, validity `smf_bytes` | src/midi |
| 4 | new `studio mgl ablate` | `--input PLAN --kind flat\|looped\|no-theme\|no-register --out F` | `{status: ablated\|not_applicable, sections_before, sections_after, out, sha256}` | e02 `flat/looped/no_theme/no_register` and statement parsing | src/mgl |
| 5 | new `studio plan set` | `--input PLAN --param density\|energy\|tension\|velocity\|swing --value V [--section S] [--probe] --out F` | `{changed:[{line,item,old,new}], probe_track, out, sha256}` | e03 `edit_plan`, probe tracks | src/mgl |
| 6 | new `studio analyze form-score` | `--input F.mid --target AABA` | `{bars, boundaries:[...], labels:"ABA", count_ok, order_ok, score}` | e02 `bar_vectors/segment/form_score` | src/analysis/structure_adherence.cpp |
| 7 | new `studio lab control` | `--kind constant\|arpeggio\|random --like SONG --seed S --out F.mid` | `{kind, seed, bars, tempo, metre, out, sha256}` | e59 trivial generators and SMF writer | src/generators |
| 8 | new `studio lab perturb` | `--input F.mid --kind displace\|transpose-top\|jitter --strength 1..3 --seed S --out G` | `{kind, strength, moved_notes, out, sha256}` | e64 perturbations, e02 RT-C17-1 swap | src/analysis/transform_suite.cpp |
| 9 | new `studio lab lock-cases` | `--input SONG --seed S --classes ...` | `{cases:[{id,class,lock:{track,bars},target,change}], cases_sha256}` | e06 `make_cases` geometry, e60 `make_cases` | src/analysis (case generation) |
| 10 | new `studio lab seam-table` | `--input PLAN --seeds ... --mode default\|boundary-aware` | `{boundaries:[{section_pair,seed,pac,iac,hc,defined,density_per_bar,realised_ok}]}` | e17 seam rows and realisation checks | src/analysis/seam_metrics.cpp |
| 11 | ext `studio auto log --trace` | `--project P --arm L\|R\|G\|S` | `{evaluations:[{i, best_so_far, share, stop_rule_fired}], anytime_auc}` | e29 trace building and AUC | src/composer (auto loop log) |
| 12 | new `studio lab attributes` | `--brief SIDECAR --score F.mid [--plan P]` | `{attributes:[{name, stated, realised, met}], key_met, tempo_pass, metre_pass}` | `corpus.key_met`, e56/e57/e63 attribute verdicts | src/analysis/brief_adherence.cpp |
| 13 | ext `studio theory key --batch` | `--inputs list.json --estimator ...` | `{rows:[{input, key, ties, acceptable_hit}]}` | e52 per-passage loop | src/analysis/key_estimate.cpp |
| 14 | ext `studio validity levels --summary rho` | as now, plus `--summary` | adds `{song_rho:{construct/metric: signed_rho}}` | e43 `signed_rho/song_rows` | src/analysis/metric_validity.cpp |
| 15 | new `studio lab check-set` | `--manifest M --regenerate-from ...` | `{matches, expected_sha256, actual_sha256, differing:[...]}` | e43 `freeze_check`/`level_manifest`, e06/e60 cases vs manifest | src/analysis |
| 16 | new `studio theory fixtures` | `generate --split dev\|test --out DIR`, `check`, `check-definitions`, `write-manifest` | `{split, passages, groups:[{id,sha256}], manifest_sha256}` | validity.py theory generator and v2 relabelling | src/theory |
| 17 | new `studio validity critique-set` | `write --facts DIR --out DIR`, `check` | `{statements, labels:{supported,contradicted,unsupported}, manifest_sha256}` | validity.py critique | src/analysis/critique_faults.cpp |
| 18 | new `studio validity paraphrase-audit` | `--briefs DIR --paraphrases DIR` | `{pairs:[{id, mentions, problems}], set_sha256}` | validity.py paraphrase audit | src/composer/brief |
| 19 | new `studio corpus` | `census`, `read --source ID`, `taxonomy`, `holdout-verify` | `{sources:[{id,records,sha256}], duplicates, conflicts}` and taxonomy rows | corpus.py | src/analysis (recorded corpus reader, JSON only) |

Under **option A** (stats.py ported), these are added as well (src/analysis/experiment_stats.cpp, which extends
`paired_stats.h`):

| # | Command | Inputs | Result sketch | Replaces |
|---|---|---|---|---|
| 20 | new `studio stats paired` | `--input diffs.json [--clusters] [--test wilcoxon\|sign\|permutation] [--alternative] [--hl] [--resamples N --seed S] [--mde-power 0.8] [--tost-margin m]` | `{n, zeros, p_greater, p_less, p_two_sided, method, hl:{estimate, interval, method}, mde, mde_note, tost:{outcome, interval90}}` | `one_sided`, `shift`, `mde_at`, `tost_row` copies; Wilcoxon, sign, HL, TOST |
| 21 | new `studio stats proportion` | `--k --n [--p0] [--alternative] [--clusters]` or a 2x2 table | `{estimate, wilson, p_exact, rule_of_three, mde}` or `{risk_difference, mcnemar, fisher, odds_ratio}` | Wilson, binomial, McNemar, Fisher, Newcombe |
| 22 | new `studio stats association` | `--table T --method spearman\|kendall\|icc\|auc [--clusters] [--matrix] [--effective-number]` | `{estimate, interval, n_units, n_clusters}` or `{matrix, eigenvalues, clusters, effective_number}` | Spearman, Kendall, ICC, AUC, Cliff, matrix, linkage, effective number |
| 23 | new `studio stats adjust` | `--registry R --p p.json` | `{families:[{id, method: holm\|bh, members:[{key, p, adjusted, rejected, not_run}]}]}` | `adjust_families`, `holm`, `bh` |
| 24 | new `studio stats power` | `--entry Exx \| --design D` | `{kind, n, alpha, effect, power, mc_se, n_for_08, mde, retrodesign}` | power section, `size_entry` |
| 25 | new `studio stats multiverse` | `--declaration D --raw R --frozen-estimate x` | `{specifications, share_same_sign, share_p05, median, range, label}` and the SVG | `specification_curve`, `curve_svg` |
| 26 | new `studio stats validate` | `[--simulate]` | `validated_methods.json` body | `validate_main`, coverage simulation |

#### 3.3 mg_evidence commands (tools/evidence, links mg_core, no Qt, no network)

| # | Command | Inputs | Result sketch | Replaces |
|---|---|---|---|---|
| 27 | `mg_evidence freeze check\|write` | entries file | `{entries:[{id,sha256,status}], registry_sha256, refusals:[...]}` | freeze.py |
| 28 | `mg_evidence registry check\|write\|order\|reuse-key` | registry, entries | `{order:[...], reuse_keys:{Exx: sha256}, problems}` | evidence.py registry, plan, order, reuse |
| 29 | `mg_evidence preflight --entry Exx` | entry, build dir | `{checks:[{name: freeze\|analysis\|rules\|build\|fixture\|clean\|methods, status, detail}]}` | run_experiment.py `check_*` |
| 30 | `mg_evidence result check --entry Exx --result R` | result.json, registry, validated methods | `{valid, problems, cluster_minimum, wording:[...]}` | `validate`, `wording_problems`, `check_cluster_counts`, `evidence.py wording` |
| 31 | `mg_evidence transcript verify` | session folder | `{chain_ok, head, schema_problems, rejections}` | studio.py `op verify` chain and schema |
| 32 | `mg_evidence bundle write\|verify\|compare` | run folder or bundles | `{content_root, files:[{path,sha256}], volatile:[...]}` / `{identical, first_offset per file, env_fields}` | bundle, verify, cleanroom compare |
| 33 | `mg_evidence selfcheck --phase pre\|post` | run folder | `{phase, findings:[...], outbound_connections: 0}` | preflight/postflight |
| 34 | `mg_evidence lineage write\|query\|check` | bundle, tables | PROV-JSON records, `{ok, broken:[...]}` | lineage |
| 35 | `mg_evidence claims holm\|table` | registry, results | family table, claim table (MD + JSON) | claims |
| 36 | `mg_evidence tables render\|drift` | table specs, results, manuscript (read only) | fragments and `numbers.md`, `{outcome: clean\|drift, items}` | tables, drift-check |
| 37 | `mg_evidence results write\|check` | results folder | registry.json and registry.md | results registry |
| 38 | `mg_evidence cards fold\|check` | E41/E43/E44 results | card-results files and `index.json` | validity fold, summary-check |
| 39 | `mg_evidence build freeze\|check` | commit, preconditions | evidence-build.json, `{record, after_products, configurations}` | build-freeze, build-check |
| 40 | `mg_evidence citations check` | bib, manuscript (read only) | `{keys, problems}` | citations.py (only if Q5 = yes) |

`cli-reference` (class c) becomes one more output target of the existing catalog page generator. That is an
extension, not a new command.

**Count.** 14 new studio commands plus 3 extensions (#11, #13, #14), 14 `mg_evidence` subcommands (#27-#40, one new
executable) and 1 generator extension: **28 new commands and 4 extensions**. Option A adds 7 `studio stats` commands,
giving **35 new commands**.

What stays in Python after the move:
- `run_experiment.py`: about 600 lines (Context, calls, rendering).
- `evidence.py`: about 900 lines (`run-all`, journal, clean-room driver, reproduce, release orchestration).
- `studio.py`: about 1,550 lines (operator plus client).
- One small `experiment.py` helper (`ok(env)`, `write(name, obj)`, `paired_test(...)`). It replaces the copies in
  section 1.2 and is added to `run_experiment.py` rather than a new file, per the "few files" rule.

---

### 4. Worked examples

#### 4.1 E35 schema fuzz census: already simple (153 lines, unchanged shape)

Today: `analyze` â†’ `ctx.studio(toolsafety audit)` â†’ `ctx.studio(toolsafety fuzz --tools all --per-tool 200)` â†’
per-class counts â†’ `stats.wilson` â†’ write three JSON files â†’ outcome. The C++ does the fuzzing and the oracle. This is
the target shape: one CLI call per arm, counts, one registered statistic. It needs no change beyond using the shared
`write` helper.

#### 4.2 E02 plan ablation suite: input-heavy (616 lines â†’ about 90)

Today's call graph:

```
analyze
â”œâ”€ s3_units / recorded_units â”€ corpus.load (R6-220 loader), sidecar_attrs
â”œâ”€ write_plans â”€ statements â†’ clauses â†’ sections â†’ flat | looped | no_theme | no_register   (MGL rewriting in Python)
â”œâ”€ ctx.studio(metrics card --all)                                                          (metric families)
â”œâ”€ run_unit (per unit x arm x seed)
â”‚   â”œâ”€ ctx.studio(reproduce --mgl)                                                         (compile check)
â”‚   â”œâ”€ ctx.studio(snapshot --out F.mid)
â”‚   â”œâ”€ smf.read â†’ bar_ticks â†’ bar_vectors â†’ cosine â†’ segment â†’ form_score                  (segmentation in Python)
â”‚   â”œâ”€ ctx.studio(adherence) â†’ corpus.key_met
â”‚   â””â”€ ctx.studio(metrics --seeds)
â”œâ”€ red_team_loop, red_team_swap â”€ swap_notes + smf.write                                   (SMF writing in Python)
â””â”€ summarise â”€ paired â†’ one_sided (wilcoxon | sign) â†’ shift (HL) â†’ mde_at (power search) â†’ tost_row â†’ offtarget
```

Target (sketch; the names follow section 3; `S` is `ctx.studio` returning the result or None):

```python
"""E02 plan ablation suite: does removing form from a plan lower brief-level form adherence?"""
from run_experiment import write, paired_test, S
import corpus

ARMS = ["full", "flat", "theme", "register", "looped"]
KIND = {"flat": "flat", "theme": "no-theme", "register": "no-register", "looped": "looped"}

def analyze(ctx):
    units = corpus.s3_units(ctx)                                    # 24 S3 songs, 5 seeds each, form target
    rows = []
    for u in units:
        for arm in ARMS:
            plan = u.plan if arm == "full" else ctx.out(f"{u.id}-{arm}.mgl")
            if arm != "full" and S(ctx, "mgl", "ablate", input=u.plan, kind=KIND[arm], out=plan)["status"] != "ablated":
                continue
            if S(ctx, "reproduce", mgl=plan, seed=u.seeds[0]) is None:
                rows.append(dict(unit=u.id, arm=arm, status="uncompilable")); continue
            for seed in u.seeds:
                mid = ctx.song_path(arm, u.id, seed)
                S(ctx, "snapshot", input=plan, seed=seed, out=mid, overwrite=True)
                form = S(ctx, "analyze", "form-score", input=mid, target=u.target)
                attr = S(ctx, "lab", "attributes", brief=u.brief, score=mid, plan=plan)
                rows.append(dict(unit=u.id, arm=arm, seed=seed, score=form["score"], key_met=attr["key_met"]))
    write(ctx, "realisations.json", rows)
    primary = paired_test(ctx, rows, "full", "flat", value="score", alternative="greater",
                          hl=True, mde_power=0.8)                   # one call: exact Wilcoxon (or sign fallback), HL, MDE
    secondaries = [paired_test(ctx, rows, "full", a, value="score", id=f"E02.secondary.{a}") for a in ("theme", "register")]
    offtarget = [paired_test(ctx, rows, "full", a, value="key_met", tost_margin=0.05) for a in KIND]
    outcome = "support" if primary["p_greater"] < 0.05 and primary["hl"]["estimate"] > 0 else "null"
    return {"outcome": outcome, "primary": primary, "secondaries": secondaries,
            "secondary": {"offtarget": offtarget}, "coverage": rows}
```

The rewriting, segmentation and SMF swap disappear into `mgl ablate`, `analyze form-score` and `lab perturb`. The
red-team checks (RT-C15-1, RT-C17-1) become two more 3-line loops over `lab perturb`. The S1/S2 strata reuse the same
loop with `corpus.recorded_units`.

#### 4.3 E43 known-groups and graded sensitivity: statistics-heavy (368 lines â†’ about 70)

Today's call graph:

```
analyze(ctx, holdout)
â”œâ”€ holdout_songs (folder parameter, synthetic stand-in in tests)
â”œâ”€ stratum_songs H and M â”€ plant â†’ ctx.studio(validity levels --input --seed)    (per song x seed)
â”‚   â””â”€ nested dict building, control_value (constant and random control metrics)
â”œâ”€ song_rows â”€ signed_rho â†’ stats.spearman, stats.mean                            (per song, per construct/metric)
â”œâ”€ level_manifest + freeze_check (sha256 of the regenerated level set vs MG-717 frozen)
â”œâ”€ metric_rows â”€ monotonicity, permutation p, BH, known_groups AUC, Cliff's delta, cluster bootstrap
â””â”€ primary: one_sided (wilcoxon | sign) â†’ stats.hodges_lehmann â†’ mde_at
```

Target:

```python
"""E43 known-groups and graded sensitivity: do metrics move with planted construct levels on the holdout?"""
from run_experiment import write, one_sample_test, S

SEEDS, THRESHOLD = [20261203, 20261204, 20261205], 0.8

def song_values(ctx, songs):
    rows = []
    for song in songs:
        per_seed = [S(ctx, "validity", "levels", input=song, seed=s, summary="rho") for s in SEEDS]
        if None in per_seed:
            rows.append(dict(song=song.stem, status="excluded")); continue
        rho = [r["song_mean_signed_rho"] for r in per_seed]          # C++: direction-signed Spearman per construct
        rows.append(dict(song=song.stem, status="ok", value=sum(rho) / len(rho) - THRESHOLD,
                         controls=per_seed[0]["controls"]))
    return rows

def analyze(ctx, holdout=None):
    h = song_values(ctx, ctx.holdout_songs(holdout))
    m_ok = S(ctx, "lab", "check-set", manifest="tests/r6/metamorphic/levels/frozen.json")["matches"]
    m = song_values(ctx, ctx.main_songs()) if m_ok else []
    write(ctx, "songs.json", h + m)
    if any(c["verdict"] == "holds" for r in h if r["status"] == "ok" for c in r["controls"]):
        return {"outcome": "not_estimable", "reason": "void: a control metric met the monotonicity rule"}
    d = [r["value"] for r in h if r["status"] == "ok"]
    primary = one_sample_test(ctx, d, alternative="greater", hl=True, mde_power=0.8)
    outcome = ("support" if primary["p_greater"] < 0.05 and primary["hl"]["estimate"] > 0 else
               "contrary" if primary["p_less"] < 0.05 and primary["hl"]["estimate"] < 0 else "null")
    return {"outcome": outcome, "primary": primary, "secondary": {"main_set_matches": m_ok}, "coverage": h + m}
```

`paired_test`/`one_sample_test` call `stats.py` in process under option B, or `studio stats paired` under option A.
The script reads the same either way. Per-metric verdict tables (`metric_rows`) move into the `--summary` output of
`validity levels`, and the script only copies them into `metrics.json`.

---

### 5. Migration and acceptance plan

#### 5.1 Acceptance rule (per migrated experiment)

1. Run the migrated experiment through the new CLI **on the frozen evidence-build inputs**: the evidence build of
   record (`evidence-build.json`), the same fixtures, seeds and recorded sources.
2. Its new `result.json`, `raw.json` and stored songs (`songs/index.csv` sha256) must equal the Round 6 run of record
   **byte for byte**. Where floating-point order legitimately changes, they must be equal **within a declared
   tolerance**. The tolerance is declared per field before the re-run, in a research-owned rules file (see Q3), and
   never widened after a mismatch.
3. Run-of-record outputs are **never overwritten**. Re-runs write to a new run folder, and `mg_evidence bundle compare`
   is the comparator (content part only; environment fields listed apart).
4. A mismatch is fixed in the new code, never in the record. Only after a passing comparison may the old Python of that
   experiment be removed, in a separate commit.
5. **Research reviews** every migrated script for readability and checks the comparison log before the removal
   commit.
6. Shared modules move only when every experiment that uses them has passed (for example `smf.py` goes after e01, e02,
   e07, e17 and e64).

#### 5.2 Feature groups (about 5 features each, 4-6 h; CLAUDE.md feature-group rule)

| Group | Features | Est. | Depends on | Files (disjoint) |
|---|---|---:|---|---|
| G1 Evidence core | `mg_evidence` skeleton + `freeze`, `registry`, `preflight`, `result check`, `transcript verify` | 6 h | - | tools/evidence/ |
| G2 Evidence pack | `bundle` + `selfcheck`, `lineage`, `claims`, `tables` + `drift`, `results` + `cards` | 6 h | G1 | tools/evidence/ (new files) |
| G3 Music inputs | `smf dump/diff/write`, `mgl ablate`, `plan set`, `lab control`, `lab perturb` | 5 h | - | src/midi, src/mgl, src/generators, src/cli |
| G4 Analysis outputs | `analyze form-score`, `lab seam-table`, `lab lock-cases`, `lab attributes`, `auto log --trace` | 6 h | - | src/analysis, src/cli |
| G5a Theory fixtures | `theory fixtures generate` (v1), `check`, `write-manifest`, `check-definitions`, v2 relabelling | 6 h | - | src/theory |
| G5b Validity sets | `critique-set`, `paraphrase-audit`, `check-set`, `validity levels --summary`, `theory key --batch` | 5 h | - | src/analysis |
| G6 Corpus and build | `corpus census/read/taxonomy/holdout-verify`, `build freeze/check`, catalog generator target, (`citations`) | 6 h | G1 | src/analysis (corpus), tools/evidence/build |
| G7a Stats I (option A only) | `stats paired`, `proportion`, `association`, `adjust` | 6 h | - | src/analysis/experiment_stats |
| G7b Stats II (option A only) | `stats power`, `multiverse`, `validate` (+ simulation) | 6 h | G7a | src/analysis/experiment_stats |
| M1..M8 Script migration | 42 experiments (e32 added) in 8 waves of about 5. M1: e02, e06, e17, e29, e59 (research's top five). M2: e43, e63, e57, e52, e31. M3-M8: the rest, smallest last. | 8 x 4 h | the commands each wave uses | scripts/experiments/eNN/ |
| R Removal | slim `run_experiment.py` and `evidence.py`, delete `smf.py`, the validity generators and the duplicated helpers, update the README | 4 h | all M waves passed | scripts/experiments/ |

Total: about **82 h under option A** (70 h under option B). Order: G1, G3, G4, G5a, G5b and G7a can start in parallel.
Then G2, G6 and G7b. Then M1..M8 as their commands land (M1 needs G3 + G4), and R last.

#### 5.3 Risks

| Risk | Why | Mitigation |
|---|---|---|
| Float determinism, Python vs C++ | Python `math.erfc/exp/lgamma/log` call the CRT, and so does MSVC, but not always with the same last bit. `sum` order, `sorted` stability on ties, and Python's correctly rounded `float.__repr__` vs C++ formatting can all change bytes. `stats.py` already sums left to right "as std::accumulate". | Use `core/portable_math.h` for log/sin/cos and add portable exp, erfc and lgamma there. Keep the summation order of the Python reference. Print floats with shortest round-trip (`std::to_chars`) to match `repr`. Declare per-field tolerances only where the order must change, before the re-run. |
| Bootstrap RNG | Most resampling uses `RandomStream` (xoshiro256**), already shared with core. But the power simulation, the permutation test and the multiverse sample (>512 specifications) use Python `random.Random` (Mersenne Twister + `_randbelow` rejection). | Reproduce MT19937 and `_randbelow` exactly in C++ (`std::mt19937` matches the generator, but `getrandbits`/`_randbelow` and `random()` need exact ports), or keep those three paths in Python (option B). Simulations take 10,000 replications, so a 1-ulp difference changes nothing statistically but breaks byte identity. |
| Validated-method registry (MG-714/MG-721) | `validated_methods.json` binds each method id to a `stats.py` function checked against reference files. A C++ port would be a new implementation of a validated method. | Under option A, re-validate every id against the same `tests/r6/stats/reference/*.json` (tolerance 1e-6 closed form, 0.01 resampled), plus a parity test C++ vs Python on every reference case. Record the binding change in `validated_methods.json` with a deviation entry. Never bind a validated id to an unvalidated function during the transition. |
| Frozen-hash governance | `frozen.json` holds entry and analysis hashes. `multiplicity_registry.json`'s sha256 sits in `frozen.json`. `run_experiment.py` refuses a changed analysis (`check_analysis`). The theory, critique and paraphrase fixtures are pinned by group hashes. | A migrated analysis is a new analysis file. It gets a **deviation entry** `{date, reason, old, new}` added in the amendment window, and it never edits the Round 6 record. Generated fixtures must regenerate **byte-identically** from C++ (`studio theory fixtures check` compares with the committed manifest). A different byte is a defect, not a new version. |
| Independence of oracles | `theory_reference/` and `tests/r6/stats/stats_reference.py` exist so that the product does not check itself. | They are not migrated (class b). If stats.py is ported (option A), the Python stats becomes a second implementation and can serve as the parity oracle until removal. |
| Scope creep into Round 6 | Product commands added before the runs of record would change the evidence build's inputs. | Nothing merges before the runs of record (owner timing). Round 7 ids only. |

---

### 6. Open questions

#### For the owner

**Q1. stats.py: port to C++ (A) or keep as one reviewed Python module (B)?** Research suggests B. This note does not
decide.

| | (A) C++ port as `studio stats ...` | (B) one reviewed Python module |
|---|---|---|
| Readability | Experiment scripts read the same either way (a single `paired_test(...)` call). The statistics themselves move from about 2,200 lines of plain Python into C++, which fewer readers can review line by line. | The statistics stay readable as plain standard-library Python, next to the scripts that use them. That suits statistical reviewers and the paper's appendix. |
| Verification | A second implementation is needed. The Python can serve as the parity oracle during the transition, and `governance.r6_stats_parity` grows to cover every method. Tests run in CTest beside the C++. | It is already verified against published worked examples and enumeration scripts (MG-721), and is parity-checked against `paired_stats.h` for the shared subset. No new verification work. |
| Float determinism | Byte identity with the run of record needs exact ports of CRT behaviour (erfc, lgamma, exp), summation order, float printing and Python's Mersenne Twister in three paths. Any gap needs a declared tolerance. | No change. The run-of-record numbers come from the same code, so byte identity is automatic. |
| MG-714 / MG-721 validated methods | Every validated id must be re-validated and re-bound (multiverse, MG-714, included), with a deviation entry. There is a risk of a window where a bound id has no validated function. | The registry is unchanged and the bindings stay. |
| Cost | About 12 h (G7a + G7b) plus parity tests and re-validation. | 0 h. The 7 `studio stats` commands are not built. The C++ side keeps only `paired_stats.h` for product use. |

**Q2. `mg_evidence` as a new executable, or subcommands of `mg_ledger`?** The proposal is a separate tool (the evidence
pack is not the execution ledger), built and tested the same way.

**Q3. Where are the float tolerances declared?** Research's input names docs/lab/paper/v2/reproduction-rules.md, which
does not exist on main at c9de1e5fb (reproduction-plan.md does). Who writes it, and must it be committed before the
first migration wave?

**Q4. Which experiments move?** Should the five already near target (e34, e35, e36, e41, e65; 128-204 lines) stay
untouched apart from the shared helper, so that their run-of-record analyses keep their hashes?

**Q5. Paper tooling.** Should `citations.py` (paper-side, 463 lines) move into `mg_evidence`, or stay Python as
research-adjacent tooling?

#### For research

**R1.** Is the target shape in 4.2/4.3 (the outcome rule visible in the script, everything else behind one call)
readable enough? Should `paired_test` print its method choice (Wilcoxon vs sign fallback) in the result?

**R2.** Must the stored songs (`songs/index.csv` sha256) also be byte-identical on re-run, or only result.json and
raw.json? Research's input lists all three. That means migrated generators (`lab control`, `lab perturb`, `mgl
ablate`) must produce identical bytes, not just equivalent music.

**R3.** For the generated fixtures (theory passages, critique statements, paraphrase audit): is regeneration
byte-identical from C++ the acceptance rule, or may C++ write a new fixture version with its own manifest and a
recorded deviation?

**R4.** Where should `corpus.py`'s redaction guard and "single reader" rule be enforced after the move? In the C++
reader with a governance test that no other code reads `corpus_sources.json`?

## Round 7 amendment window 2026-12-07: ledger commands for the lead

These are the ledger steps for the plan changes in [round7-plan.md](round7/round7-plan.md) section 11 and the matching
autocreator.md phase intros. All of them are lead decisions and reversible. Only the lead writes the ledger, from the
main checkout, between gates, after this branch (docs/r7-amendments-1207) is merged. Nothing here was run by the
agent that prepared the branch. It ran only the read-only checks listed at the end.

`mg_ledger` below means `build/windows-msvc/Release/mg_ledger.exe` (run from the repository root). Commands are in
the order to run them.

### What the tools allow (read before choosing)

- **Suffix ids are not ledger ids.** The plan parser (`^#### (MG-\d{3}) — `), the id check in tools/ledger/round.cpp
  (three ASCII digits), `mg_ledger bind` and the premerge folder pattern (`^specs/\d+-mg-(\d+)-`) accept only
  three-digit ids. MG-954b, MG-959b and MG-963b cannot be appended, bound or given a `specs/NNNb-...` folder that the
  tools recognise. Earlier splits took the next free number (MG-869b became MG-870, MG-893b became MG-896). Today the
  only free numbers are MG-994..MG-999, which round7-plan.md reserves for freeze-critical fixes (risk R9).
- **Predecessor edits need an amendment with a new id.** Pending amendment records change predecessors only through
  `predecessor_edits` of an amendment declared in `AMENDMENTS()` (tools/ledger/round.cpp, a build input). The id map
  reader skips an amendment with no ids. `mg_ledger set` has no predecessor option.
- **Notes are compared.** `governance.round6_migration` compares each record's `notes` with the amendment manifest.
  Use `--next` (next_action) or `--divergence`, never `--note`, for these records (the MG-801 lesson, 2bdad2d0d).

So there are two ways forward. Option A is what the plan text on this branch describes and needs no build-input
change. Option B gives real ids and real predecessors, but it spends three reserved ids and changes mg_ledger.

### Option A (recommended now, as written in the plan): next_action notes, parent records cover both parts

The plan text is already merged with this branch. These `set` calls keep each record `pending` and replace only
next_action (and updated_utc). Each text starts with the current value, which is "bind feature and execute actual
SpecKit workflow" for all seven records on main 886720e35.

```
mg_ledger set MG-950 pending --next "bind feature and execute actual SpecKit workflow; also waits for MG-910 (amendment window 2026-12-07, lead decision, reversible; round7-plan.md section 11.2: the predecessor list is unchanged because a predecessor_edits entry needs an amendment with a new id)"
mg_ledger set MG-954 pending --next "bind feature and execute actual SpecKit workflow; split under cycle-time rule 7 (amendment window 2026-12-07, lead decision, reversible; round7-plan.md section 11.1): this record covers the port (evidence.r7_reproduce) and plan sub-id MG-954b, the reproduction-rules tracks layer (evidence.r7_reproduce_tracks, pre-specced tasks T015-T018); recorded pass only on a gate that contains both parts; also waits for MG-950, MG-911, MG-914 and MG-916 (section 11.2)"
mg_ledger set MG-955 pending --next "bind feature and execute actual SpecKit workflow; also waits for MG-910, MG-950, MG-954 (both parts) and MG-916 (amendment window 2026-12-07, lead decision, reversible; round7-plan.md section 11.2)"
mg_ledger set MG-959 pending --next "bind feature and execute actual SpecKit workflow; split under cycle-time rule 7 (amendment window 2026-12-07, lead decision, reversible; round7-plan.md section 11.1): this record covers op new-experiment/freeze and plan sub-id MG-959b, the reproducibility lint scanner (pre-specced tasks T010-T014); recorded pass only on a gate that contains both parts"
mg_ledger set MG-963 pending --next "bind feature and execute actual SpecKit workflow; split under cycle-time rule 7 (amendment window 2026-12-07, lead decision, reversible; round7-plan.md section 11.1): this record covers run_experiment.py slim (research.r7_runner_slim, governance.r7_no_duplicate_checks) and plan sub-id MG-963b, studio.py forwarding to mg_evidence op; recorded pass only on a gate that contains both parts"
mg_ledger set MG-965 pending --next "bind feature and execute actual SpecKit workflow; also waits for MG-914, MG-917, MG-927 and MG-962 (amendment window 2026-12-07, lead decision, reversible; round7-plan.md section 11.2)"
mg_ledger set MG-985 pending --next "bind feature and execute actual SpecKit workflow; completion takes the WSL trial findings T010, B2 (metric_rhythm.cpp cast), B3 (raw CR bytes in src/orchestration/critique_counterfactual.cpp and tests/core_standalone/mgl_theme_follow_check.cpp) and the GCC warnings in generators, analysis and midi (amendment window 2026-12-07, lead decision, reversible; round7-plan.md section 11.3; other findings go to chores C45-C48); scope and acceptance text unchanged"
```

MG-953 needs no command: its predecessors already are MG-910 and MG-950. MG-960 and MG-964 need none either. They
list MG-954 and MG-959, whose records now pass only with both parts.

Then:

```
mg_ledger validate
mg_ledger lint --base HEAD
mg_ledger evidence
mg_ledger owner-review --write
ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8
```

Run the ctest line through the build token, at below-normal priority, as CLAUDE.md says. Commit the ledger,
docs/lab/engineering/reports/feature-evidence.md and docs/lab/engineering/rounds/round2/owner-review.md as one record
commit and push it.

Two things to check after the `set` calls, because the agent could not run them:

- `set` calls `fillStarted`. specs/985-mg-985-mg-core-gcc-clang-part-2 exists on main, so MG-985 may get a
  `started_utc` from its started.json. That is a progress field, not an identity field, but look at the diff.
- The 2026-12-06 next_action edits of MG-785 and MG-769 left `updated_utc` null; `set` fills it. Neither field is
  in the identity set that `governance.round6_migration` compares.

### Option B (if the lead wants ledger ids for the split parts): amendment r7split1207

This spends three reserved ids, so it needs a lead decision that changes round7-plan.md risk R9 and section 3
criterion (4) (MG-997..MG-999 would stay reserved). The template is e6bbd7421 (e44family1206). Run it as one
build-input change on a branch, gated:

1. tools/ledger/round.cpp `AMENDMENTS()`: append
   `{"r7split1207", "2026-12-07", "<provenance: lead amendment window 2026-12-07 (throughput rule 4, cycle-time rule 7): MG-954b, MG-959b and MG-963b become MG-994, MG-995 and MG-996; dependency notes of MG-950, MG-954, MG-955 and MG-965; engineering-only, no research id>", true, {}, "", "", {"MG-994", "MG-995", "MG-996"}, {{"MG-950", {}, {"MG-910"}}, {"MG-954", {}, {"MG-950", "MG-911", "MG-914", "MG-916"}}, {"MG-955", {}, {"MG-910", "MG-950", "MG-954", "MG-916"}}, {"MG-965", {}, {"MG-914", "MG-917", "MG-927", "MG-962"}}}}`.
   Order the added predecessors exactly as here: `applyPredEdit` appends them, and the plan dependency lines must give
   the same set.
2. Update tests/ledger_cpp/expected/extend/64-amend-earlier-missing.txt and 65-amend-unknown.txt, which list the
   amendment names.
3. docs/lab/engineering/rounds/round6/id-map.json: append the matching `amendments` header (`name`, `date`,
   `provenance`, `first` MG-994, `last` MG-996, `count` 3, `research` "none", `predecessor_edits` as in step 1), or
   write it with `mg_ledger round amend apply --amendment r7split1207`.
4. autocreator.md: a phase intro, the three entries `#### MG-994 — ...`, `#### MG-995 — ...` and `#### MG-996 — ...`
   with `**Dependency:**` lines (MG-994: MG-954; MG-995: MG-959; MG-996: MG-963) and their scope and acceptance taken
   from section 11.1, index rows and counts. Add the predecessors of step 1 to the dependency lines of MG-950, MG-954,
   MG-955 and MG-965. Update README counts. Change "plan sub-id MG-954b" and the others to the new ids in round7-plan.md
   and autocreator.md.
5. Rebuild mg_ledger (`cmake --build --preset windows-msvc-release --target mg_ledger`, through the build token), then:

```
mg_ledger amend-round6 --amendment r7split1207 --write-manifest
mg_ledger amend-round6 --amendment r7split1207 --dry-run
mg_ledger amend-round6 --amendment r7split1207
mg_ledger amend-round6 --check-manifest
mg_ledger set MG-960 pending --next "bind feature and execute actual SpecKit workflow; also waits for MG-994 and MG-995 (amendment r7split1207: the validator refuses later ids as predecessors)"
mg_ledger set MG-964 pending --next "bind feature and execute actual SpecKit workflow; also waits for MG-994 (amendment r7split1207: the validator refuses later ids as predecessors)"
mg_ledger set MG-965 pending --next "bind feature and execute actual SpecKit workflow; also waits for MG-996 (amendment r7split1207: the validator refuses later ids as predecessors)"
mg_ledger set MG-985 pending --next "<as in option A>"
mg_ledger validate
mg_ledger lint --base HEAD
mg_ledger evidence
mg_ledger owner-review --write
ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8
```

   The implement agents then create specs/994-mg-994-..., specs/995-mg-995-... and specs/996-mg-996-... from the
   moved tasks. The MG-955 edit adds MG-954, and MG-960, MG-964 and MG-965 wait for MG-994..MG-996 through
   next_action.

### Not ledger work in this window

- Wording fixes (round7-plan.md section 3 (e), autocreator.md header): plan prose only. No identity field, no FR or
  SC id. No `mg_ledger wording` is needed, because no feature has passed with this text.
- C45-C48 (Linux chores): chore branches gated like other chores; no MG ids, no ledger records.
- The paper folder move: it lands separately with the C39 repath (chore/paper-moves-eng). Nothing is repathed here.

### Checks the preparing agent ran (read-only)

The results are in the branch hand-back. These were `mg_ledger --root <worktree> validate` and
`governance.round6_migration`'s driver (`tests/repo_check/drivers/r6-277-jobs.cmake` with `MG_RC_ROOT` set to the
worktree and copied binaries). Both ran against the branch's own files, not the main checkout's.

## WSL Linux dev trial, 2026-12-07 (observation only)

Not Track B evidence and not a run of record: a dev-only build trial of main 47fcf4b79 on WSL Ubuntu 24.04 (GCC 13.3,
CMake 3.28.3, Qt 6.8.3 gcc_64), with a local, uncommitted 115-line patch so the build could get further. No holdout,
keys, registered inputs or MidiGenesis-out were used. Fixes go to the owning Round 7 Linux features (MG-985 for mg_core
GCC errors and warnings; new L5 ids for areas whose features already passed), never ad hoc; every fix keeps Windows
outputs byte-identical (platform seam, no scattered `_WIN32`).

Routing (lead decision 2026-12-07, reversible): no new L5 ids; MG-994..MG-999 stay reserved. The findings go to
MG-985 completion and chore groups C45-C48, as listed in [round7-plan.md](round7/round7-plan.md) section 11.3.

Result: configure ok once libxkbcommon-dev is installed (linux-ci fixed in 21258f82c); build fails in 25 targets after
the local patch; ctest on the partial build 1110 passed, 180 failed, 3 segfaults, 506 not run of 1799.

### Build blockers (root causes)

| # | Location | Cause | Area | Proposed fix |
|---|---|---|---|---|
| B1 | tools/repo_check/helpers/py_json.h:387 | default argument `Value def = Value()` inside class with default member initializers (CWG1397); cascades through every repo_check check | repo_check | `get(key)` and `get(key, def)` overloads |
| B2 | src/analysis/metric_rhythm.cpp:216 | functional cast `long long(x)` | mg_core analysis (MG-985) | `static_cast<long long>` |
| B3 | src/orchestration/critique_counterfactual.cpp:174, tests/core_standalone/mgl_theme_follow_check.cpp:45 | raw CR byte inside a char literal | mg_core (MG-985), tests | `'\r'`; add a repo_check rule rejecting raw CR in sources |
| B4 | src/mcp/rhythm_tools.cpp:237 | `std::lround` without `<cmath>` | mcp | include `<cmath>` |
| B5 | src/cli_ws/ws_cli.cpp:798 | `std::filesystem::file_type::junction` (MSVC only); `midigenesis_ws` never builds, ~130 tests fail | studio hosts / platform seam | junction test behind the platform seam |
| B6 | tests/tools/fake_fluidsynth.cpp:13, :54 | `__declspec(dllexport)`, `fopen_s` | test portability | visibility attribute via a test export macro; `fopen` |
| B7 | tests/tools/adversarial_worker.cpp | winsock2.h | test portability | POSIX sockets behind a seam, or windows_only |
| B8 | tests/tools/regression_tool.cpp:501 | `gmtime_s` | test portability | platform seam (gmtime_r) |
| B9 | windows.h without a seam: tests/cli/studio/script/kill_census.cpp:40, tests/fault/fault_child_support.h:13, tests/tools/{bench_tool,frame_budget_bench,interaction_latency_bench,memory_budget_bench,startup_resume_bench,studio_baseline,workspace_scale_bench,workspace_powerloss_child,real_validation}.cpp, tests/tools/task_harness/main.cpp, tests/workspace_qt/test_fault_disk_access.cpp, tests/qt/{test_credentials,test_credentials_multikey,test_projectm_loader}.cpp | Windows API in test tools; blocks mg_qt_tests (296) and mg_studio_tests (206) | test portability | port through mg_platform or windows_only per tool, decided per tool |
| B10 | tests/qt/test_cloud_regression.cpp:46 | helper `acct` collides with POSIX `acct()` | test portability | rename |
| B11 | tests/qt/test_provider_integration_gate.cpp:749, :763 | brace-init assigned to a conditional lvalue | test portability | explicit `std::vector<...>{...}` |

### Test failures by cause (partial build)

| # | Cause | Count | Area |
|---|---|---|---|
| T1 | `midigenesis_ws` missing (B5) | ~130 | studio hosts, workspace, governance runner/journal |
| T2 | tests/r6/runner/plant.py:86 `shutil.copyfile` drops the executable bit; runner records `fp: unknown` and a home path | 13 + 1 | experiments runner, runner record |
| T3 | theory oracle command quoted as one token for sh (core.r6_theory_voice_checkers, core.r6_theory_v2_checkers) | 2 | process seam |
| T4 | CMake 3.29 features (cmake_language(EXIT), minimum 3.29 in build_token, gate and owner scripts) on Ubuntu's 3.28.3 | ~20 | CI / presets |
| T5 | floating results differ from Windows pins (core.metric_baseline 1 ulp, r7_stats_python_rng gauss, r6_stats_parity, r6_stats_power, r6_stats_reference_values) | 5 | mg_core determinism; follows the C42 / reproduction-rules 2a rule |
| T6 | segfaults at start: core.r6_pin_model, core.r6_album_dup_guard, cli.r6_studio_keys | 3 | mg_core loaders, credential |
| T7 | core.run_policy `std::bad_alloc` in apply rules | 1 | mg_core orchestration |
| T8 | core.workspace_backup_schedule_standalone prune failure code | 1 | platform seam (file deletion) |
| T9 | ledger fixtures with Windows separators / CRLF (record/set/bind diffs, validator, wording, extend negatives, amend sequence) | ~10 | ledger |
| T10 | Windows-shaped repo checks (compiler cache, sccache opt-in, redact home, install without python, test lists, batch parity, test honesty, musicxml skip text, gate manifest, docs.check, studio action audit, journey hygiene, validity cards, null wording) | ~15 | repo_check / CI |
| T11 | windows_only tests show "Not Run (Disabled)" without MG_SKIP_REASON; governance.r7_windows_only_labels fails | 1 | MG-992 mechanism on Linux |

Warnings (non-blocking, -Wall -Wextra -Wpedantic): 390, of which 381 -Wmissing-field-initializers (generators:
genre_profiles.cpp 170, song.cpp 48, catalog.cpp 40, strategy_support.h 28; midi/smf.cpp 15), 6 -Wmaybe-uninitialized
(generators.h:63, mg::Json variant), 2 -Wformat-truncation (discovery_lab.cpp:335, critique_set.cpp:393), 1
-Wunused-function (metamorphic_harness.cpp:31). Configure warnings: windeployqt on Linux (src/cli_ws/CMakeLists.txt:61),
Qt licence files under the aqt layout (cmake/MidiGenesisInstall.cmake:38, 45, 105), Qt6::OpenGL(Widgets) targets for
midigenesis_studio, unused CMAKE_C_COMPILER in the linux-gcc preset, `cmake --preset` exit 0 on generate failure.

## Linux fix briefs for chores C45-C48 (2026-12-07, read-only investigation)

Source findings: [wsl-trial-2026-12-07.md](#wsl-linux-dev-trial-2026-12-07-observation-only) (B1-B11, T1-T11). Routing:
[round7-plan.md](round7/round7-plan.md) section 11.3. This note turns each finding into a brief a build-slot agent can start
from without re-investigating. It was written from the code on main 2035bd370, with no build, ctest or Linux run, so
every root cause below is read from the code. Items marked **hypothesis** need a Linux run to confirm.

Rules that hold for every item (CLAUDE.md platform rules):

- Linux x64 is the second platform. Operating-system differences go through the platform seam (`mg_platform`,
  `include/midigenesis/core/platform.h`, `src/platform/platform_{windows,posix}.cpp`), not through new `_WIN32`
  branches in product code. Test programs may keep a local `#ifdef _WIN32` block where the subject of the test is a
  Windows facility (precedent: `tests/qt/test_transcript_dpapi.cpp` with `QSKIP` plus a `tests/windows_only.cmake` entry).
- Windows outputs stay byte-identical. Every fix below says how.
- A test is listed in `tests/windows_only.cmake` only when its subject is a Windows-only facility. A product
  portability defect is fixed, never listed there (MG-992 rule). When the source of a windows_only test program cannot
  compile on Linux, the program is also built only on Windows (`if(WIN32)` around `mg_test_program`, precedent:
  `stress_fixture_tool` in `tests/performance.cmake`) or its body is guarded with `QSKIP`/a printed skip.
- Linux proof: the agents' slots are Windows. Linux evidence comes from `linux-ci` (push to main, or
  `workflow_dispatch` on the group branch if the lead allows it) or from the WSL rerun that section 11.3 schedules after
  these chores land. Every brief names a Windows test that must stay green as well.

### Seams that already exist (use these first)

`include/midigenesis/core/platform.h` (MG-986/987), library `mg_platform`, linked by `mg_core` (PUBLIC), `mg_ledger`
and `mg_job_run`:

| Seam | Windows | POSIX |
|---|---|---|
| `kWindows`, `kPlatformName`, `kExecutableSuffix`, `kTextNewline`, `kCaseInsensitiveFileNames` | true, ".exe", CRLF, true | false, "", LF, false |
| `toTextNewlines` | LF to CRLF | unchanged |
| `getEnv` / `setEnv` / `unsetEnv` | CRT | getenv/setenv |
| `suppressErrorDialogs` / `errorDialogsSuppressed` | SetErrorMode | no-op / true |
| `utcCalendar(time_t)` | gmtime_s | gmtime_r |
| `processCpuTimes()` | GetProcessTimes | getrusage |
| `quoteArgument`, `runShellPipe(cmdline)` | cmd quoting, `_wpopen` with the outer quote pair | `'...'`, popen, `WEXITSTATUS` |
| `runCommand(program, args, {stdinText, captureStderr, workingDirectory})` | built on the two above | same |
| `runOwnedTree` | job object | execvp |

Qt-side seams: `include/midigenesis/qt/credentials.h` (MG-989): `CredentialStore`, `WindowsCredentialStore`,
`SecretServiceCredentialStore` with a mockable `SecretServiceBackend`, `makePlatformCredentialStore()`. Loaders:
`src/qt/projectm_library.cpp` and `src/qt/fluidsynth_loader.cpp` already have a Linux (dlopen) path (MG-990). CMake
host rule: `cmake/host_platform.cmake` (`MG_HOST_WINDOWS`, `MG_HOST_EXE`, `MG_HOST_PRESET_FAMILY`, test input
`MG_SIMULATE_HOST=windows|posix`). Windows-only test registry: `tests/windows_only.cmake` with
`tests/cmake/MidiGenesisWindowsOnly.cmake` (label `windows_only`, property `MG_SKIP_REASON`, DISABLED off Windows,
`<build>/windows_only/registry.tsv`).

New seam functions proposed below (all in `platform.h`, one implementation per platform file; Windows bodies are the
code moved verbatim from the call sites, so Windows behaviour does not change):

| New function | Windows body (moved from) | POSIX body | Used by |
|---|---|---|---|
| `bool isLinkOrReparsePoint(const std::filesystem::file_status&)` | `is_symlink(st) \|\| st.type() == file_type::junction` (src/cli_ws/ws_cli.cpp:798) | `is_symlink(st)` | B5 |
| `[[noreturn]] void terminateNow(int code)` | `TerminateProcess(GetCurrentProcess(), code)` then loop | `std::fflush(nullptr)` is NOT called; `_exit(code)` | B9 (fault children, powerloss child, kill census, task harness, real_validation) |
| `double hostCpuLoad(std::chrono::milliseconds window)` | the `GetSystemTimes` pair over the window (copied from the benches) | two reads of the first line of `/proc/stat`, busy/total | B9 benches |
| `struct ProcessMemory { int64 privateBytes, peakWorkingSet, peakPrivateBytes; std::string source; }; ProcessMemory processMemory()` | `GetProcessMemoryInfo` with `PROCESS_MEMORY_COUNTERS_EX` (PrivateUsage, PeakWorkingSetSize, PeakPagefileUsage) | `/proc/self/status`: `RssAnon` (private), `VmHWM` (peak working set), `VmPeak` (peak commit); source "procfs" | B9 benches |
| `std::string cpuBrand()` | `__cpuid` 0x80000002..4 (copied from frame_budget_bench.cpp) | `<cpuid.h>` `__get_cpuid` on x86-64, else `model name` of `/proc/cpuinfo` | B9 benches |
| `class NamedProcessLock` (`bool acquire(bool wait)`, released in the destructor) | `CreateMutexW(L"Local\\<name>")` + `WaitForSingleObject` (copied from tests/tools/real_validation.cpp:204, :4124) | `open(<temp>/midigenesis-<name>.lock)` + `flock(LOCK_EX[\|LOCK_NB])` | B9 real_validation |
| `std::vector<std::string> otherProcessExeNames()` (lower-case, without this process) | the Toolhelp32 snapshot loop (tests/tools/task_harness/main.cpp:66-75) | `/proc/<pid>/comm` for every numeric entry | B9 task harness |

`mg_platform` links kernel32 only today; `GetProcessMemoryInfo` resolves to `K32GetProcessMemoryInfo` in kernel32 with
the Windows 10 SDK default `PSAPI_VERSION=2`, so no psapi link is added to `mg_platform`. The new functions are not
used by product code, so no product output changes.

---

### C45 (L5a): hosts and seams build

Estimate: **4.5 h** (one group branch). Order: B1 first (it unblocks every repo_check check), then B4, B5, then the
configure warnings.

#### C45-1 (B1) py_json.h default argument

- Files: `tools/repo_check/helpers/py_json.h:386-391` (`Value get(std::string_view key, Value def = Value()) const` inside
  `class Value`, whose members have default member initializers).
- Root cause: GCC rejects a default argument that default-constructs the enclosing class inside that class (CWG 1397:
  the class is not complete for its own default member initializers). MSVC accepts it. Every repo_check check includes
  this header, so the whole of `mg_repo_check` fails.
- Fix: two overloads, `Value get(std::string_view key) const { return get(key, Value()); }` and
  `Value get(std::string_view key, Value def) const { ...existing body... }`. The 439 `get("...")` call sites in
  tools/repo_check stay unchanged.
- Windows: same overload resolution and same body; output identical.
- Tests: `governance.r6_repo_check_helpers` (self-test), `governance.r6_repo_check_batch_parity`, the full
  `governance.*`/`docs.*` set on Windows; on Linux every `mg_repo_check` test starts to run.
- Size: 0.3 h.

#### C45-2 (B3 guard) raw CR bytes in sources

- Files: the CR bytes themselves are fixed by MG-985 (`src/orchestration/critique_counterfactual.cpp:174`,
  `tests/core_standalone/mgl_theme_follow_check.cpp:45`). New finding: `src/mgl/diagnostic.cpp` has 46 lines ending in
  CR CR LF (lone CR at byte 436, after `namespace {`), so git treats it as binary (`git ls-files --eol`: `i/-text`), as it
  does the two B3 files. GCC compiles it (a lone CR counts as a line end) but line numbers differ from MSVC's.
- Root cause: editors wrote raw CR bytes; nothing checks for them.
- Fix: a rule in mg_repo_check that rejects a CR not followed by LF (and NUL) in tracked `*.cpp`, `*.h`, `*.cmake`,
  `CMakeLists.txt` (from `git ls-files`), with a planted self-test case. Until MG-985 lands, the three files are
  allow-listed with a reason naming MG-985; the existing stale-entry logic of the allowlist removes them when fixed. Put
  it in `tools/repo_check/checks/tooling_portable.cpp` as a new rule `raw-cr` only if its guarded set is widened to src/;
  otherwise a small new subcommand `source-bytes` with its own batch file and parity record (no shared file edited).
  Tell the lead: diagnostic.cpp is mg_core (src/mgl), so its normalisation belongs to MG-985's next_action, beside B3.
- Windows: a check only; no product file changes in C45. (Normalising diagnostic.cpp in MG-985 changes no output:
  the file uses no `__LINE__` or `assert`.)
- Tests: the new check's CTest and its self-test; `governance.r6_repo_check_batch_parity` (new registration recorded).
- Size: 1.0 h.

#### C45-3 (B4) `<cmath>` in rhythm_tools.cpp

- Files: `src/mcp/rhythm_tools.cpp:9-14` (includes), `:237` (`std::lround`).
- Root cause: MSVC's `<algorithm>` pulls in `<cmath>`; libstdc++ does not.
- Fix: `#include <cmath>`.
- Windows: no change in generated code.
- Tests: `mcp.*` rhythm tool tests; Linux build of `mg_mcp`.
- Size: 0.1 h.

#### C45-4 (B5) junction test behind the seam

- Files: `src/cli_ws/ws_cli.cpp:794-799` (`isLinkOrJunction`, uses `std::filesystem::file_type::junction`, an MSVC
  extension). `midigenesis_ws` never builds on Linux, which is T1 (~130 failures: workspace, studio hosts, governance
  runner/journal, and the follow-on failures noted under C46-4 and C47-10).
- Root cause: MSVC-only enumerator in a Qt-host source.
- Fix: add `mg::platform::isLinkOrReparsePoint(const fs::file_status&)` (table above); `isLinkOrJunction` becomes
  `if (ec) return true; return mg::platform::isLinkOrReparsePoint(st);`. `mg_ws_cli` links `mg_core`, which links
  `mg_platform` PUBLIC, so no CMake change and the MG-332 architecture allow-list is untouched.
- Windows: the Windows body is the moved expression; behaviour identical.
- Tests: add a case to `tests/core_standalone/r7_platform_seam_check.cpp` (a regular directory is not a link; a
  symlink is, where the host allows creating one; on Windows `mklink /J` is not available to the test, so the junction
  case stays covered by the existing workspace scan tests). Windows: `workspace.ws_cli_process`, `cli.r6_*` tests that
  scan roots. Linux: T1's ~130 tests start running.
- Size: 0.75 h.

#### C45-5 configure warnings

Each one changes Linux configure output only.

1. **windeployqt on Linux**: `src/cli_ws/CMakeLists.txt:32-63`. Off Windows there is no windeployqt, so the `else()`
   warning fires and `MG_WS_QT_DEPLOY` stays OFF, which makes `cli.r6_ws_starts_without_qt_path`
   (`tests/cli/studio/core/qt_path_test.cmake:6-9`) fail by design. Fix: wrap the windeployqt block in `if(WIN32)`.
   Off Windows, set `MG_WS_QT_DEPLOY` ON with the doc string "build-tree RPATH from Qt's CMake config finds the Qt
   runtime (no deployment step off Windows)", and give `qt_path_test.cmake` a POSIX branch. That branch removes
   `LD_LIBRARY_PATH` entries holding `libQt6Core.so*` instead of PATH entries holding `Qt6Core.dll`, and uses `:` as
   the separator. Windows: the block is unchanged inside `if(WIN32)`. Size 0.6 h.
2. **Qt6::OpenGL / OpenGLWidgets** (`src/gui/CMakeLists.txt:9-13`, `find_package(Qt6 QUIET COMPONENTS OpenGL
   OpenGLWidgets)`): the WSL host lacked the GL development files that `linux-ci` installs (`libgl1-mesa-dev`). Fix:
   add the GL line to the Linux table in `docs/guides/build.md` (section 6). Separately, `cmake/MidiGenesisInstall.cmake:57,
   69,80,87` pass windeployqt-only `DEPLOY_TOOL_OPTIONS` (`--no-opengl-sw --no-system-d3d-compiler --exclude-plugins`)
   to `qt_generate_deploy_app_script`. Pass them under `if(WIN32)` only; off Windows call it without them. If the
   OpenGL warning remains once the GL packages are installed, it comes from these options. Windows: same arguments.
   Size 0.4 h.
3. **Unused CMAKE_C_COMPILER** (`CMakePresets.json:135` linux-gcc, `:158` linux-clang; the project is `LANGUAGES CXX`,
   `CMakeLists.txt:14-17`). Fix: drop `CMAKE_C_COMPILER` from the two Linux presets and change
   `tests/governance/r7/linux_presets_test.cmake:134-138` to require it absent (CXX still `g++`/`clang++`, unpinned).
   Do not touch `windows-msvc` (`:85`): Windows presets stay byte-identical. Size 0.3 h.
4. **`cmake --preset` exits 0 although generation failed** (seen on the first linux-ci run: "No target projectm_stub" at
   generate time, `tests/qt/CMakeLists.txt:362-364` comment). Fix: in `.github/workflows/linux-ci.yml` "Configure",
   fail when the output contains `CMake Generate step failed` or `build/linux-gcc/build-Release.ninja` is missing
   (`set -o pipefail; cmake --preset linux-gcc ... 2>&1 | tee configure.log; ! grep -q "Generate step failed"
   configure.log; test -f build/linux-gcc/build-Release.ninja`). Mention the same check in the build guide.
   Windows CI untouched. Size 0.4 h.
5. **Qt licence files under the aqt layout** (`cmake/MidiGenesisInstall.cmake:27-49`: `${QT6_INSTALL_PREFIX}/../..`
   `/Licenses/LICENSE`, `/Licenses/LICENSE.FDL`, and `share/qt6/wayland/protocols/appmenu/LGPL-2.1-or-later.txt`; the aqt
   and install-qt-action layout has no `Licenses` folder). The ZIP package is Windows-only (`CPACK_PACKAGE_FILE_NAME
   ...-win64`, VC++ runtime). Fix: keep the block unchanged under `if(WIN32)`. Off Windows, print one `STATUS` line
   saying that the packaged licence texts are collected only for the Windows package, instead of three warnings.
   Windows: unchanged. Size 0.3 h.

C45 tests on Windows: full Release ctest (the group touches CMake, so re-run `cmake --preset`), in particular
`governance.r7_linux_presets`, `governance.r6_repo_check_*`, `cli.r6_ws_starts_without_qt_path`, `package.*`.

---

### C46 (L5b): process and runner seams, crashes

Estimate: **6.5 h. Split proposed:** **C46a** (T3, T2 runner, T8: 3.5 h) and **C46b** (T6, T7 diagnosis and fixes:
3-3.5 h, time-boxed, needs a Linux run: WSL or linux-ci with a sanitizer step on the branch).

#### C46a-1 (T3) oracle command quoted as one token for sh

- Files: `tests/r6/theory/voice/voice_checkers_check.cpp:138-160` (`runReference`), `tests/r6/theory/v2/v2_checkers_check.cpp:100-120`.
  The same pattern is in `tests/r6/mgl_parity/parity_check.cpp:64-71` (`std::system`) and
  `tests/tools/profile_tool.cpp:408`.
- Root cause: the command is built as `""python" -I "script" check "notes" 2> "err""`. cmd.exe strips the first and
  last quote. sh joins the adjacent quoted and unquoted pieces into one word, so the shell looks for a program named
  `/usr/bin/python3 -I /.../theory_reference.py check ...` and fails. `pclose` on POSIX also returns the raw wait
  status, not the exit code.
- Fix: `mg::platform::runCommand(python, {"-I", script, "check", notes.string(), ...}, {.captureStderr = true})`. This
  drops the temp error file and the `#ifdef _WIN32` `_popen`/`popen` blocks. `runShellPipe` adds the outer quote pair on
  Windows itself and decodes `WEXITSTATUS` on POSIX. For `parity_check.cpp` (stdin from a file, stdout to a file),
  call `runCommand` with `stdinText` set to the file's bytes and write `out` to the file. For `profile_tool.cpp`, the
  same with `selfPath()`.
- Windows: `runShellPipe` builds the same command line (one more outer quote pair, `_wpopen` in binary mode), so the
  child gets identical arguments. Stderr now goes through a temp file named by the seam instead of
  `mg742_oracle_stderr_*.txt`, which is test-internal.
- Tests: `core.r6_theory_voice_checkers`, `core.r6_theory_v2_checkers` (pass pattern `oracle=ran`), the mgl parity
  test of `tests/r6/mgl_parity`, `perf` profile tests on Windows; on Linux the two T3 tests.
- Size: 1.25 h.

#### C46a-2 (T2, runner part) fp flag on GCC and the home path in the runner record

- **fp flag.** Files: `src/core/build_provenance.cpp:18-34` (`fpMode()`): only `_MSC_VER` macros map to a mode; off
  MSVC it returns `MG_BUILD_FP_FLAG`, which is "default" (`cmake/MidiGenesisBuildProvenance.cmake:38-43` scans only
  `/fp:` or `-fp:` in `CMAKE_CXX_FLAGS`), so GCC builds report `"fpMode": "unknown"`. The runner then records
  `fp: unknown`, and `tests/r6/runner/test_runner.py:101` requires precise, fast or strict.
  Fix: `cmake/MidiGenesisCompilerFlags.cmake:49-55` (the GCC/Clang branch that adds `-ffp-contract=off`) also adds
  `MG_FP_CONTRACT_OFF=1`. In `fpMode()`, after the three `_MSC_VER` branches, add
  `#elif defined(__GNUC__) && defined(__FAST_MATH__)` returning "fast" and
  `#elif defined(__GNUC__) && defined(MG_FP_CONTRACT_OFF)` returning "precise" (precise means binary64 without
  contraction, the MSVC `/fp:precise` meaning, which is MG-983's determinism criterion).
  Windows: the MSVC branches come first and are unchanged; the definition is added only in the non-MSVC branch.
- **Home path.** Files: `scripts/experiments/run_experiment.py:402-410` (`Context.rel`): an absolute path outside the
  run root stays absolute; `printable_argv` (`:1483-1493`) writes `--dev-bin <path>` with `rel()`. In
  `tests/r6/runner/test_runner.py:80` the dev bin is the build tree. On Windows that tree is under the repository
  (not the home folder), so the home check at `:128-134` passes. In the WSL trial the repository sat under the home
  folder and the path leaked.
  Fix: in `rel()`, an absolute path outside the root that starts with `Path.home()` becomes `~/<rest>` (posix form).
  Windows: runs of record use `--bin-root` inside the root (unchanged); dev runs from a build tree outside the home
  folder are unchanged. **Freeze-sensitive**: it edits `scripts/experiments/run_experiment.py`, whose bytes enter
  `scripts_r6_sha256` (`run_experiment.py:108-116`) of every later manifest. The lead must schedule it before the
  MG-769 candidate SHA (cleanups-before-freeze rule) or drop it and keep the repository outside the home folder on
  Linux (documented in the build guide).
- Tests: `governance.r6_runner` family (`tests/r6/runner/test_runner.py`, `test_bin_root.py`, `test_wrong_build.py`),
  `core.*build_provenance*`, `cli` `--version --json` tests on Windows; Linux: the 13 + 1 T2 failures (with C47-7's
  plant.py fix).
- Size: 1.25 h.

#### C46a-3 (T8) backup prune "file in use" on POSIX

- Files: `tests/core_standalone/workspace_backup_schedule_check.cpp:267-293` (`checkRemovalFailureKeepsBackup`);
  product `src/workspace/backup_schedule.cpp:218-231` (rename to `.removing-<name>`, then `remove_all`).
- Root cause: the test makes the rename fail by holding an `std::ifstream` open on the backup database. Windows refuses
  to rename a folder with an open file; POSIX allows it. The rotation succeeds, so `lastFailure` is empty and the
  `ws.backup.prune` check fails. The product behaviour is correct on both platforms.
- Fix (test only): keep the open-file blocker for Windows (`if constexpr (mg::platform::kWindows)`). On POSIX, block the
  rename with `fs::permissions(root, owner_read | owner_exec)` around the second tick and restore `owner_all` after it.
  When the process runs as root (`geteuid() == 0`, permissions are not enforced), print
  `checkRemovalFailureKeepsBackup: skipped (permissions not enforced for root)` and keep the other checks.
- Windows: the Windows branch is the current code.
- Tests: `core.workspace_backup_schedule_standalone` on both.
- Size: 0.75 h.

#### C46b-1 (T6) start-up segfaults: core.r6_pin_model, core.r6_album_dup_guard, cli.r6_studio_keys

- **cli.r6_studio_keys (root cause read from the code):** `tests/cli/studio/keys/keys_cli_check.cpp:293`
  (`(*keyOf(list().env["result"], "k1"))["cap_usd"]`) and similar dereferences assume the earlier `keys add`
  succeeded. On Linux `midigenesis_ws` did not build (B5), and once it builds it has no key store off Windows
  (`src/cli_ws/studio_host.cpp:187` `Win32KeyVault` is the only vault; MG-332 forbids linking `mg_qtsupport`, so the
  MG-989 Secret Service store is not reachable; `src/cli/studio_keys.cpp:59-67` answers `studio.host.no_key_store`).
  `keyOf` returns nullptr, and the dereference crashes. `runProc` (`:93-127`) also uses `popen` with raw `pclose`
  status, so exit codes 5 and 7 compare against 1280 and 1792.
  Fix: (a) `EXPECT(k)` before every dereference (no crash on any platform); (b) `runProc` through
  `mg::platform::runCommand`; (c) list `cli.r6_studio_keys` and `cli.r6_studio_keys_redaction` in
  `tests/windows_only.cmake`, reason "midigenesis_ws key store is the Windows Credential Manager (MG-872); off Windows
  the host has no key store (studio.host.no_key_store), MG-989 covers the Linux store". The test's subject is the
  Windows store, whose scratch-credential cleanup (`:131-164`) is Windows-only. Size 0.75 h.
- **core.r6_pin_model, core.r6_album_dup_guard (hypothesis; no Linux run available here):** both programs live in the
  single runner `mg_core_tests` (`tests/cmake/MidiGenesisTestRunners.cmake`). A static-initialisation fault would
  crash every program, so the cause is on their own path. Plausible Linux-only causes, in the order to check:
  1. Container growth policy: libstdc++ grows a `std::vector` by 2x, MSVC by 1.5x, so a pointer or reference into a
     vector across `push_back` dangles at different moments. Candidate: `tests/r6/autonomy/album_duplicates/album_dup_fixture.h:62-112`
     (`copySpan` keeps `like` and `from` pointers into `src.tracks` while `newTrack` pushes into `dst.tracks`; this
     crashes only if a caller passes the same composition as src and dst). Also `newTrack` returns
     `c.tracks.back()`, which is invalidated by the next `newTrack` call if a caller keeps two references.
  2. Unchecked access on an empty container or a missing JSON member whose MSVC Release behaviour happens to be benign
     (`front()`, `[0]`, `asArray()[i]`), reached because an earlier Linux-only difference (CRLF in a fixture read, a
     path separator, case of a file name) changed the data. The pin-model fixtures (`tests/r6/pin_model/*.json`) are
     LF text; the check reads them in binary mode.
  3. Uninitialised scalars in aggregates initialised with `{}` versus default construction. The structs read here
     (`ModelsPageResponse`, `ProviderFailure` in `include/midigenesis/ai/provider.h:114-121`) all have initialisers, so
     this is less likely for pin_model.
  4. ODR clash inside the runner: two test programs that define a class of the same name outside an anonymous
     namespace with different inline members. A scan of tests/ for top-level struct/class names found only
     namespaced duplicates (`StepClock` in `mgtest` and `r6pb`, `Ids` in `budget_link` and `resume_routing`). Confirm
     with `-flto -Wodr`.
  Diagnosis recipe for the agent (WSL, Linux build only, never on the gate tree): configure a scratch `linux-gcc` tree
  with `-DCMAKE_CXX_FLAGS="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -D_GLIBCXX_ASSERTIONS"`, build
  `mg_core_tests`, run `mg_core_tests r6_pin_model_check tests/r6/pin_model` and
  `mg_core_tests album_dup_guard_check tests/fixtures`, and read the first sanitizer report. If no WSL time is
  available, add a temporary `workflow_dispatch` job to linux-ci on the branch that runs the same two programs under
  ASan and uploads the log; remove it before merge. Fix whatever the report names, with a Windows-neutral change
  (index checks, `reserve`, or holding indices instead of pointers). Size 1.5-2 h, time-boxed at 2 h; if not resolved,
  park only these two tests with the sanitizer log in the chore notes (no windows_only listing: they are not
  Windows facilities).

#### C46b-2 (T7) core.run_policy `std::bad_alloc` in "apply rules"

- Files: `tests/core_standalone/run_policy_check.cpp:92-160` (`applyRules`), product
  `src/orchestration/run_policy.cpp`, header `include/midigenesis/orchestration/run_policy.h:31-72`, fixture
  `tests/core_standalone/session_mode_fixture.h`.
- **Hypothesis**: `bad_alloc` is almost always a garbage size: a `reserve`/`resize`/`std::string(n, c)` with an
  unsigned value that underflowed, or a length read from uninitialised or dangling memory. Candidates to inspect under
  ASan: `World::eventCount()` (`:60`, `events(100000)` on a temporary store handle), `stageMilestones(plan)` copies,
  and the JSON (de)serialisation of `PolicyVersion` (`ws::UtcTime at;`, `:65`, check that `UtcTime` default-initialises
  its value). Use the same sanitizer recipe as C46b-1 with `mg_core_tests run_policy_check`.
- Windows: fixes are index/initialisation corrections, so Windows output stays identical (run
  `core.run_policy`, `core.session_*`, `orchestration` tests).
- Size: 1 h, inside the C46b time box.

---

### C47 (L5c): test portability

Estimate: **12.5 h. Split proposed into three groups:**
**C47a** B9 (seam functions plus the 16 sources: 5 h), **C47b** B6, B7, B8, B10, B11, T2 plant.py, T9 (3.5 h),
**C47c** T10 and T11 (4 h). C47a adds to `platform.h`, so it goes first or runs alone in that file. C47b and C47c touch
disjoint files.

#### C47b-1 (B6) fake_fluidsynth export macro and fopen_s

- Files: `tests/tools/fake_fluidsynth.cpp:13` (`#define MGFAKE_API extern "C" __declspec(dllexport)`), `:50`
  (`fopen_s`); built in `tests/fluidsynth/CMakeLists.txt:13-17` on every platform with Qt.
- Fix: `#if defined(_MSC_VER)` `__declspec(dllexport)` `#else` `__attribute__((visibility("default")))` in a small
  `tests/support/mg_test_export.h` (MG_TEST_EXPORT), used by this file and `tests/qt/stubs/projectm_stub.cpp` if that
  stub is ever built off Windows. Replace `fopen_s` with `std::fopen`; the target has `_CRT_SECURE_NO_WARNINGS` through
  `mg_apply_flags`, so MSVC raises no C4996.
- Windows: the same export and the same read.
- Tests: `test_fluidsynth_loader`, `test_instrument_preview`, the `fluidsynth_tool` selftest. On Linux the loader's
  dlopen path (MG-990) now gets a real `.so` stand-in.
- Size: 0.4 h.

#### C47b-2 (B7) adversarial_worker

- Files: `tests/tools/adversarial_worker.cpp` (82 lines: winsock2, `VirtualAlloc`, `CreateFileA`, `CreateProcessA`,
  `#pragma comment(lib, "ws2_32.lib")`); registered in `tests/qt/CMakeLists.txt:28-29`; its only user is
  `tests/qt/test_sandbox.cpp` (MG-096 AppContainer sandbox, `src/qt/sandbox.cpp`, Windows only).
- Decision: **windows_only**. The worker probes escapes from the AppContainer sandbox, and the sandbox exists only on
  Windows.
- Fix: wrap `mg_test_program(mg_core_tests adversarial_worker ...)` in `if(WIN32)`. Add `test_sandbox` to
  `tests/windows_only.cmake` with the reason "Windows AppContainer sandbox and job-object limits (MG-096) probed by the
  adversarial worker". Guard the body of `test_sandbox.cpp` with `#ifndef _WIN32 QSKIP(...)`, as transcript_dpapi
  does, if it does not compile off Windows.
- Windows: unchanged registration.
- Tests: `governance.r7_windows_only_labels` (new entry), `test_sandbox` on Windows.
- Size: 0.4 h.

#### C47b-3 (B8) gmtime_s in regression_tool

- Files: `tests/tools/regression_tool.cpp:498-505` (`today()`).
- Fix: `const std::tm tm = mg::platform::utcCalendar(std::time(nullptr));`.
- Windows: `utcCalendar` is `gmtime_s` on Windows.
- Tests: the regression tool tests (`regression.*`).
- Size: 0.15 h.

#### C47a (B9) windows.h in test tools, decided per tool

| Tool (file) | What it does with Windows APIs | Decision | Change |
|---|---|---|---|
| `tests/cli/studio/script/kill_census.cpp` (cli.r6_studio_script_kill_census) | children by `CreateProcessW` with pipes (`:120-160`), self-kill `TerminateProcess` (`:59-63`) | **port** (atomicity under kill is a product property) | children through `mg::platform::runCommand(selfExe, {"child", ...})` (the child kills itself, so a synchronous run is enough; exit code `kKilledExit` arrives through `WEXITSTATUS`); `killSelf` becomes `mg::platform::terminateNow(kKilledExit)`; self path from `QCoreApplication::applicationFilePath()` (the program is in mg_qt_tests). The report header text stays as is |
| `tests/fault/fault_child_support.h` (MG-558..562 fault children) | `TerminateProcess(GetCurrentProcess(), 9)` | **port** | `killSelf()` calls `mg::platform::terminateNow(9)`; remove the windows.h include |
| `tests/tools/workspace_powerloss_child.cpp` | `TerminateProcess` on itself, exit 9 (`:93`) | **port** | `terminateNow(9)` |
| `tests/tools/bench_tool.cpp` (catalog) | `GetProcessMemoryInfo` (`:42`) | **port** | `processMemory()` |
| `tests/tools/frame_budget_bench.cpp`, `interaction_latency_bench.cpp`, `startup_resume_bench.cpp` | `GetSystemTimes` host load (`:94-96`, `:94-96`, `:85-87`), `__cpuid` brand | **port** the helpers; the budgets stay Windows records | `hostCpuLoad(1s)`, `cpuBrand()`. The smoke tests (`perf.*_smoke`) only check the report schema (`tools/repo_check/checks/frame_budget.cpp`, `interaction_latency.cpp`, `startup_resume.cpp`: cpu, os, compiler, qt strings), so they run on Linux. The budget records and `perf_gate.cmake` stay Windows measurements (owner device) |
| `tests/tools/memory_budget_bench.cpp` | `PrivateUsage`, `PeakWorkingSetSize`, `GetSystemTimes`, `__cpuid` | **port** | `processMemory()`, `hostCpuLoad`, `cpuBrand`; on Linux `private_bytes` is RssAnon (documented in the report's `os`/source field); the schema check (`memory_budget.cpp:127-171`) holds on both |
| `tests/tools/studio_baseline.cpp`, `workspace_scale_bench.cpp` | the same three helpers | **port** | same; drop `psapi` from `tests/performance.cmake:47,86,112` or wrap it in `if(WIN32)` (precedent `tests/regression/CMakeLists.txt:39-41`) |
| `tests/tools/task_harness/main.cpp` (usability.task_success_smoke, counts-only) | host load, Toolhelp32 census of other bench processes (`:60-75`, exit 4 for timed runs), timeout self-kill (`:230`), vectored exception handler with `CaptureStackBackTrace` (`:139-156`, diagnostics only) | **port** | `hostCpuLoad`, `otherProcessExeNames()` (`.exe` names compared after stripping `kExecutableSuffix`), `terminateNow(5)`; the exception-handler block stays as a Windows-only diagnostic inside `#ifdef _WIN32` (test tool, no output change) |
| `tests/tools/real_validation.cpp` (library `mg_real_validation`, used by the mock tests `test_real_song_production`, `qt.real_song_resume_commits_once`) | named mutexes `Local\\MidiGenesisRealSpendLedger` (`:204`) and `...RealKeyRingRun` (`:4124`), crash injection `TerminateProcess(...,99)` (`:1025`) | **port** (the mock tests are portable) | `NamedProcessLock`, `terminateNow(99)`. `test_real_validation_connect` uses the real Windows Credential Manager (`tests/qt/CMakeLists.txt:168-169`): **windows_only**, reason "real Windows Credential Manager target (MG-494 connect); MG-989 tests cover the Linux store" |
| `tests/workspace_qt/test_fault_disk_access.cpp` (MG-563) | deny ACEs with `SetNamedSecurityInfoW`/`SetEntriesInAclW` for the REAL permission fault (`:37` onward); the injection matrix, the quota and the locked cases are portable | **port** with a POSIX permission branch | ACL helpers inside `#ifdef _WIN32`; POSIX: `chmod 0444` on the file and `0555` on the folder, restored afterwards; skip only the permission case when `geteuid() == 0`. `advapi32` (`tests/fault_storage.cmake:19`) under `if(WIN32)` |
| `tests/qt/test_credentials.cpp` (MG-169) | `CredWriteW` for a malformed stored value (`:243`); validation, redaction, dev-override and mock-server cases are portable | **port**, Windows store cases guarded | the store round-trip and malformed-value slots use `makePlatformCredentialStore()`. On Linux they run against an in-test `SecretServiceBackend` mock through `SecretServiceCredentialStore`; the `CredWriteW` planting stays under `#ifdef _WIN32` with `QSKIP` otherwise. Not listed as windows_only (most of the test runs) |
| `tests/qt/test_credentials_multikey.cpp` (MG-871) | enumerates Windows Credential Manager entries by prefix (`:24-35`) | **windows_only** (its subject is the Windows store layout) | body under `#ifdef _WIN32`, `QSKIP` otherwise; reason "one Windows Credential Manager entry per key label (MG-871); the Linux Secret Service store is covered by test_r7_credential_store" |
| `tests/qt/test_projectm_loader.cpp` (MG-296) | `GetModuleHandleW`/`GetProcAddress`; PE image and `.dll` cases; the stub libraries are built only `if(WIN32)` (`tests/qt/CMakeLists.txt:347-358`) | **windows_only** for this file (the Linux loader has its own MG-990 tests) | body under `#ifdef _WIN32` with `QSKIP`; registry entry, reason "Windows PE loader checks (LoadLibraryExW, .dll names, PE image validation) of the projectM loader; the Linux ELF/dlopen path is covered by MG-990 tests" |

Windows: every Windows body is moved verbatim into `platform_windows.cpp` or stays inside the test's `#ifdef _WIN32`.
The bench reports are measurements, not pinned outputs; their field names do not change. C47a tests: the new seam
cases in `tests/core_standalone/r7_platform_seam_check.cpp` (terminateNow in a child returns the code; hostCpuLoad in
[0,1]; processMemory > 0 with a known source; NamedProcessLock excludes a second holder), plus every perf smoke,
`usability.task_success_smoke`, the fault and powerloss tests, `cli.r6_studio_script_kill_census`,
`governance.r7_windows_only_labels` on Windows. On Linux, `mg_qt_tests` (296 tests) and `mg_studio_tests` (206) build.
Size: 5 h (2 h seam and seam tests, 2.5 h for 16 files, 0.5 h CMake and registry).

#### C47b-4 (B10) `acct` collides with POSIX `acct()`

- Files: `tests/qt/test_cloud_regression.cpp:46` and 10 more uses (`:123`, `:220-223`, ...).
- Fix: rename to `fixtureAccount` (inside the file's anonymous namespace).
- Windows: same strings.
- Tests: `test_cloud_regression`.
- Size: 0.1 h.

#### C47b-5 (B11) brace-init assigned to a conditional lvalue

- Files: `tests/qt/test_provider_integration_gate.cpp:749` and `:763`
  (`(claude ? pipe2.claudeScript : pipe2.qwenScript) = {toolUse(...), endTurn("x")};`).
- Fix: `= decltype(pipe2.claudeScript){toolUse(...), endTurn("x")};` (same for pipe3).
- Windows: identical semantics.
- Tests: `test_provider_integration_gate`.
- Size: 0.2 h.

#### C47b-6 (T2, plant part) plant.py drops the executable bit

- Files: `tests/r6/runner/plant.py:86` (`shutil.copyfile(src, rel / exe_name(name))`); also check `:75-79`
  (analysis scripts, not executed directly).
- Fix: `shutil.copy(src, dst)` (content plus mode bits). On Windows the content is the same and the mode copy is a
  no-op.
- Tests: the T2 runner tests and `governance.r6_null_wording` (`tests/r6/stats/test_null_wording.py` imports `plant`
  and runs a planted dry run), which the trial listed under T10.
- Size: 0.2 h.

#### C47b-7 (T9) ledger fixtures with Windows separators and console encoding

- Files: harness `tests/ledger_cpp/ledger_cases.cmake` (stdout normalisation `:242-252`, ledger change `:137-168`, the
  platform-newline copy `:222-225`); fixtures under `tests/ledger_cpp/expected/`; tests in `tests/ledger_cpp/CMakeLists.txt:27-75`.
- Inspection result:
  - CRLF is already handled: stdout is normalised `\r\n` to `\n` (`:244`), the ledger diff strips `\r` (`:150`), and
    the platform-newline copy is made only on a Windows host (`:222`). The two CRLF fixture manifests
    (`tests/ledger_cpp/fixtures/gate-manifest-MG-137.json`, `-MG-828.json`, `-text`) are the same bytes on every
    checkout.
  - Backslash separators recorded in 7 expected files: `expected/bind/ledger_hit.txt:3`, `nonascii_name.txt:3`,
    `plan_fallback_emdash.txt:4`, `plan_fallback_hyphen.txt:4` (`@ROOT@\\specs\\...` in the bind JSON, from
    `tools/ledger/bind.cpp:44` and `reports.cpp:444` `nativeRel`); `expected/extend/11-r4-check-manifest-drift.txt:4`,
    `29-r5-check-manifest-drift.txt:4` (`@CASE@\bad-manifest.json`); `expected/record/13-extend-write-manifest.txt:5`
    (`@SIDE@\ledger-append.json`). mg_ledger prints native paths on purpose (Python parity).
  - Console encoding: `tools/ledger/text.cpp:184-215` encodes stdout as cp1252 on Windows and refuses characters
    outside it, as Python did. On Linux it writes UTF-8. Cases whose stdout echoes non-ASCII record text (for example
    `cases/reports/04-notes.cmake`, and the validator and wording messages that quote notes) produce different bytes.
  - Input written with Windows separators: `cases/reports/02-real-validation.cmake:2`
    (`.autonomy\\evidence\\MG-704\\x.json`). On POSIX this is one file name, so path resolution and the report differ.
  - `record/13` also fingerprints a `COMPARE_FILES` output written with platform newlines (the only case with
    COMPARE_FILES).
- Fix (keeps every Windows fixture byte-identical): the harness looks for `EXPECTED/<set>/<case>.posix.txt` off
  Windows and uses it when present, otherwise the shared fixture. Record the POSIX variants on Linux
  (`-DRECORD=ON -DRECORD_SUFFIX=.posix` off Windows only) for exactly the cases that differ, and list each one with its
  cause (separator, console encoding, Windows-style input path, newline of a compared output) in
  `tests/ledger_cpp/fixture-changes.md`. Also normalise `\r\n` before the `COMPARE_FILES` SHA-256. That changes the
  Windows fingerprint of record/13, so instead record that one case's hash over LF-normalised bytes on both
  platforms, re-recorded on Windows once and listed in fixture-changes.md. No mg_ledger change.
- How to find the full list: run the seven T9 tests once on Linux with `-DREPORT=...` (the harness writes the
  fingerprint differences per case) and record variants only for those cases.
- Tests: `governance.r6_ledger_cpp_{validate,record,set,lint}_diff`, `governance.r6_mg_ledger_commands`,
  `governance.ledger_validator`, `ledger_wording`, `round2_audit`, `ledger_extend_negative`,
  `ledger_extend_round5_negative`, `ledger_extend_round6`, `round6_amend_sequence`, `governance.r6_ledger_cpp_bind_diff`
  on Windows (unchanged) and Linux.
- Size: 2 h (needs one Linux run to record the variants; without it the harness change still lands with the 7 known
  separator cases recorded by hand).

#### C47c-1 (T10) Windows-shaped repository checks, test by test

| Test | Windows assumption (file:line) | Portable form | Size |
|---|---|---|---|
| `build.compiler_cache` | stub program written with `file(WRITE)` (`tests/cmake/compiler_cache_test.cmake:22-23`); POSIX `find_program` (`cmake/MidiGenesisCompilerCache.cmake:66`) skips files without the execute bit, so every "stub-present" scenario sees `absent` | `file(CHMOD "${stub_dir}/${stub_name}" FILE_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)` after writing (CMake 3.19+); no-op meaning on Windows | 0.2 h |
| `build.sccache_optin` | same stub (`tests/cmake/sccache_optin_test.cmake:20-21`) | same CHMOD | 0.1 h |
| `governance.r6_gate_redact_home` | the redactor accepts only drive-letter homes (`cmake/gate.cmake:246-247`, `^[A-Za-z]:/.+/.+`); the test plants `C:\Fake\Home` with `HOME=` empty (`tests/governance/r6/gate_workflow/redact_home_test.cmake:6-12`). On Linux the real `HOME=/home/<user>` is never redacted from gate logs | `_gate_redact_home` also accepts a POSIX home (`^/.+/.+`, forward form only) and replaces it with `%USERPROFILE%`, keeping one marker so recorded Windows logs are unchanged; the test gains a POSIX case (`HOME=/fake/home/u`) and keeps the Windows case | 0.5 h |
| `governance.r6_install_without_python` | the planted package is the Windows ZIP layout (`tests/repo_check/r6-281/package-files.txt`: DLLs, `.exe`, VC++ runtime), PATH built from `SystemRoot`/System32 with `;` (`tests/repo_check/drivers/r6-281-install-without-python.cmake:32-51`), launch checks expect `midigenesis_visualhost.exe` (`:164`) | **windows_only**: the subject is the Windows package (ZIP, `-win64`, VC++ runtime); reason "Windows ZIP package install check (DLL layout, VC++ runtime, .exe launch paths)" | 0.2 h |
| `governance.r6_test_lists_per_area` | the snapshot `tests/r6/process/test-names-before-split.txt` was taken on windows-msvc; names registered only on Windows (`if(WIN32)` blocks: projectm stub tests, `stress_fixture_tool`, `governance.r6_ledger_cpp_bind_start_failure`, `release.offline_pre_acceptance`, ...) are missing on Linux (`tests/r6/process/test_test_lists_per_area.py:84-94`) | the checker also reads `<build>/windows_only/registry.tsv` and, off Windows, does not count names whose `present` column is 0. Every Windows-only `add_test` inside `if(WIN32)` gets a `tests/windows_only.cmake` entry so it appears in the registry (present 0 on Linux) | 0.5 h |
| `governance.r6_repo_check_batch_parity` | `release.offline_pre_acceptance` is registered only `if(... AND WIN32)` (`tests/repo_check/batches/r6-282.cmake:33-40`), so batch-parity reports it as a lost test name (`tools/repo_check/checks/batch_parity.cpp:131`) | register it on every platform and list it windows_only (reason "Windows connection-table observer of the launched studio before AI acceptance (MG-585)"), so it is disabled off Windows and still registered; or give batch-parity `--windows-only <registry.tsv>` with the same present-0 rule. Prefer the first (no checker change) | 0.3 h |
| `governance.r6_test_honesty` | program keys keep the `.exe` suffix: reasons in `tests/r6/end_user_paths/honesty-reasons.json` list `mg_core_tests.exe`, `mg_ledger.exe`, `midigenesis.exe`, ...; `programKey` (`tools/repo_check/checks/test_honesty.cpp:37-50`) takes the base name as is, so on Linux every runner test "has no reason" and every `.exe` entry is stale | `programKey` and the reason loader both strip a trailing `.exe` (case-insensitive) before comparing; the JSON file stays as is, so Windows verdicts and the file bytes do not change | 0.4 h |
| `governance.r6_musicxml_xsd_skip_reason` (the "musicxml skip text" item) | the skip path ends with `cmake_language(EXIT 77)` (`tests/cmake/musicxml_xsd_test.cmake:9`, `mcp_musicxml_xsd_test.cmake:9`), which CMake 3.28 rejects, so the skip exits 1 instead of 77; libxml2 was also missing on WSL. The reason text asks for "an MSVC build of libxml2" (`tools/musicxml_xsd/CMakeLists.txt:8`) | fixed by C48-1 (CMake >= 3.29 on Linux). Optional: off MSVC, word the reason "install the libxml2 development package (for example libxml2-dev)"; Windows text unchanged. Add `libxml2-dev` to the linux-ci apt line so the validator is built and the schema tests run instead of skipping | 0.3 h |
| `governance.r6_gate_workflow_manifest_equal` (the "gate manifest" item) | case (2) expects the windows-msvc step commands (`tests/r6/gate_workflow/manifest_equal_test.cmake:73-86`, regex `windows-msvc-release -j 8.*windows-msvc-core-release -j 8`), while gate.cmake on a Linux host uses `MG_HOST_PRESET_FAMILY` linux-gcc; the scratch copy has no `host_platform.cmake` (`:58`); case (3) expects exit code 7 through `_gate_exit` (`cmake/gate.cmake:67-75`), which falls back to exit 1 below 3.29 | copy `cmake/host_platform.cmake` into the scratch repo and run cases (1) and (2) with `-DMG_SIMULATE_HOST=windows` (the subject is equality with the recorded run-gates.ps1 manifest); case (3) is fixed by C48-1 | 0.4 h |
| `docs.check` | needs `midigenesis_ws` (B5, `tests/repo_check/batches/r6-277.cmake:33-41`); `ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH}"` joins with `;` | follow-on of B5 (C45-4); re-check after C45. See the PATH row below | 0 h (verify) |
| `governance.r6_studio_action_audit` | needs `midigenesis_ws` (`tests/cli/CMakeLists.txt:794`) | follow-on of B5; re-check after C45 | 0 h (verify) |
| `governance.round5_journey_record_hygiene` | the hygiene check flags `/home/` paths (`tools/repo_check/checks/journey_hygiene.cpp:71-87`), and the process journey needs `--ws` (B5) | follow-on of B5. If a regenerated record still holds a `/home/...` path after C45, the record writer leaks a POSIX build path (on Windows a drive path would be flagged the same way, so it does not leak there): fix that writer. Re-check after C45 | 0.3 h (verify, and fix if needed) |
| `governance.r6_validity_cards_cite_results` | needs `midigenesis_ws` (`tests/governance/CMakeLists.txt:534-539`) | follow-on of B5; re-check | 0 h (verify) |
| `governance.r6_null_wording` | uses `tests/r6/runner/plant.py` (T2 executable bit, runner fp flag) | fixed by C47b-6 and C46a-2 | 0 h (verify) |
| PATH separator in 132 test registrations (40 files) | `ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};..."` writes a `;`-joined PATH, baked at configure time. On Linux the first entry of the original PATH is lost (merged with the Qt folder). The runner-level `ENVIRONMENT_MODIFICATION PATH=path_list_prepend:...` (`tests/cmake/MidiGenesisTestRunners.cmake:162-166`) already adds the Qt folder portably | define `MG_TEST_PATH_SEP` (`\;` on Windows, `:` elsewhere) next to `MG_QT_BIN_DIR` and replace the literal `\;` after `${MG_QT_BIN_DIR}` mechanically. Windows: the same string is generated | 0.5 h |

#### C47c-2 (T11) windows_only tests without a visible reason on Linux

- Files: `tests/cmake/MidiGenesisWindowsOnly.cmake:36-46` (sets LABELS, `MG_SKIP_REASON`, DISABLED),
  `tests/governance/r7/windows_only_labels_test.cmake`, `tools/repo_check/checks/windows_only_labels.cpp:35-56,84-98`.
- Root cause (**hypothesis**): the check reads `MG_SKIP_REASON` from `ctest --show-only=json-v1`. The Windows runs
  pass, so the property is listed there. On the WSL host (CMake 3.28.3) the reason is missing for disabled tests: the
  JSON property dump differs by CMake version (custom properties and DISABLED tests). CTest's "Not Run (Disabled)" line
  can never show a custom reason, which is why linux-ci prints `registry.tsv` in a separate step.
- Fix: first re-check after C48-1 (CMake >= 3.29 on Linux). If it still fails, make the check take the reason from
  `registry.tsv` (written by the same `mg_windows_only_tests` call) when the JSON lacks it off Windows. On Windows the
  JSON path stays the only source, so the verdicts are unchanged.
- Tests: `governance.r7_windows_only_labels` (with the new C47 registry entries) on both.
- Size: 0.5 h.

---

### C48 (L5d): CI and determinism

Estimate: **4.5 h** (T4 1.5 h, T5 3 h). C48 starts after `chore/c42-c30-crt-parity` merges (that branch carries the
C42 CRT parity rule in `scripts/experiments/evidence.py`, `freeze.py`, `tests/r6/stats/test_multiplicity.py`) and
reuses its comparator, so the rule exists once.

#### C48-1 (T4) CMake 3.29 features

Every script that needs 3.29:

| Script | 3.29 use | On 3.28 |
|---|---|---|
| `cmake/build_token.cmake` | `cmake_minimum_required(VERSION 3.29)` (`:45`); `cmake_language(EXIT 4/2/3/1/${_rc})` (`:80,153,157,217,219`) | refuses to run |
| `cmake/msvc_env.cmake` | minimum 3.29 (`:27`); EXIT (`:86,95,107,137,139`) | refuses to run |
| `cmake/release_regression.cmake` | minimum 3.29 (`:24`); EXIT (`:32,38,46,68,91,402`) | refuses to run |
| `tests/cmake/musicxml_xsd_test.cmake:9`, `tests/cmake/mcp_musicxml_xsd_test.cmake:9` | unguarded `EXIT 77` (skip code) | error, exit 1 |
| `tests/governance/build_token_test.cmake:76` | unguarded EXIT | error |
| `tests/repo_check/r6-268/ux_inventory_driver.cmake:33,56`, `tests/repo_check/r6-271/screenshot_driver.cmake:59,67,77,122` | unguarded EXIT | error |
| `cmake/agent_slot.cmake:51`, `check_package.cmake:21`, `gate.cmake:72`, `goldens_update.cmake:43`, `lab_bin_drop.cmake:23`, `owner/owner_common.cmake:43`, `perf_runner_common.cmake:23`, `repin_cause.cmake:18`, `tests/r6/agent_slot/slot_refusals_test.cmake:159`, `tests/repo_check/drivers/r6-288-perf-runners.cmake:447` | guarded by `if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.29)` with a `FATAL_ERROR` fallback | runs, but every non-zero code becomes 1 |

- Root cause: Ubuntu 24.04's apt CMake is 3.28.3; `cmake_language(EXIT)` arrived in 3.29.
- A 3.28-compatible replacement does not exist for codes other than 1. In script mode, `message(FATAL_ERROR)` is the
  only other way to set a non-zero exit, and it always gives 1. The build token's try mode (2), the musicxml skip (77)
  and the gate's step codes (7 in the manifest test) depend on the real code. Replacing them would change Windows
  behaviour.
- Proposed fix: **require CMake >= 3.29 on Linux**, without downloading anything in the build:
  1. `.github/workflows/linux-ci.yml`: the job already uses the runner image's CMake ("GCC and CMake come with the
     runner image"); GitHub's ubuntu-24.04 image ships a current CMake (3.31.x at the time of writing), not Ubuntu's
     3.28. Add a step right after "Install build tools" that fails with a clear message when
     `cmake --version` is below 3.29 (`cmake -P` one-liner comparing `CMAKE_VERSION`). Nothing is installed or
     downloaded by the build or the workflow for CMake.
  2. `CMakeLists.txt` after `project()`: `if(NOT WIN32 AND CMAKE_VERSION VERSION_LESS 3.29) message(FATAL_ERROR "Linux
     builds need CMake 3.29 or newer (the agent, gate and test scripts use cmake_language(EXIT)); Ubuntu 24.04's apt
     CMake is 3.28: install a newer CMake (Kitware APT repository or the official release) yourself")`. Windows is
     excluded, so its minimum stays 3.25 and nothing changes there.
  3. `docs/guides/build.md` section 6, Linux table: CMake "3.29 or newer" with the same hint.
  4. The 9 unguarded call sites need no change once 3.29 is guaranteed. The guarded fallbacks stay for Windows hosts
     with an older CMake.
- Windows: no file read on Windows changes behaviour (the configure check is `NOT WIN32`).
- Tests: `governance.r7_linux_presets` (if it checks the minimum), `governance.build_token`, `governance.r6_gate_*`,
  `governance.r6_musicxml_xsd_skip_reason`, `export.musicxml_xsd`, the r6-268 and r6-271 drivers; on Linux the ~20 T4
  failures.
- Size: 1.5 h.

#### C48-2 (T5) Linux float pins under reproduction-rules 2a and C42

Rule (docs/lab/paper/v2/reproduction-rules.md section 2a): on the machine of record (Windows, dynamic CRT, pinned
`ucrtbase`), bit-exact against the pins. On any other machine: `erfc`, `exp`, `log`, `lgamma` (and `sin`, `cos`,
`sqrt` where gauss uses them) within 4 ULP of the pins, derived values within 1e-12 relative, every derived decision
identical, and the C++ module bit-equal to live Python on the same machine.

| Test | Where it compares | Fix |
|---|---|---|
| `core.metric_baseline` (1 ulp) | `tests/tools/metric_tool.cpp:467-472` compares `baselineSnapshot` (`src/analysis/metric_registry.cpp:386-393`, `fmt17` values) line by line with `tests/fixtures/metrics/baseline_v1.txt` | find the metric on Linux (the diff line names fixture and id). If it comes from libm (log/exp/pow in an entropy or fit), compare off the primary platform at the Track B class tolerance (1e-9 ratios, 1e-7 log/exp) with `unknown` flags and every other field exact, through a test-side `diffSnapshotsWithin`. Windows keeps exact line equality. If it comes from summation order or a tie, fix the order in the product (MG-985 determinism criterion, Windows-identical) instead |
| `core.r7_stats_python_rng` (gauss) | `tests/r6/stats/r7/r7_stats_check.cpp:150-196` compares `pyRepr(r.gauss(0,1))` strings exactly with `tests/r6/stats/r7/pins/rng.json` | keep `random`, `getrandbits32`, `randbelow1000` exact (integer and dyadic). For `gauss`, off `kPrimaryPlatform` (`:75-79`) parse the pin and compare within 4 ULP, counting library differences in the OK line, as `portableMath` does |
| `core.r7_stats_portable_math` (not failing yet, same rule) | `:113-118` off the primary platform uses an absolute 1e-7 tolerance | tighten to 4 ULP to match rule 2a (the rule says the 1e-7 log/exp tolerance "says nothing about very small erfc values") |
| `governance.r6_stats_parity` | `tests/r6/runner/test_stats_parity.py`: C++ vs stats.py at 1e-12 (`:25-33`), plus "pins under tests/r6/stats/r7/pins must still equal stats.py (make_pins.py check mode)" | on the same machine C++ and Python stay compared bit for bit (both reach the same libm). The pins check moves to the 2a rule off the pinned runtime (exact on Windows with the pinned `ucrtbase`, 4 ULP and 1e-12 elsewhere), using the comparator from chore C42 |
| `governance.r6_stats_power` | `tests/r6/stats/test_power.py:46` regenerates `power_reference.json` from stats.py and compares the text byte for byte | off the machine of record, compare the regenerated JSON value by value (2a tolerances, decisions such as critical values exact) instead of as text; Windows keeps the byte comparison |
| `governance.r6_stats_reference_values` | `tests/r6/stats/test_validation.py --part reference` against `tests/r6/stats/reference/*.json` (written on Windows by `stats_reference.py`) | same value-wise comparison off the machine of record, with each case's own `tolerance` where present and decisions exact |

- Windows: every primary-platform branch keeps its exact comparison. The `--evidence` self-test files under
  `.autonomy/evidence/MG-705`, `MG-721` are written by these tests; check that the Linux branch writes the same
  schema and that no committed evidence file is rewritten by a Windows run.
- Tests: the five above, `core.r7_stats_*`, and `core.r7_note_identity` on linux-ci (decisions identical).
- Size: 3 h.

---

### SHA-pinned text fixtures without a line-ending attribute

Method: every tracked file whose index copy is LF text with no `-text`/`eol` attribute was hashed as LF and as CRLF
bytes, and both hashes were searched for in every tracked file (`git ls-files`; nothing under out/ was read).

- **Pinned by their CRLF hash (break in an LF checkout), test-exposed: 6 MGL fixtures.**
  `tests/fixtures/mgl/register_planner/layered.mgl` (pins-manifest, `tests/fixtures/r7/lab/real/outputs.json`;
  cli.r7_lab_control), `arrangement/five_minute.mgl`, `compile/reference.mgl`, `format/extended.canonical.mgl`,
  `harmony/mixed_meter.mgl`, `harmony/pickup_compound.mgl` (pins-manifest, `tests/fixtures/r7/plan/expected/oracle.json`,
  `plan/real/outputs.json`). These are exactly the six that the unmerged branch `chore/c42-c30-crt-parity` (commit
  1fd7d5a21) gives `text eol=crlf`. Nothing more is needed once that branch merges.
- **Pinned by their CRLF hash, provenance only (no test recomputes them):**
  - 7 experiment scripts recorded in R7 oracle `generated_by` fields and therefore in pins-manifest `values`:
    `scripts/experiments/smf.py` (`tests/fixtures/r7/form_score/oracle.json:390` `smf_py_sha256`, `seam_table/oracle.json`),
    `corpus.py`, `e56/analysis.py`, `e57/analysis.py`, `e63/analysis.py` (`lab_attributes/oracle.json`),
    `e02/analysis.py` (`form_score`), `e29/analysis.py` (`auto_trace`). The runner's own script hash normalises CRLF
    (`run_experiment.py:108-116`, `sha256_lf`). These records describe the Windows checkout. If a later check ever
    compares them with the live scripts, it must hash LF bytes; flag this to the MG-965 equivalence-removal owner.
  - 33 paper literature files (`docs/lab/paper/evidence/literature/review-*.json`) and `docs/lab/paper/tools/integrate.py` in
    `docs/lab/engineering/rounds/round6/evidence-release/citation-integrity.json` `inputs`; and
    `docs/lab/engineering/protocol/prompts/tuning.json` in `docs/lab/paper/exp/x8-results.json`. These are evidence
    records, not test pins. Track B treats a re-run of them on Linux as a line-ending difference
    (reproduction-rules section 3), not a mismatch. Research owns these files (and the lit folder is moving to
    `evidence/literature`).
- 155 further files are pinned by their LF hash. That is safe in an LF checkout, and their Windows readers already
  normalise (the tests pass on Windows).

---

### Summary

| Chore | Items | Estimate | Split |
|---|---|---|---|
| C45 | B1, raw-CR rule, B4, B5, five configure warnings | 4.5 h | no |
| C46 | T3, T2 runner (fp flag, home path), T8, T6, T7 | 6.5 h | C46a (T3, T2, T8) 3.5 h; C46b (T6, T7) 3-3.5 h, time-boxed, needs a Linux sanitizer run |
| C47 | B6-B11, T2 plant.py, T9, T10, T11 | 12.5 h | C47a (B9 seam and 16 tools) 5 h; C47b (B6, B7, B8, B10, B11, plant.py, T9) 3.5 h; C47c (T10, T11) 4 h |
| C48 | T4, T5 | 4.5 h | no (start after chore/c42-c30-crt-parity merges) |

Order: C45 first, because B5 (`midigenesis_ws`) hides about 130 failures and several T10 rows. C47a and C46a in
parallel after it (disjoint files, apart from C47a's additions to platform.h). C48-1 early, because it removes the T4
part of several T10 and T11 rows. C46b and the T9 recording need a Linux run.

Freeze-sensitive items (they change a file whose bytes or behaviour can reach Windows evidence):

1. C46a-2 home path: edits `scripts/experiments/run_experiment.py`, so `scripts_r6_sha256` of later manifests changes.
   Windows runs of record (`--bin-root` inside the root) do not change behaviour. Land it before the MG-769 candidate
   SHA or drop it.
2. C46a-2 fp flag: edits `src/core/build_provenance.cpp` (mg_core) and `cmake/MidiGenesisCompilerFlags.cmake`. MSVC
   branches come first and the new definition is non-MSVC only, so the Windows `--version --json` stays identical. The
   CMake file is a build input, so it falls under the "no build-input merges in the evidence window" rule.
3. MG-985 (not a C4x chore, noted here): normalising `src/mgl/diagnostic.cpp` (CR CR LF lines) touches an mg_core
   source. Its outputs do not change (no `__LINE__`), but it is a build input.
4. C48-2: any product-side fix for core.metric_baseline (if the 1-ulp difference is an order or tie issue, not libm)
   must keep the Windows baseline byte-identical; the test-side tolerance path changes nothing on Windows.
5. C47b-7 record/13: the COMPARE_FILES hash is re-recorded over LF-normalised bytes, which changes one Windows fixture
   (test-only, listed in fixture-changes.md). Every other Windows fixture stays byte-identical through the
   `.posix.txt` variants.

No other brief changes Windows behaviour or a pinned output.

## Kept branches audit (Round 8 planning, 2026-12-09)

Read-only audit of every branch that is not merged into main, plus `run/paid-build`. Main at audit time:
`07a97733e`. Branches were read only through git objects (`git log`, `git cherry`, `git diff`, `git show`,
`git rev-parse <rev>:<path>`). Nothing was checked out, deleted, pushed or merged. `round8/*` branches are excluded.

### Method

For each branch:

- merge-base with main, commits behind/ahead (`git rev-list --left-right --count main...<branch>`);
- `git cherry main <branch>`: `+` = no patch-equivalent commit on main, `-` = patch-equivalent commit on main;
- content check of every file the branch changed since its merge-base: the branch blob equals main's current blob
  ("same"), the branch blob appears in some earlier main revision of that path ("seen on main": main has since moved
  on), or the branch blob never appeared on main ("never on main");
- for `+` commits whose files are "never on main", the fix itself was searched on main by subject and by code
  (`git grep`, `git log --grep`) to find a different commit doing the same change;
- ledger state of the MG ids on main's `.autonomy/ledger.json`.

Classes: **in main** (patch-equivalent or same content), **superseded** (main has a different or later version of the
same change), **unique** (work not on main), **in use** (checked out by a slot or tied to a paid run or an active
session).

### Table

| Branch | Head | Behind / ahead | Cherry + / - | Class | Evidence | Recommendation |
|---|---|---|---|---|---|---|
| chore/c55-linux-package (also origin) | 6b25a5a15 | 315 / 7 | 3 / 0 | superseded; in use (slot-1) | 3351956f2, 2f771a868, ac7149dca: C55 TGZ package, licence texts committed under docs/licenses/texts, linux-ci package smoke. Main landed C55 as a clean redo: ba41865ba (merge claude/linux-ci-c55-clean 6064f35c4) and a1a502388 "C55 ... without repository licence texts"; main's MidiGenesisInstall.cmake:64-67 says GPL-3 and LGPL-2.1 "are never committed". The branch's GPL-3.0.txt and LGPL-2.1.txt were deliberately not taken. | delete after slot-1 is released: rejected variant of C55, main has the clean version |
| claude/linux-ci-speed-a6a471 (also origin) | 0c8a22d27 | 302 / 12 | 5 / 0 | superseded | Contains all of chore/c55-linux-package (ancestor) plus 0e51f4b02 (pinned sccache, 8 shards) and 42c8fdea6 (apt timeouts/retries). Main's linux-ci.yml has the pinned sccache in the Actions cache (lines 10-14, 82-109), 8 duration-balanced shards and the short apt timeouts (59-60), landed through ba41865ba. | delete: everything landed on main in the clean C55 merge |
| feat/amend1207-a-f | 42785c7f4 | 2887 / 29 | 21 / 5 | unique (duplicate of MG-896) | feat/mg-896-consent-store is its ancestor. Its 21 `+` commits are exactly the MG-896 commits; its 5 other commits (6356c3c03, ae52529c8, 641c1c642, 5ae976cb6, 42785c7f4: amendment-queue and readiness docs) are `-` (in main). | delete once MG-896 is kept on its own branch (redundant copy); owner judgment, see below |
| feat/mg-896-consent-store | fe3154863 | 2969 / 25 | 21 / 2 | **unique** | MG-896 "One consent store for the studio CLI and the studio window" is `pending` on main's ledger. Full Spec Kit run (specify..converge, checklist 28/28, T001-T018 done, slot full Release 1684/1688). Adds Qt-free src/workspace/consent_store.cpp + include/midigenesis/workspace/consent_store.h (not on main), test cli.r6_consent_single_store, parity scripts, docs/cli/provider-state.md. 30 of its 31 changed files were never on main. Main has not touched src/qt/consent.cpp, consent.h, src/cli/studio_provider.cpp, tests/qt/test_consent.cpp or parity_check.cpp since the merge-base; only scripts/experiments/studio.py moved (41 main commits; the branch only regenerated its wrappers). | **keep; merge later** (post paid-window sweep): finished work, needs main merged in, studio.py wrappers regenerated, specs re-checked and a gate |
| feat/mg-960-965-equivalence-removal | 0fe13cf72 | 1877 / 42 | 41 / 0 | superseded | 60 files changed: 33 same as main, the other 27 (specs/960..965) appear in main's history and were later edited on main. MG-960..965 are `pass` on main (source revisions 7e989294a, 8c7c48f00, d477a5040). | delete: early group branch, features passed on main through later branches |
| feat/mg-970-973-evidence-harnesses | ee4d23451 | 1917 / 32 | 31 / 0 | superseded | Spec Kit planning commits only (bind a4f151dc2 .. analyze e5d948eac), files are specs/970..973. 21 same as main, 10 seen on main, 10 never on main (all specs/972 planning drafts). MG-970..973 are `pass` on main (8c7c48f00 / 7e989294a) with main's own later spec versions. | delete: planning drafts replaced by the gated specs on main |
| feat/mg-974-975-corpus-harnesses | 86994c1a4 | 1912 / 17 | 16 / 0 | superseded | Spec Kit planning commits only (a83373bc5 .. 157b12429). 14 specs/975 files never on main (early drafts, e.g. contracts/kit.md, no-peek.md). MG-974 and MG-975 are `pass` on main (7e989294a). | delete: planning drafts replaced by the gated specs on main |
| feat/mg-976-979-entry-tests-1 | 19c029555 | 1765 / 30 | 29 / 0 | superseded | 44 files: 30 same as main, 14 seen on main (later edited). MG-976..979 are `pass` on main (d477a5040), closed through feat/mg-976-978-close (7f7f389af) and feat/mg-979-980-close (df0676926). | delete |
| feat/mg-980-982-entry-tests-2 | dae8609ff | 1817 / 22 | 21 / 0 | superseded | 36 files: 30 same as main, 6 seen on main. MG-980..982 are `pass` on main (d477a5040), closed through df0676926 and 9b0009a25. | delete |
| integ/f7-linux (also origin) | 8e9612e19 | 753 / 13 | 8 / 2 | superseded | F7-1 and F7-10 are `-`. The `+` fixes landed on main as the macOS fixes: F7-2 = MAC-BUILD-012 b034613a2 (loadFreezeEntries); F7-5 = MAC-TEST-031 (program suffix); F7-6 = MAC-TEST-033 38a454552 / 832f33902 (copy2); F7-7 and F7-9 = MAC-TEST-036 fc631e947 (no absolute local paths); F7-8 = MAC-RUN-015 (python3 off Windows, main tools/evidence/release.cpp:189, op_session.cpp:138, equiv_run.cpp:156); F7-4 = MAC-TEST-034 (poller listed once). Its op_check.py and run_state.cpp are older than main's (main added MG-963/MG-959b content since). | delete |
| integ/f8-linux (also origin) | a20120f71 | 620 / 3 | 2 / 0 | superseded | F8-1 f2a8dda88 = main 93595050c MAC-TEST-039 (absolute planted path for research.r7_equiv_e41). F8-2 a20120f71 (test waits for a fresh second) is replaced by a product fix on main: 26c343b1d MAC-TEST-037b (release assemble reserves <stamp>-<n>, tools/evidence/release.cpp:467-490) plus ddee2c681 MAC-TEST-037c. | delete |
| integ/f9-main-precheck (also origin) | 26f6f1d37 | 560 / 2 | 1 / 0 | superseded; checked out in worktree integ-f6-linux | One `+` commit, F9-1 (windows_only rows with present 0 are not lost names in governance.r6_test_lists_per_area). Main has the same rule from ffe0baf77 MAC-TEST-041 (tests/r6/process/test_lists_per_area.cmake:145-148). The other 32 differing files are older copies from its 560-commit-old base. | delete after the integ-f6-linux worktree is removed |
| run/x38-regen | 95e791ade | 1412 / 11 | 11 / 0 | **unique**; in use (slot-7) | 11 docs commits (6e40bc99f .. 95e791ade): X38 run plan for the MG-286/MG-375/MG-642 corpus regeneration and its bash scripts, all under docs/lab/engineering/rounds/round6/x38/ (finalize.sh, run-plan.md, run_mg286_local.sh, run_mg375_local.sh, watch.sh); none on main (main has no x38/ folder). Main records the X38 results (ed0cc1594, ed57f6ae1, 628769c47) but not this plan. | keep while slot-7 / X38 work is open; then owner decides whether run-plan.md goes to main as the run record (the .sh files conflict with the C++/CMake tooling rule unless kept as a historical record) |
| run/paid-build | 17c4a82bd | 704 / 0 | 0 / 0 | in main; in use (slot-4) | Fully merged (head is main commit 17c4a82bd "key-ring hard stop back to 2026-12-12 23:59 EST"). Build for the paid runs. | keep until the paid window closes (2026-12-12 23:59 EST) and slot-4 is released; then delete (no unique content) |
| research/paper (also origin) | 44a8f02ea | 20 / 25 | 24 / 0 | **unique**; in use (research session, worktree research-paper) | Active research branch, last commit 2026-12-09 17:16. Unique docs: certificate-b-checklist-2026-12-09.md, baseline-readiness-note.md, paper/v2/rp031-stage1-commands.md, rev14/15/18 review-audit notes, run-readiness-matrix update, CLAUDE.md research section. | keep (owned by the research session; merged into main by its own process) |
| origin/platform/macos-arm64 (remote only) | fbbfb73fa | 127 / 339 | 270 / 1 | in main except the channel log; in use (Mac session) | Since its last merge of main (285dd7df1) the branch changed 2 files: cmake/MidiGenesisInstall.cmake, now identical to main (MAC-CI-007 cherry-picked as a8bd4a5f7 / 227f74615), and docs/lab/macos.md (+2263 lines of channel messages, not on main). The 270 `+` commits are MAC-* fixes picked onto main under new ids (for example MAC-BUILD-012, MAC-TEST-033, MAC-RUN-015). | keep: the Mac session pushes only there and macos.md is the live channel; owner decides later whether macos.md is merged as a record |

### Counts

- Audited: 16 (13 local unmerged non-round8 branches, run/paid-build, research/paper, origin/platform/macos-arm64).
- In main / patch-equivalent: 1 (run/paid-build, also in use).
- Superseded: 10 (chore/c55-linux-package, claude/linux-ci-speed-a6a471, feat/mg-960-965, feat/mg-970-973,
  feat/mg-974-975, feat/mg-976-979-1, feat/mg-980-982-2, integ/f7-linux, integ/f8-linux, integ/f9-main-precheck).
- Unique: 4 (feat/mg-896-consent-store, feat/amend1207-a-f as its redundant copy, run/x38-regen, research/paper).
- Remote only, in use: 1 (origin/platform/macos-arm64; code in main, channel log unique).
- In use by a slot, worktree or session: c55 (slot-1), run/paid-build (slot-4), run/x38-regen (slot-7),
  integ/f9-main-precheck (worktree integ-f6-linux), research/paper (research-paper worktree), macos-arm64 (Mac session).

### Recommendation list

Delete (local and origin where present), once nothing holds them:

1. claude/linux-ci-speed-a6a471 (local + origin)
2. feat/mg-960-965-equivalence-removal
3. feat/mg-970-973-evidence-harnesses
4. feat/mg-974-975-corpus-harnesses
5. feat/mg-976-979-entry-tests-1
6. feat/mg-980-982-entry-tests-2
7. integ/f7-linux (local + origin)
8. integ/f8-linux (local + origin)
9. integ/f9-main-precheck (local + origin), after the integ-f6-linux worktree is removed
10. chore/c55-linux-package (local + origin), after slot-1 is released
11. run/paid-build, after the paid window closes and slot-4 is released
12. feat/amend1207-a-f, once the owner confirms feat/mg-896-consent-store is the branch kept for MG-896

Keep:

- feat/mg-896-consent-store: unique, complete MG-896 work; merge it in the post-experiments sweep.
- run/x38-regen: X38 run plan and scripts; in use by slot-7.
- research/paper: active research branch.
- origin/platform/macos-arm64: active Mac channel.

### Needs the owner's judgment

1. **MG-896 (feat/mg-896-consent-store)**: finished but never merged; MG-896 is still `pending` on main. Recommended
   default: merge it after the paid window (2026-12-12 23:59 EST) in the post-experiments sweep: merge main into the
   branch, regenerate the studio.py client wrappers and the CLI evidence reference, re-check the checklists, gate.
   Its consent-store design (per-user store, fail closed on damage, legacy import) changes consent handling, so it
   is not a routine pick; the Round 8 plan may want it as a Round 8 feature instead. Keep only one of the two
   branches: feat/mg-896-consent-store is the canonical name; feat/amend1207-a-f adds only commits already on main
   (plus merge resolutions of an old main).
2. **run/x38-regen**: whether run-plan.md (and the bash run scripts, as a historical record) should go to main as
   the record of the X38 regeneration, or stay only on the branch and the results repo. Default: merge run-plan.md
   only, docs only, after slot-7 is released.
3. **docs/lab/macos.md on platform/macos-arm64**: whether the channel log is merged into main at the X06 closeout or
   left on the branch. Default: leave it on the branch until the Mac session ends.
4. **Deleting origin branches** (c55, linux-ci-speed, f7, f8, f9) changes the remote; this needs the owner's go,
   as does every deletion in this list.

### Deep review (hunk level, 2026-12-09)

Scope: the 10 branches classed superseded above, plus feat/amend1207-a-f. feat/mg-896-consent-store, run/x38-regen
and platform/macos-arm64 are reviewed separately. Method: for every `+` commit of `git cherry main <branch>`, each
added line of each hunk was looked up in main's current file. Where lines were missing, main was searched for the
same behaviour under another commit (`git log --grep`, `git grep`). For specs-only branches, each changed file was
checked for being identical to main or for its blob appearing in main's history (main had that exact content, then
moved on). Branch-only files under specs/ and .autonomy/ were listed with `git ls-tree` against main. Read-only
through git objects only.

**Result: nothing LOST.** Every hunk is either present on main or deliberately superseded. The only branch-only files
are early Spec Kit drafts of MG-972 and MG-975 that main deliberately redid. They are listed below and nothing on main
references them.

#### chore/c55-linux-package (3 `+`) and claude/linux-ci-speed-a6a471 (5 `+`, contains c55)

- 3351956f2 C55 CPack per platform, INSTALL_RPATH `$ORIGIN/../lib`: present. Main MidiGenesisInstall.cmake:87-90
  (INSTALL_RPATH) and :167 (TGZ linux-x64), merged as ba41865ba / a1a502388.
- 2f771a868 licence texts from docs/licenses/texts (adds GPL-3.0.txt, LGPL-2.1.txt): **deliberately superseded**.
  Main's C55 redo ("without repository licence texts", a1a502388) takes the texts from
  MIDIGENESIS_LICENSE_TEXTS_DIR (/usr/share/common-licenses). Only LGPL-3.0 and GFDL-1.3 are kept as a macOS
  fallback. MidiGenesisInstall.cmake:64-67 says GPL-3 and LGPL-2.1 "are never committed", because the
  forbidden-term scan covers the whole tree. The branch's simpler foreach is also older than main's.
- ac7149dca linux-ci TGZ build, Xvfb smoke, 14-day artifact: present. Main linux-ci.yml:143-173.
- 0e51f4b02 pinned sccache with the Actions cache, 8 balanced shards: present. linux-ci.yml:10-14, 48, 82-109.
- 42c8fdea6 short apt timeouts and retries: present. linux-ci.yml:59-60.
- The rest of the branch diff is main being newer, not branch content:
  - the cancel-safe `${{ !cancelled() && ... }}` conditions replace `always()`;
  - timeout-minutes is 150, not 120;
  - the macOS DragNDrop/.app/codesign block and MAC-CI-007 come from C56;
  - the old single-job c55 workflow is replaced by the shard layout, which keeps the note-identity step
    (linux-ci.yml:181) and the windows_only listing (:183).
- Branch-only specs/.autonomy files: none.

#### integ/f7-linux (8 `+`, 2 `-`)

- F7-2 d819d0c0a loadFreezeEntries: present, all lines (main b034613a2 MAC-BUILD-012).
- F7-3 7be1d6589 Qt includes allowed in the support headers, mg_test_font.h: present, other wording. Main
  test_oracle_allowlist.cmake:18, :29-30 (SUPPORT_FREE includes mg_test_font.h), :408 (Qt(Core|Gui|Test)/ allowed).
- F7-4 648055b7a poller listed once, name.exe = name: present. Main honesty-reasons.json (MAC-TEST-034 e9906e474),
  test_honesty.cpp:54-57 (.exe-insensitive key). Only one comment line differs.
- F7-5 2c43c82ba platform program suffix in 17 entry/equivalence tests: present, other form. Main writes it inline as
  `"mg_evidence.exe" if os.name == "nt" else "mg_evidence"`, for example test_e02_entry.py:44,50 and
  equiv_m4.py:225,585,794 (MAC-TEST-031 196b73977, carried by the 1a7b401e3 merge).
- F7-6 e9575b226 copy2 for the stand-in: present. Main run_entry_check.py:290, :318 (MAC-TEST-033/042).
- F7-7 07c14b7cc home folder written as `~` (relOf in run_state.cpp): present, other place. Main tools/evidence/run.cpp:122-139
  replaces the home folder with `~` in every run output (MAC-TEST-036 fc631e947); run_state.cpp:146 resolves USERPROFILE.
- F7-8 d27b77f04 python3 off Windows via kDefaultPython: present, other form. Main ternaries in equiv_run.cpp:156,
  op_session.cpp:138, release.cpp:189 (MAC-RUN-015). There is no shared constant, so a later tidy-up could add one.
  That is cosmetic only and not lost behaviour.
- F7-9 a3129b889 session.json checked for credential text only: present. Main op_check.py:285-302 (session.json named
  as the declared exception).
- Branch-only files: none. Its op_check.py and run_state.cpp are older than main's (main added the MG-963 oracle
  runner and MG-959b lint drafts).

#### integ/f8-linux (2 `+`)

- F8-1 f2a8dda88 planted counterexample folder absolute on every platform: present. Main test_e41.py:24-25
  (MAC-TEST-039 93595050c).
- F8-2 a20120f71 test waits for a fresh second before each `assemble --dev-bin`: **deliberately superseded** by a
  product fix. Main 26c343b1d (MAC-TEST-037b): `mg_evidence release assemble` reserves `<stamp>-<n>` when the second
  is taken (release.cpp:467-490). ddee2c681 (MAC-TEST-037c) plants a taken stamp in release_check.py:142-160. The
  race is removed at the source instead of being timed around in the test.

#### integ/f9-main-precheck (1 `+`)

- F9-1 26f6f1d37 off-Windows `present 0` registry rows are not lost names (TL-009): present. Main
  test_lists_per_area.cmake:145-158 (MAC-TEST-041 ffe0baf77).
- The branch also turned `;` into `,` before splitting rows. Main does not need that: MidiGenesisWindowsOnly.cmake:31
  refuses a REASON containing a semicolon at registration, and 0af51f67d fixed the one reason that had one.
- Its other 32 differing files are older copies from its base, 560 commits back.

#### feat/mg-960-965, feat/mg-976-979-entry-tests-1, feat/mg-980-982-entry-tests-2 (specs only)

- Every changed file is under specs/. Each is identical to main (33, 30, 30 files) or its exact blob appears in
  main's history and was later edited on main (27, 14, 6 files). The branches hold nothing main never had.
- MG-960..965 and MG-976..982 are `pass` on main.
- Branch-only specs/.autonomy files: none.

#### feat/mg-970-973-evidence-harnesses and feat/mg-974-975-corpus-harnesses (specs only)

- MG-970, 971 and 973 specs, and MG-974 specs: identical to main or seen in main's history.
- MG-972 and MG-975 specs (10 + 14 files, Dec 7 drafts): never on main. **Deliberately superseded**: main rebound
  both features on Dec 8 (8bec3e6f4 "bind(MG-972, MG-975)") and ran specify..checklist again (0dfda4a17..519af192e;
  62e86bafe..47598c20c). Both passed on that main version (source revision 7e989294a). The harness work merged through
  later branches (1b2de14e7, 95f1eabd2, 08f4eecdb).
- **Spec files that exist only on these branches** (drafts, not referenced by any main record, ledger or doc):
  - specs/972-mg-972-convert-runner-process/checklists/conversion.md, contracts/converted-tests.md;
  - specs/975-mg-975-runner-standins-recorded-input-checks/checklists/standins-nopeek.md and
    contracts/ctests.md, kit.md, no-peek.md, regeneration.md, standins.md.

  They are not evidence of record. Deleting the branches loses only these superseded drafts.

#### feat/amend1207-a-f (21 `+`, 5 `-`)

- The 21 `+` commits are the MG-896 commits, identical to feat/mg-896-consent-store (its ancestor). The 5 `-` commits
  (amendment-queue, readiness and PM disposition docs) are on main.
- Its 3 merge commits bring in only older main content. In the MG-896 file set, it differs from
  feat/mg-896-consent-store in two ways:
  - The b5a299b12 merge took parity-report.md "from main". That **drops the MG-896 seam rows** (`consent record`,
    `consent show`; studio commands 9 seam / 79 cli_only on the 896 branch against 7 / 86 here).
  - It adds older main versions of studio.py, command-catalog.md, parity-map.json, cli.md and amendment-queue.md.
- So it is a worse copy of MG-896. Its specs/896 files are the same as the 896 branch's, and those are the only
  branch-only specs (covered by the separate MG-896 review).

#### Final recommendations

| Branch | Final | Reason |
|---|---|---|
| chore/c55-linux-package | delete (after slot-1 is released; local + origin) | all hunks on main or deliberately dropped (GPL-3/LGPL-2.1 texts) |
| claude/linux-ci-speed-a6a471 | delete (local + origin) | all hunks on main |
| integ/f7-linux | delete (local + origin) | all 8 fixes on main as MAC-* commits |
| integ/f8-linux | delete (local + origin) | F8-1 on main; F8-2 replaced by the product fix MAC-TEST-037b |
| integ/f9-main-precheck | delete (after the integ-f6-linux worktree is removed; local + origin) | F9-1 on main as MAC-TEST-041 |
| feat/mg-960-965-equivalence-removal | delete | specs only, all content passed through main |
| feat/mg-970-973-evidence-harnesses | delete | specs only; MG-972 drafts superseded by main's Dec 8 rebind |
| feat/mg-974-975-corpus-harnesses | delete | specs only; MG-975 drafts superseded by main's Dec 8 rebind |
| feat/mg-976-979-entry-tests-1 | delete | specs only, all content passed through main |
| feat/mg-980-982-entry-tests-2 | delete | specs only, all content passed through main |
| feat/amend1207-a-f | delete | MG-896 copy with lost seam rows in parity-report.md; feat/mg-896-consent-store is the source to keep |

Every deletion still needs the owner's go. No cherry-pick and no new Round 8 item is needed for these 11 branches.

## Unique branches review (Round 8 planning, 2026-12-09)

Read-only review of the four branches the kept-branches audit (`round8/plan-branch-audit`,
`kept-branches-audit.md`) classed as unique. Main at review time: 07a97733e. Everything was read through git objects
(`log`, `diff`, `cherry`, `show`, `ls-tree`, `merge-tree --write-tree`). Nothing was checked out, merged, deleted or
pushed, and nothing was built. Slot-7 was not touched.

### 1. feat/mg-896-consent-store (fe3154863)

Merge base with main: aec49b619. 25 commits. 31 files changed (+2004/-82): a new Qt-free store
(`include/midigenesis/workspace/consent_store.h`, `src/workspace/consent_store.cpp`, 441 lines), the CLI routes in
`src/cli/studio_provider.cpp`, the Qt facade in `src/qt/consent.cpp`/`consent.h`, the test
`cli.r6_consent_single_store` (432 lines, six modes), a per-test store file in `tests/CMakeLists.txt`, parity scripts,
generated docs, and the spec folder. The branch also carries two amendment-queue docs commits (6356c3c03, ae52529c8)
that are already on main.

#### 1.1 Code review

What is right:

- Qt-free core. The store is in mg_core (`src/workspace/`), includes only core and workspace headers, and needs no
  network. The Qt side is a thin facade.
- Fail closed. A damaged file (bad JSON, wrong schema, missing arrays) gives `ws.consent.store_damaged`, every read
  returns "no grant", and `update` refuses to overwrite the file. A grant with any invalid field is ignored. A dry run
  never imports and never grants. A busy lock (5 s bound) refuses the record and writes nothing.
- No silent grant on migration. Legacy song rows (`mg.studio.consent`, `--i-agree`) and window settings keys are
  imported once. An import marker (`song:<project>:<scope>:<16 hex>` or `settings:consent/<hash>`) keeps a revoked grant
  revoked, and revoke-all keeps the markers. A settings key whose hash does not match its value is skipped.
- Song binding. A song grant needs both the project id and a random 32-hex anchor stored in the song, so a pinned run
  that reuses a project id does not inherit an older song's grant. This is tested in the `narrow` mode.
- No credentials. Grants hold only provider, destination, model, scope, actor, time and source. The existing Qt test
  checks that the test key does not appear in the store file.
- Atomic write: write to a temporary file, then rename, with the rename retried within the lock wait for Windows
  readers.
- Offline default, the announced fallback, no silent switch and no resend are not touched. The store only answers
  "is there consent"; it sends nothing.

Findings (severity is my own call):

1. **Major (consent): a failed revoke is silent and the grant stays live.**
   - `ConsentStore::revoke` and `revokeAll` (`src/qt/consent.cpp`) clear the session grant, remove the legacy key and
     notify listeners even when `shared_->revokeProvider`/`revokeAll` fails. The failure is only stored in
     `lastError_`.
   - No caller reads `lastError()`: `provider_studio.cpp:501` and `claude_connect_service.cpp:204` call `revoke`, and
     the grant paths are `composer_session.cpp:267`, `mainwindow.cpp:1431` and `provider_studio.cpp:533`.
   - With the store busy (lock held for more than 5 s) or an I/O error, the window shows the grant as revoked, but the
     persistent grant is still in the file. The next `grantFor` returns Persistent.
   - Spec FR-005 says revoke MUST write the store; no FR covers a failed write. No test covers revoke on a busy store.
   - Fix: return a status from `revoke`/`revokeAll`, show the failure in the UI, and refuse sends for that
     destination until a revoke succeeds. Add a busy-store revoke test.
2. **Medium: race when breaking a stale lock.**
   - `StoreLock` removes a lock file older than 60 s and retries. Two waiters can both see the stale lock. A removes it
     and creates its own; then B removes A's new lock and creates its own. Both now hold the lock, and one update is
     lost.
   - The destructor also removes the path even if another process re-created it.
   - This needs a writer that died holding the lock, so it is rare. Fix: rename the stale lock to a unique name
     before deleting it, and store a token in the lock so the holder removes only its own.
3. **Medium (tests): some test processes may use the real per-user store.**
   - The per-test `MIDIGENESIS_CONSENT_STORE` loop in `tests/CMakeLists.txt` runs on the directory's test list
     before `oracles/CMakeLists.txt` is included. Oracle tests added after that point get no override and would fall
     back to `%APPDATA%/MidiGenesis/consent-store.json`.
   - Processes run outside CTest have no override either: evidence entry runs, `real_validation`, operator sessions.
     That includes E42, whose setup calls `studio consent record` (`tests/r6/e42/test_e42.cpp:89-109`;
     `tests/evidence/entries/m4/equiv_m4.py:589`). After the merge, such a run writes to and reads from the person's
     real consent store.
   - Fix: apply the override after every include, and give the evidence runner its own store path (a run-folder
     store).
4. **Medium (evidence compatibility): the merge changes recorded behaviour.**
   - `consent record` no longer writes a song row, and `consent show` gains `provider_grants`.
   - Fixtures that pin the old behaviour will need review: the m4 capture
     `tests/evidence/entries/m4/fixtures/captures/e42/consent-record.json` and the catalog/help captures
     (`tests/evidence/entries/*/help*.json`).
   - It is a change to a build input of the frozen RC1 binaries. It must not reach any run of the paid window.
5. **Low: the final path fallback is relative.** With no APPDATA, LOCALAPPDATA or HOME, the store goes to
   `MidiGenesis/consent-store.json` in the current directory, which could be a repository checkout. Refuse instead
   (`ws.consent.store_io`).
6. **Low: no fsync before the rename.** On a power loss the file can be empty. It then reads as damaged, which fails
   closed, but the store stays stuck until someone fixes the file by hand; there is no documented reset command.
7. **Low: the window rewrites the store every time it starts.** Every `ConsentStore` construction calls
   `recordProvider` once per legacy key. Each call takes the lock and rewrites the file, even when the marker already
   exists, because `update` always writes. Fix: skip the write when the change made no difference.
8. **Low (forward compatibility): unknown grants are dropped on write.** A grant of an unknown kind or with a bad
   field is dropped from the file on the next write, so an older build would erase a newer build's grants. Acceptable
   while the schema is `/1`. Record it as a rule for `/2`.
9. **Low (tests): the core store is only tested in Qt builds.**
   - `cli.r6_consent_single_store` is registered only when Qt is built, so the core-only preset never tests this
     mg_core code.
   - The `store` mode could be a core test.
   - No test injects a failure mid-replace (rename error, disk full).

Test strength otherwise is good: six modes cover damaged, busy, stale lock, two concurrent recorders on provider and
song grants, location order, CLI-to-window crossing, migration with a revoke and re-import attempt, and per-song
narrowing.

#### 1.2 Trial merge with main

`git merge-tree --write-tree main feat/mg-896-consent-store` gives tree fc4dd4805 with 3 conflicts:

| File | Conflict | Resolution |
|---|---|---|
| `docs/lab/engineering/rounds/round6/amendment-queue.md` | add/add | take main's. The branch's version is an earlier copy of the same file; main has items (h) and the classification and disposition sections after it. |
| `docs/lab/reference/cli/parity-report.md` | content (counts table: main 138 studio commands, branch 96) | regenerate |
| `scripts/experiments/studio.py` | content (generated api block) | regenerate |

These merged cleanly but must still be regenerated, because they are generated files:

- `docs/lab/reference/cli/command-catalog.md`
- `docs/lab/reference/cli/parity-map.json`
- `docs/lab/engineering/rounds/round6/evidence-release/cli.md`
- the studio action audit (the consent dialogs gained `audit_reason`)

The branch's regeneration path no longer exists on main: `evidence.py cli-reference write` was replaced by MG-916
(`scripts/experiments/evidence.py:130-132` prints the replacement). On main, one step regenerates everything:
`cmake -P cmake/regen_generated.cmake` (or `cmake/goldens_update.cmake`). It covers the command catalog, the
evidence-release cli.md, the studio action audit and the studio.py api block (`cmake/regen_generated.cmake:8`,
`:116`).

The source files merge cleanly. Main has not changed `src/cli/studio_provider.cpp`, `src/qt/consent.cpp` or `consent.h`
since the merge base. The service API the store uses (`viewPreference`, `setViewPreference`, `readOnly`) is unchanged
(`include/midigenesis/workspace/service.h:223`, `:306-307`).

#### 1.3 Ledger and spec state

- On main, MG-896 is `pending`: attempts 0, no source_revision, no started_utc, next action "bind feature and execute
  actual SpecKit workflow". All 5 predecessors (MG-893, 732, 694, 651, 652) are `pass`.
- The spec folder `specs/896-mg-896-one-consent-store-for-the-studio-cli-and` exists only on the branch (absent on
  main). It has all of the required files and `started.json` (2026-12-06T20:42:00Z).
- Checklists: requirements 16/16 and security 28/28, 0 open. tasks.md: 18/18 done.
- spec.md has no `[NEEDS CLARIFICATION` marker. The only match in the folder is the checklist line "No
  [NEEDS CLARIFICATION] markers remain".

Can it be recorded? The validator would accept it on a gate whose revision contains the spec. The ingredients are
there: the folder has the four required documents, 0 unticked items, no marker, and `started.json` satisfies NO-START.
But four things stand in the way:

- **Review fixes change the spec.** Fixing finding 1 needs a new FR (revoke failure). That has to happen before the
  gate, because editing spec or plan after the gate makes the evidence stale.
- **The recording window is closed.** Main's ledger takes no change until X06. Round 8 records live only on
  `round8/integ`, but MG-896 is a Round 6 id on main's ledger.
- **The run would be stale.** The branch's full run (1684/1688) is on an old main.
- **The test inputs it touches are frozen.** Main's E42/m4 captures must be checked against the new behaviour.

#### 1.4 Recommendation

Keep. Do not merge before X06: it changes a build input of the frozen binaries, and E42 calls `consent record`. Merge
path after X06:

1. On a fresh branch from the post-X06 main, merge `feat/mg-896-consent-store`. Resolve: amendment-queue taken from
   main; parity report and studio.py regenerated with `cmake/regen_generated.cmake`.
2. Fix findings 1-3 (and the cheap 5 and 7). Put the revoke-failure rule in as a spec amendment (`amendments/001.md`,
   named in the ledger notes) or as an edit before the gate.
3. Re-check the E42 and m4 captures and the help captures against the new consent behaviour. Golden changes need
   explicit approval.
4. Targeted tests, then one batch gate on the exact merge SHA, then record MG-896.

Alternatively, re-scope it as a Round 8 F39 (consent/no-send) item that reuses this code. Owner choice; my default is
to finish it as MG-896.

### 2. feat/amend1207-a-f (42785c7f4)

`feat/mg-896-consent-store` is its ancestor. Beyond fe3154863 it has 94 commits and 93 changed files.

- **The 5 cherry `-` commits are all patch-equivalent on main:** 6356c3c03, ae52529c8, 641c1c642, 5ae976cb6 and
  42785c7f4 (amendment-queue items, the classification proposal, the MG-769 readiness draft, the PM disposition).
- **The other commits are merges of an old main and old group branches into this branch.** Those groups are
  MG-763/767/768/787/788, the resume prompts and the CLAUDE.md token share.
- **File check over all 93 files that differ from fe3154863:**
  - 59 files are byte-identical to main.
  - 31 match a blob in main's history (main has since moved on).
  - 3 are generated files: `evidence-release/cli.md`, `command-catalog.md`, `parity-map.json`.
- **Line check on those 3 generated files:** every added line is on main except 7, and all 7 are superseded on main.
  - The catalog counters ("minor 103", "Commands: 103") are now 138 on main.
  - Two description and answer-field lines were later extended on main:
    - "decision records of autonomous run N with the hash-chain check" now ends with "(--trace: ...)", at
      `command-catalog.md:14822`.
    - The auto run answer fields now include `guard` and `provider`, at `evidence-release/cli.md:1002`.

Conclusion: this branch holds nothing that is not either the MG-896 work or already on main. **Recommendation: delete
it** once the owner confirms `feat/mg-896-consent-store` is the branch kept for MG-896.

### 3. run/x38-regen (95e791ade)

Merge base 6d4cc7969. It has 11 docs commits from 2026-12-07 20:01 to 2026-12-08 08:48 EST. All of them are under
`docs/lab/engineering/rounds/round6/x38/`:

- **`run-plan.md` (174 lines):** the X38 regeneration plan for the MG-286, MG-375 and MG-642 corpus. It records:
  - the approvals: 80 USD on research's Evidence share, deviation item 23, owner 4A;
  - the build and binary copies: `out/x38-bin/6d4cc7969` with a sha256 manifest;
  - the fixed parameters: tuning prompts only, qwen3.8-27b at context 66048, claude-opus-5-5, maxRepairs 2, 6 tool
    iterations;
  - what each run folder records;
  - commands per source, the C33 dry-run worst cases, and the lead's spend-projection rule for claude-tools;
  - Phase A results, including the lead note about the duplicate finalize and the aborted duplicate MG-375 start.
- **`run_mg286_local.sh`, `run_mg375_local.sh` (bash):** they wrap `mg_qt_tests.exe real_validation bench|fullsong`.
  They check the LM Studio context read-only with curl on loopback and write to `.autonomy/evidence/MG-*/regen-*`.
- **`finalize.sh`:** writes run-meta.json, recomputes attempts, writes MANIFEST.sha256 and copies the folder to
  MidiGenesis-out. **`watch.sh`:** a progress and stall monitor.

What main already holds: the results record `docs/lab/round7/x38-verification-2026-12-08.md` (ed0cc1594, ed57f6ae1).
It covers 10 run folders and their manifests, the build split (6d4cc7969 for local, 17c4a82bd for Claude) and spend of
57.28 USD (58.73 with the item 25 partial run). MG-947 and MG-944 used the corpus (628769c47). The run plan and scripts
are not on main.

Findings:

- **The plan stops at Phase A.** The Claude runs of 2026-12-08 (183354Z..230710Z) appear only in the verification
  note. MG-642 (the Phase B real song) does not appear in the verification note's table, so whether it ran is not
  recorded on either side.
- **The scripts conflict with the tooling rule.** They are bash run scripts with hard-coded absolute paths in a docs
  folder, and they call `python -I out/x38-tools/attempts.py`. That Python helper is untracked (it lives in out/) and
  carries the offline recompute logic, so the recompute cannot be reproduced from the repository.
  - Repository tooling must be C++/CMake, and Python is allowed only in `scripts/experiments/`. As a historical
    record of what was run they are acceptable; as tooling they are not.
  - Round 8 F46 (native experiment kit) is the place for a reusable version.
- **finalize.sh writes asserted values, not measured ones.** It hard-codes `build_commit` 6d4cc7969 and a literal
  compiler string, but Phase B ran on 17c4a82bd. If finalize.sh produced the Phase B run-meta.json files, their
  `build_commit` field is wrong. The verification note's per-run build column must then have come from elsewhere.
  Research should confirm which value each folder's run-meta.json holds.
- **The cap wording differs.** The plan says "80 USD cap"; the verification note says "the 415 USD cumulative cap
  (item 25)". This is probably an owner amendment between the two; it should be stated once in the run record.

Recommendation: keep until slot-7 is released. After the window:

- Commit `run-plan.md` to main as the run record (docs only), with a short addendum: Phase B commands as run, MG-642
  outcome, cap amendment, and a pointer to the verification note.
- Put the four bash scripts and `attempts.py` beside the run folders in the private MidiGenesis-out repository (they
  are run artifacts), not on main.
- Then delete the branch.
- Docs count: one file in an engineering round folder that F43 will fold later.

### 4. origin/platform/macos-arm64 (fbbfb73fa)

All code is on main.

- **Last merge of main:** fa8784ca9 merged main 285dd7df1, which is an ancestor of main.
  `git diff 285dd7df1 fa8784ca9` outside `docs/lab/macos.md` is empty, so the merge result was main's tree plus the
  channel log.
- **Since then, 12 commits touch only two files:**
  - `cmake/MidiGenesisInstall.cmake` (MAC-CI-007, f731ba097) is now byte-identical to main (picked as
    a8bd4a5f7/227f74615).
  - `docs/lab/macos.md`.
- The 270 cherry `+` commits are MAC-* fixes that reached main under new commits. Their content is in main's tree.

`docs/lab/macos.md` delta:

- **Size:** main has 1,131 lines (124 KB); the branch has 3,380 lines (406 KB). About 2,250 lines are added and 7 are
  removed or reworded (the old "work in progress, not merged" status line and some superseded plan headings).
- **Content:** the channel record of 2026-12-07..09.
  - Toolchain and environment table (sanitized: no serial, UUID or account name).
  - Build, compiler, warning, link, test and runtime registers.
  - The MAC-SEC-001 Keychain design.
  - CI and packaging proposals.
  - Windows PM status boards, task lists and replies; the macos-ci run history up to the first fully green run
    (48220452268).
  - MAC-CI-007 (QSQLITE driver only).
  - PM status notes up to 2026-12-09 12:42 EST.
- **Sensitivity:** no secrets or credentials. The only home paths are `/Users/me` (a test fixture literal) and
  `/Users/...`, plus CI runner paths.
- **Owner-relevant content:** it repeats owner decisions verbatim (platform amendment, three-CI rule). Those are also on
  main in CLAUDE.md and the constitution.

Should it go to main at X06? It is a channel log, not product documentation. It would add a single 406 KB file to the
docs count, which has a 39-file maximum.

Recommendation: at X06, once the Mac session ends, do one ordinary merge of the branch into main. That makes the full
log part of main's history, so it stays reachable when the branch is deleted, with no archive and no tag. In the same
change, or in F43, replace `docs/lab/macos.md` on main with a short current macOS status (supported build, CI,
packaging, open blockers, MAC-SEC-001 state), or remove it. Until X06, keep the branch: it is the live channel.

### Needs the owner

1. **MG-896:** finish as MG-896 after X06 with the review fixes (default), or re-scope into Round 8 F39. Finding 1 (a
   silent failed revoke leaves consent live) is a consent-rule defect and should be fixed before any merge.
2. **Delete feat/amend1207-a-f** (no unique content).
3. **X38:**
   - whether `run-plan.md` plus an addendum goes to main as the run record, with the scripts and `attempts.py` kept in
     MidiGenesis-out;
   - research should confirm the `build_commit` in the Phase B run-meta.json files;
   - the 80 vs 415 USD cap wording.
4. **macos.md:** one history-preserving merge at X06, then a short status file or removal under F43 (default), or keep
   the branch indefinitely.

## MIDI for Ableton: engineering-share run plan (exploratory, 2026-12-09)

Owner decisions: 2026-12-07 (lead session) "MIDI for Ableton gets $400. Engineering runs full songs and albums with
the newest Opus, from a copied main build. Every song is kept as a .mid under out/ with a sha256 index"; 2026-12-09
(engineering session) "approved recommended" for this plan and a 2-song pilot; 2026-12-09 (PM session, relayed)
"Yes, as proposed" and, for money left after the pilot, "Decide after pilot". Runs are exploratory (owner 2026-12-09,
via the PM): usable MIDI, not paper evidence. Spend comes only from the engineering share of the key ring.

### Limits

- Engineering share: 400 USD (`real_validation spend-total`, 14:20 EST: 0 spent). The 100 USD reserve and the
  research share are never used. No new approval is needed inside the 400.
- Hard stop: Sat 2026-12-12 23:59 EST (every key-ring dispatch is refused from then on).
- Build: a copy of the frozen MG-769 build (candidate d477a5040), never the gate worktree or an active slot.
- Order: only after the candidate gate passes, the three CIs are green, the freeze is made, and the PM gives its GO.
- Never `fullsong --dry-run` as a no-send probe; the only no-send probe is `--preflight yes`. Never through the
  operator's `op run` (900 s whole-entry bound).
- One key-ring run at a time per machine (`MidiGenesisRealKeyRingRun`, tried without waiting): a second run exits at
  once instead of queueing. Engineering and research paid runs therefore run one at a time, never both at once. The
  PM schedules the lane: research's registered entries go first, and engineering runs only between them, starting a
  song only when no research run holds the lock.

### Command

One song per run, `real_validation aisong` (MG-607: brief, plan, approval, the coordinator with the role tool loop,
final song) on the newest Opus, from the copied build:

    real_validation aisong --share engineering --cap <S+2.40> --timeout 600 --seed N --brief-id <genre>-<n> --brief "<brief text>"
        --out out/midi-for-ableton/<batch>/<id>_s<N> --keep-copy out/midi-for-ableton/<batch>/songs

- Before each batch: `--preflight yes` (no send: caps, hard stop, active key) and `--dry-run yes` (worst-case USD per
  run from the price table; nothing sent). A batch starts only when its worst case fits the share's remainder.
- `--keep-copy` writes every kept song (.mid and its plan .mgl) with index.csv (path, sha256, brief_id, arm,
  engine_seed, model_id, cost_usd, plan sha256) and re-verifies every sha256 (exit 4 on a mismatch).
- Per song, in the batch notes next to index.csv: the frozen build's sha (d477a5040, or the freeze commit), the
  sha256 of the copied real_validation binary (mg_qt_tests.exe, which hosts it), and the exact model id the API
  returned (`model_id_used`), never only "newest Opus".
- TEMP, TMP and every work folder for these runs lie outside every repository (C:/GIT/MidiGenesis-tmp and
  out/midi-for-ableton under it or a folder outside the checkout), as for the research runs.
- Outputs stay under out/ (gitignored). The sha256 index goes to MidiGenesis-out after the runs (OD-R8-2); only the
  paths and hashes are committed here.
- Briefs: original one-sentence texts for the five existing genre fixtures (tests/fixtures/mgl/genres): lofi hip-hop
  (F major, 74 BPM), pop (C major, 112), R&B (Eb major, 80), rock (E major, 120) and trap (C# minor, 140), all 4/4,
  each with a mood and a section shape (for example "a warm, unhurried lofi hip-hop song in F major at 74 BPM with a
  dusty drum loop, a soft Rhodes and a bass that follows the root"). Several seeds per brief. No artist or song names,
  no imitation, no copied material; the holdout is never read.
- Per-request bound: `--timeout 600` (the code's ceiling; the default is 300 s for a non-streamed request of up to
  8192 output tokens). A request that still times out is charged its worst case, recorded as failed and never resent.
- Budget: `--cap` is compared with the share's CUMULATIVE spend (verified 2026-12-09 with a no-send preflight on the
  candidate's binary: research at 59.32 USD spent is refused at `--cap 50` and ready at `--cap 99.32`). So a song's
  cap is `S + 2.40`, where S is the engineering share's spent USD read from `spend-total` right before that song (the
  Round 5 stop line of 2.40 USD per song, as an increment); a song whose worst case does not fit S + 2.40 is refused
  before sending. Its `--dry-run yes` runs with the same `--cap S + 2.40`, so the worst case is checked against the
  2.40 increment. A batch's limit is computed the same way: at most 50 USD of worst case above S read before the batch,
  checked with `--dry-run yes` before the batch starts.

### Steps

1. Pilot, 2 songs (two prompts, seed 1). Expected well under 3 USD in all (Round 5 measured 0.53-0.68 USD per Claude
   AI song). Record the real cost and wall time per song.
2. Size the batches from the pilot: songs = remaining share / (measured cost per song x 1.25 margin), limited by the
   time left in the lane before the hard stop. These are estimates until the pilot measures them.
3. Batches of about 20 songs, with a `spend-total` reading after each batch. Stop rule: stop at 95% of the share, at
   the hard stop, or after 3 failed songs in a row (failures are recorded, never resent: an uncertain request stays
   failed).
4. After the pilot (Thursday morning), report to the PM: the measured cost and wall time per song and how much of the
   400 can realistically be spent by the hard stop. The owner then decides about the rest (lapse or move to
   research).
5. After the runs: verify every index sha256, push the songs and the index to MidiGenesis-out, and record the totals
   (songs kept, failures, USD, hours) in a short result note here.

### Known risks

- Lane time, not money, is the likely limit: at about 5-15 min per song in one lane, 400 USD (several hundred songs)
  does not fit before Sat 23:59 if research also needs the lane. Unspent engineering money lapses when the keys expire,
  unless the owner moves it (an owner decision).
- Albums (owner 2026-12-07 "full songs and albums"; PM 2026-12-09): after the pilot, if the cost per song allows,
  at least one small album batch, a few connected songs with one album bible, through the existing `real_validation
  production` path (the MG-642 S0-S8 stages with an album bible). No new code. Its size goes in the Thursday-morning
  report.

## MidiGenesis final reconciliation report (MG-136)

Date: 2026-11-30. Scope: historical round 1, the 136-feature [archived AutoCreator](archive/autocreator-round1.md). Historical ledger snapshot: [6de8bf2](https://github.com/Coastrnaut/MidiGenesis/blob/6de8bf2f4e02b6348db4dfc4ac038e554c20a8cb/.autonomy/ledger.json) (`python -I scripts/ledger.py validate` passed at that snapshot). Per-feature tests and evidence:
[feature-evidence.md](../reports/feature-evidence.md).

### 1. Reconciliation of all 136 IDs

| State | Count | IDs |
|---|---|---|
| pass | 132 | MG-001–007, 009–101, 103–127, 129–134, 136 |
| blocked | 4 | MG-008, MG-102, MG-128, MG-135 |
| failed | 0 | — |
| missing | 0 | all 136 IDs are present, in order, with Spec Kit artifacts under `specs/` |

Ledger rules enforced by the validator:
- **Ordering:** a feature passes only after its predecessor passes, unless a divergence note records why it is independent. MG-103, MG-129 and MG-130–133 carry such notes.
- **Evidence:** every pass needs a native-Windows gate log whose SHA-256 matches its manifest.
- **Revision:** the source revision of every pass must be an ancestor of HEAD.

#### Blocked features (owner actions)

| ID | Why blocked | What unblocks it |
|---|---|---|
| MG-008 CI | Running the workflow requires pushing to GitHub; that is not authorised. `.github/workflows/windows-ci.yml` is committed but has never run | Authorise a push. Confirm the SHA pin for the install-qt action |
| MG-102 MusicXML | Well-formedness, structural checks and fixtures pass. Formal MusicXML 4.0 XSD validation needs the W3C XSD, which is not available offline | Approve obtaining the official XSD |
| MG-128 Hybrid composition | No LLM or neural model is approved or configured. The offline fallback is validated, and the studio LLM path is gated and tested against a local fake server | Approve one exact model, e.g. a Qwen3 instruct build in LM Studio on 127.0.0.1, and configure it as the local endpoint in the Models panel (the repository model manifest was removed on 2026-12-03). A real run then records model id, runtime and timings |
| MG-135 Release candidate | The ZIP builds and launches with Qt and the toolchain removed from PATH. Acceptance requires an install on a clean Windows machine, and tagging needs your authorisation. Distribution is on license hold | Run the ZIP on a clean Windows 11 VM, resolve the license-hold actions, authorise the `v0.1.0` tag |

### 2. Real versus mock or automated-only

Automated gates never count mocks as real model, DAW, device or listening results. These real-world checks
are recorded as separate sub-gates:

| Item | State | Note |
|---|---|---|
| MG-063 Qwen planning, MG-070–074 neural adapters, MG-075 native inference | blocked | No rights review was done; no weights or runtime are installed (no CUDA toolkit, PyTorch or ONNX Runtime). Adapters run only against the mock worker |
| MG-098 FluidSynth | blocked | Not installed or approved; no approved SoundFont. The original oscillator synth is used |
| MG-104 DAW import | blocked | No DAW installed. An independent Python SMF parser validates every bundle |
| MG-130 VisualCore/projectM | blocked | Neither is installed. A v1 interchange and a stdlib sample adapter are delivered |
| MG-093 blind listening | blocked | Requires human participants |
| MG-092, MG-127 listening reviews | pending | No human listening was done |
| MG-099 device audio | pending | The API-level smoke on the default output ("Remote Audio") consumed 142,404 bytes. Audibility was not confirmed by a person |
| MG-119 manual accessibility | pending | Automated QtTest smoke passes. No screen-reader or keyboard-only walkthrough by a person yet |
| MG-123 clean VM | pending | Only a clean-PATH launch on the dev host was done |
| MG-129 overnight campaign | pending | A real 8-job campaign (about 48 s) was interrupted and resumed with measured CPU and GPU. No overnight run was done |

### 3. Measured performance

Measured on an i9-14900K with 64 GB RAM and an RTX A6000 (unused by the engines), MSVC Release.
Details: [Performance and memory](../metrics-studies/studies.md#performance-and-memory).

**Reference song** (160 bars, about 5 min, 6,963 notes), 30 runs. These ran while other compiles were
in progress; p50 is representative.

| Stage | p50 |
|---|---|
| Compose | 7.4 ms |
| Analysis | 20.9 ms |
| WAV render | 1.55 s |
| Full bundle export | 1.69 s |
| MIDI re-read | 1.3 ms |

Peak working set: 272 MiB.

**Other measurements:**
- Compose alone with no concurrent load: p50 8.63 ms, p95 9.06 ms.
- Mock worker IPC round trip: p50 53.7 µs. This measures IPC only, not inference.
- Campaign (8 full-length jobs, population 32): 48.2 s wall and 47.5 s CPU. It used one core, about 3.1 % of the machine. GPU utilisation stayed at or below 14 %, whole-device, not caused by the engine.

### 4. Build, test and package status (MG-134 clean regression, HEAD of the run)

All 15 steps passed from an empty build tree. Evidence: `.autonomy/evidence/MG-134/20261130T050905Z/`.
1. Preflight.
2. Debug build and CTest: 55/55.
3. Release build and CTest: 55/55.
4. Qt-free core build and CTest: 27/27.
5. Install stage.
6. Clean-PATH launch of the installed CLI and studio.
7. CPack ZIP (`MidiGenesis-0.1.0-win64.zip`), extracted and launched.
8. Reproducible rebuild (`/Brepro`).
9. Ledger validation.

**SBOM** (`scripts/sbom.py`): 0 unresolved files in the package.

**Release hold:** remains until the license actions in
[review-register.md](../licenses-review/review-register.md) are resolved:
- the LGPL corresponding-source mechanism for Qt 6.11.1 and FFmpeg 7.1.3;
- confirmation of the VC++ redistribution terms.

### 5. Known limitations

- **Audio:** previews use an original oscillator synth (no samples or SoundFonts), so it is not production audio.
- **Engines:** all 118 strategies are algorithmic and run on the CPU. There is no neural generation until a model is approved.
- **MusicXML:** covers notes, meter, key, parts and ties. Unsupported expression is listed in `quality_report.json`.
- **Studio:** the studio is functional (timeline, piano roll, chords, tracks, transport, variations, library, extensions, local-LLM gating). A first-time-user usability review has not been done.
- **Testing order:** for GUI-only features MG-107–109, 114–119 and 122, the tests were written after the widgets. The ledger records this as a test-first divergence.
- **Wiring gaps, now fixed:** the MG-126 documentation review found studio wiring gaps (recovery prompt, variations, library, export request, LLM path, extensions UI). They were fixed and re-gated in MG-134.
- **Platforms:** Windows x64 MSVC is the only built and tested platform. See [Portability audit](../../reference/architecture/decisions.md#portability-audit-mg-132).

### 6. Owner actions (consolidated)

1. **Models:** approve one model license and configure a loopback endpoint (unblocks MG-128 and MG-063). For MG-070–075, do rights reviews, then approve a runtime and specific downloads.
2. **CI:** authorise a push so CI can run (MG-008).
3. **MusicXML:** approve obtaining the MusicXML 4.0 XSD (MG-102).
4. **Clean install:** run the ZIP on a clean Windows 11 VM (MG-123, MG-135).
5. **License hold:** decide the LGPL source-offer mechanism and confirm the VC++ redistribution terms.
6. **Human checks:** listening review (MG-092, MG-127), blind listening (MG-093), screen-reader walkthrough (MG-119), DAW imports (MG-104), and audibility on a local speaker (MG-099).
7. **Optional installs:** install and approve FluidSynth plus a SoundFont (MG-098), and VisualCore/projectM (MG-130).
8. **Release:** after 1–5, authorise tagging `v0.1.0` (MG-135). No tag has been created and nothing has been published.

### 7. Exact next step

Start the local LLM server in LM Studio on `127.0.0.1:1234` and provide the exact model id, quantisation,
license and approval. Then configure it as the local LLM endpoint in the Models panel (the repository model
manifest was removed on 2026-12-03; the endpoint is gated by loopback validation, network mode and consent) and run
`ctest --preset windows-msvc-release` plus a studio "Plan with local LLM" composition. Record MG-128
with the model identity and timings.


> This report is historical round-1 evidence. The active round-2 plan and appended pending ledger are described in [round2-migration.md](migrations.md#round-2-scope-migration); this report does not claim any round-2 implementation or current release readiness.

## Final reconciliation: scope and procedure (MG-301, MG-580)

Status 2026-12-07: `scripts/final_reconcile.py` was retired with its tests by MG-867 (owner decision 2026-12-04;
last verdicts in [retired-checks.md](round6/retired-checks.md)). This page and the committed
[final-reconciliation.md](../release/final-reconciliation.md) are kept as the MG-301/MG-580 record; the commands below no longer
run.

`scripts/final_reconcile.py` writes [final-reconciliation.md](../release/final-reconciliation.md) and `.json`. This page explains
how its scope is chosen and what the lead runs at the end of a round. The tool reads; it never edits the ledger,
contacts a network service, tags or publishes.

### Scope

- **Extended scope (MG-580).** When `.autonomy/ledger.json` has a `round3` block with integer `baseline_count` and
  `new_count` (written at Round 3 activation: 301 + 280), every ID MG-001..MG-581 is reconciled. Round 3 IDs
  (MG-302..MG-581) must be defined exactly once in `autocreator.md` (feature heading and index row) and nowhere in the
  archives, and follow the Round 2 rules (one `specs/NNN-mg-NNN-*` directory unless still pending; pass evidence with a
  source revision in the current history).
- **MG-301 scope.** Without that block the tool behaves exactly as for MG-301 (MG-001..MG-301; later records out of
  scope). The MG-301 negative suite (`governance.final_reconcile_negative`) checks this, unchanged.

### Rules

R1 plan definitions and index rows; R2 ledger presence, order and names; R3 spec directories; R4 pass evidence (checks,
native Windows check, exit 0, logs and digests, source revision); R5 real-validation evidence present with digest; R6
not-applicable reasons and blocked notes; R7 mock evidence labelled real; R8 blockers, release hold, MG-135, tags; R9
commit messages (no attribution, no forbidden wording); R10 next actions. Extended scope adds:

- R11: `docs/lab/engineering/reports/feature-evidence.md` exists and lists every ID. A stale index (its generator's `--check` fails) is a
  next action, not an error.
- R12: the MG-571 release readiness gate runs without integrity errors. Its verdict (go, pending, no-go per area) and
  the release decision (HOLD) are reported; a no-go area does not change the reconciliation result.

Also reported: per-round state counts and distinct source revisions, the owner review freshness, every pending
real-validation sub-gate as an owner action with its note (never as passed), blocked items with blockers.

### Result

`complete` only when every in-scope feature is pass or an owner hold (MG-010 withdrawn, MG-135 release candidate) and
there is no integrity error; `incomplete` while any feature is pending; `fail` on any integrity error. While Round 3
features are still waiting for their gate the expected live result is **incomplete**. A complete result is not a
listening verdict and not a release: the release stays on HOLD (owner decision OD-4).

### Lead procedure at the end of the round

1. Gate and record the last features on clean main (`python scripts/ledger.py record ...`).
2. `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
3. `build/windows-msvc/Release/mg_repo_check.exe release-readiness write` (MG-857; was `scripts/release_readiness.py write`).
4. `python -I scripts/final_reconcile.py verify --require-complete` (or `verify`, accepting "incomplete" with the
   listed reasons), then `python -I scripts/final_reconcile.py write`.
5. Commit the reports, then `python -I scripts/final_reconcile.py check` and `mg_repo_check release-readiness check`.

Until step 4 the committed report is the MG-301 one and `check` reports it as stale; `governance.final_reconcile`
(verify) keeps passing with "incomplete".

## Native inference strategy (MG-075)

Status: **evaluation only — no inference backend integrated.** The core stays native MSVC and model-free.

### Measured on the reference host (evidence: `.autonomy/evidence/MG-075/`)
| Item | Value | Kind |
|---|---|---|
| GPU | NVIDIA RTX A6000, 49 140 MiB, compute capability 8.6, driver 596.72 | real hardware (`nvidia-smi`) |
| CUDA toolkit | not installed | probe |
| Python onnxruntime / torch | not installed | probe |
| ONNX Runtime DLL | `C:\Windows\System32\onnxruntime.dll` present (OS component, not evaluated or linked) | probe |
| Algorithmic composition, 160-bar reference song | p50 8.63 ms, p95 9.06 ms (n=10, Release, 1 thread, ~6 981 notes) | real CPU measurement |
| Worker protocol round trip | p50 53.7 µs, p95 65.4 µs (n=200, Release) | **mock worker — IPC overhead only** |

No model-inference latency or throughput is reported because no approved model or backend is installed.

### Options
1. **Isolated worker process (chosen architecture, MG-068).** Any runtime (ONNX Runtime, a Python
   sidecar, a vendor SDK) runs out of process behind the JSON-lines protocol. GUI/core remain native MSVC;
   crashes and leaks are contained; licenses stay separable.
2. **In-process ONNX Runtime (C++ API).** Lowest latency, but adds a large binary dependency and couples
   process stability to the model runtime. Would live only in `mg_qtsupport`/a plugin, never `mg_core`.
3. **Python sidecar (PyTorch/Transformers).** Fastest path to research models; heavy install; must remain
   optional and approved per AutoCreator §2–3.

### Decision
Keep option 1. Before any real backend work the owner must (a) approve a specific model in
`models/manifests/`, (b) approve installing its runtime, and (c) approve
downloading weights. Then benchmark installed backend vs CPU fallback with `bench_tool` and record real
evidence separately from mocks.

## Chore: batch ledger edits (`allocate --from-tsv`, `amend-acceptance`, `note`)

Lead tooling chore of 2026-12-12, branch `chore/mg-ledger-batch-amend`. It has no MG id: it changes only the ledger
tool and its tests, so this note stands in for a `specs/` folder.

### Why

The owner's full review needs about 1,700 ledger edits. Each `mg_ledger allocate --apply` or `set` call loads the
whole ledger (about 6 MB), checks it twice and writes it again. Run one by one, the edits take 3 to 4 hours.

### What

- `mg_ledger allocate --from-tsv FILE [--apply]` reads one entry per row (tab-separated: key, name,
  slug, deps, scope, acceptance, note, and an optional phase that defaults to `Backlog`). It loads the ledger once,
  gives every row its id, checks every row and writes once. It prints `key<TAB>id` for each row.
- `mg_ledger amend-acceptance --from-tsv FILE [--apply]` reads rows of mg_id, mode (`add` or `replace`), ac_text and
  note. `add` appends ` | ac_text` to the record's acceptance and `replace` sets it. The note is added to the
  record's notes.
- `mg_ledger note --from-tsv FILE [--apply]` reads rows of id and note. Each row does what `mg_ledger set ID <its
  current state> --note NOTE` does today: it appends the note, fills `started_utc` from the bind when it is empty and
  sets `updated_utc`. Passed ids are allowed. The state and every other field stay as they are.
- `mg_ledger respec --from-tsv FILE [--apply]` (added 2026-12-27) reads rows of id, new spec_path and note. It corrects
  the `spec_path` of a feature whose record names a folder that never existed; `validate` refuses the pass of such a
  feature. The note is added to the record's notes, with the old and the new path after it.
- Without `--apply`, all four commands are dry runs and write nothing.

### Rules

- **Same result as single calls.** A batch writes exactly what the same rows given one at a time to `allocate
  --apply` would write: the same ids in order, the same `ledger.json` and `docs/lab/engineering/backlog/plan.md`,
  and no other file. Since MG-3434 (one consolidated backlog) allocate raises the ledger's `backlog` count and writes
  no round manifest; `--manifest` is a usage error. A row may name an id given to an earlier row as a
  dependency. The single command shares the same check and plan-text code and behaves as before.
- **UTF-8 only.** A file with a line that is not valid UTF-8 (for example one saved as Windows-1252) is refused with
  the line number, and nothing is written.
- **Two runs at once.** Every command that writes the ledger takes one lock per ledger before it loads, so a second run
  waits (up to 10 minutes) and then works on the new ledger. The system frees the lock when a run ends, also after a
  crash. If the system cannot create the lock at all, the run says so at once. Just before every attempt to put a new
  file in place, the plan or the ledger is checked again. If another program changed it, the run refuses and leaves that
  text alone.
- **After a crash.** The ledger and the plan are always the old or the new file, never a part. If a run ended between
  the plan and the ledger, or a merge dropped the new records, `validate` and `allocate` report "plan ids without a
  ledger record" with the ids. They first wait for a run that is still writing and read both files again. To repair it,
  run `validate` again. If the message stays, look for a commit that has the records and restore them from it. Delete
  the entries from the plan file, and allocate them again, only when no commit has the records.
- **A fixed time is announced.** `MG_LEDGER_NOW` is for tests. A run that uses it prints a warning on stderr.
- **Dry runs check the same things.** Each dry run calls the validator, so it refuses what `--apply` would refuse.
- **All or nothing.** Any bad row (wrong field count, bad slug, unknown dependency, unknown id, bad mode, empty note,
  or a new validator problem) refuses the whole batch, and nothing is written.
- **Passed features stay closed.** `amend-acceptance` refuses a passed id and any id recorded on a gate (evidence or
  source_revision set), because a change to a passed feature is a new id (cycle-time rule 8). It never changes the
  state. It changes only the record's `acceptance` and `notes`. Allocated plan entries are never edited, so the record's notes say where an acceptance text came from.
- **A new spec_path names a complete folder.** `respec` refuses an unknown id, an id named twice, a passed or archived
  feature and an empty note. The path must be `specs/<name>`, relative to the repository, without `..` or a backslash,
  and `<name>` must start with the number of the id and a hyphen. The folder must exist (upper and lower case count) and
  hold `spec.md`, `plan.md`, `tasks.md` and `checklists/requirements.md`. No other feature may have the path, and it must
  differ from the old one. Only `spec_path` and `notes` change in the record.

### Tests

CTest `governance.ledger_batch` (`tests/ledger_cpp/planning/batch.cmake`) runs on copies of this checkout's
ledger and plan:

- Five rows given to one batch give the same files, byte for byte, as five single allocates, raise the backlog count
  by five and leave the round block and every round manifest (4, 5, 6 and 8) unchanged. The rows include
  a phase change and a dependency on an earlier row.
- The dry run, a batch with one bad row and a usage error write nothing.
- Three rows given to `note` (a passed id twice and an open id) give a ledger byte for byte equal to three single
  `set ID <state> --note` calls. The passed id keeps its state. An unknown id refuses the batch with nothing written.
- `amend-acceptance` refuses a passed id, a gate-recorded id and an unknown id. One bad row leaves the good rows
  unwritten. A good batch changes only `acceptance` and `notes`.
- `respec` runs on a small repository in the test's scratch folder. Each rule has one refused case that writes nothing.
  A good batch changes only the paths and notes of its rows, and `validate` then accepts a pass it refused before.
- A 500-row allocate and a 500-row amend are timed and the times are written to `timing.log` in the test's scratch
  folder. The target is under 30 s each; the test logs the times and does not fail on them.

CTest `governance.ledger_crash_safety` (`tests/ledger_cpp/planning/crash.cmake`) starts three writers at once, plants a
failed save and crashes, and tries the repair. On Windows it also holds the ledger and the plan open in another program,
which changes them while the write is being tried again; that change must stay. The switches that plant them (`MG_LEDGER_TEST_FAULT`,
`MG_LEDGER_TEST_RACE_FROM`, `MG_PLAN_TEST_RACE_FROM`) are refused unless the file's folder holds a file named
`mg_ledger_test_copy`, so they cannot touch the real ledger or plan.

The test uses copies of the live ledger rather than a small fixture, because allocation needs the real Round 8 plan
and append declaration. The existing `governance.r8_ledger_backlog` test does the same.

## Retired checks (MG-869, R6-293)

MG-869 (reduced scope, lead split of 2026-12-05) deletes `scripts/run-gates.ps1`, whose successor is the portable gate
runner `cmake/gate.cmake` (`cmake --workflow --preset gate`, MG-841). The harness that tested the PowerShell runner's
gate worktree mode is retired with it, not ported: the CMake runner's worktree mode is covered by
`governance.r6_gate_workflow_manifest_equal` and `governance.r6_gate_workflow_resume` (MG-841).

The retired CTest registration was run once with its registered command (`ctest --preset windows-msvc-release -R
^governance\.run_gates_worktree$ -V`) on the feature's base (main 177d0c630, before any deletion). The output is stored
under `.autonomy/evidence/MG-869/retired/` (home paths redacted to `%USERPROFILE%`); the sha256 is that of its LF text.
Script blob is `git rev-parse <commit>:<script>`; the harness blob is
`e4407bad2404658f579fe7a4a99e2a1fd06dae75` (`tests/scripts/test_run_gates_worktree.py`). This page is separate from
`retired-checks.md`, whose check (`governance.r6_retired_checks_recorded`) is pinned to the 17 names MG-867 retired.

| CTest name | script | verdict | exit | output sha256 | output | commit | script blob |
|---|---|---|---|---|---|---|---|
| governance.run_gates_worktree | scripts/run-gates.ps1 | pass | 0 | 79a14ffae39709210544c26080872a1dfff2f4f807c5030ae6e8bdb6a76f8bcc | .autonomy/evidence/MG-869/retired/governance.run_gates_worktree.log | 177d0c630b04744ca92d2a82ed3e09308ef84b4a | b07e2e0abcb2ebf371b7ed8e2d7c5d26f0dc20f4 |

## E32 (MG-792, R6-105): pre-build divergence note

Folder: `tests/r6/e32/`

How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the E32 research test runs on a
simulated studio command line only.

`research.r6_e32` drives `scripts/experiments/e32/analysis.py` on a simulated studio CLI only. The run of record has
not happened and waits for:

- MG-768 (`studio auto album`) and MG-769 (evidence build freeze);
- the studio route items the analysis checks before any call (missing on main 2026-12-06; see
  specs/792-mg-792-e32-near-duplicate-guard-calibration-and-album-d/plan.md, Studio route):
  `lab plant` with the copy types `exact` and `section_transplant` (and the transform enum in its catalog),
  `album add-track --song` (a planted composition as an album track), `auto album --guard off|on`;
  chore C57 (2026-12-08) adds these three routes: `lab plant` lists `transform` as an enum and plants `exact` and
  `section_transplant` (src/analysis/transform_suite_copies.cpp), `album add-track --song FILE` takes the .mgproj that
  `lab plant --out` writes (an MGL `--song` is compiled at the lab default seed 20261203), and `auto album --guard
  off|on` switches the MG-746 guard in the album loop (absent = on, as before);
- the frozen fixtures `tests/fixtures/r6/album-reuse/pairs.json` (intended-reuse and unrelated pairs per fold) and
  `tests/fixtures/r6/album-briefs/*.json` (E31 arm-A album briefs).

Until then a run ends `not_run: route_missing: ...` with every missing item named (spec FR-002), never a partial result.
