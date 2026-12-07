# Round 7 design inventory: moving experiment logic from Python to C++ and the CLI

Engineering design note, docs only. It creates no MG ids and changes no Round 6 registration, pre-run note, runner or
result. Proposals stay backlog until the owner starts Round 7.

- Owner direction (2026-12-06, PM session): "the python experiments are too complex to follow, add more c++ code to
  simplify the python scripting, the experiments should be easy to understand from the python scripts, if that means
  adding more cli then do it".
- Timing: superseded on 2026-12-06 late evening EST by the owner direction relayed by the PM, "change of plans, i want
  to execute all of round 7 before running the freeze and experiments", and CLAUDE.md e912ef9cf. Round 7 now runs
  **before the MG-769 freeze**; the firm plan is [round7-plan.md](round7-plan.md) (MG-898..MG-993). (Research review R1,
  docs/lab/round7/inventory-review.md.)
- Research input: [docs/lab/round7/python-simplification-input.md](../../../round7/python-simplification-input.md)
  (hardest scripts ranked, candidate CLI homes, a 50-120 line target per experiment script, and the reproduction
  condition). Track C is now the pre-freeze equivalence proof (reproduction-plan.md) and its per-entry acceptance list
  is docs/lab/paper/v2/equivalence-checklist.md (both research-owned; read only here; review R2).
- Measured on main at c9de1e5fb (2026-12-06) with `wc -l`.

Contents: 1 inventory, 2 classification, 3 proposed CLI surface, 4 worked examples, 5 migration and acceptance plan,
6 open questions.

---

## 1. Inventory of scripts/experiments/

Python total: **28,441 lines** in 52 files (10 shared modules, 41 experiment analyses, 1 reference test) at c9de1e5fb; main now
also has e32 (364 lines), so 42 analyses (review R3). JSON data
files (registries, frozen cases, attribute sidecars; 13,726 lines) are inputs, not code, and are out of scope except
where a generator of them moves.

### 1.1 Shared modules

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

### 1.2 Experiment analyses (42 folders; 11,152 lines measured at c9de1e5fb, plus e32 and the e48 correction)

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

## 2. Classification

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

## 3. Proposed CLI surface

### 3.1 Placement rules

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

### 3.2 Studio commands (mg_core, both hosts)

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

### 3.3 mg_evidence commands (tools/evidence, links mg_core, no Qt, no network)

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

## 4. Worked examples

### 4.1 E35 schema fuzz census: already simple (153 lines, unchanged shape)

Today: `analyze` â†’ `ctx.studio(toolsafety audit)` â†’ `ctx.studio(toolsafety fuzz --tools all --per-tool 200)` â†’
per-class counts â†’ `stats.wilson` â†’ write three JSON files â†’ outcome. The C++ does the fuzzing and the oracle. This is
the target shape: one CLI call per arm, counts, one registered statistic. It needs no change beyond using the shared
`write` helper.

### 4.2 E02 plan ablation suite: input-heavy (616 lines â†’ about 90)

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

### 4.3 E43 known-groups and graded sensitivity: statistics-heavy (368 lines â†’ about 70)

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

## 5. Migration and acceptance plan

### 5.1 Acceptance rule (per migrated experiment)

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

### 5.2 Feature groups (about 5 features each, 4-6 h; CLAUDE.md feature-group rule)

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

### 5.3 Risks

| Risk | Why | Mitigation |
|---|---|---|
| Float determinism, Python vs C++ | Python `math.erfc/exp/lgamma/log` call the CRT, and so does MSVC, but not always with the same last bit. `sum` order, `sorted` stability on ties, and Python's correctly rounded `float.__repr__` vs C++ formatting can all change bytes. `stats.py` already sums left to right "as std::accumulate". | Use `core/portable_math.h` for log/sin/cos and add portable exp, erfc and lgamma there. Keep the summation order of the Python reference. Print floats with shortest round-trip (`std::to_chars`) to match `repr`. Declare per-field tolerances only where the order must change, before the re-run. |
| Bootstrap RNG | Most resampling uses `RandomStream` (xoshiro256**), already shared with core. But the power simulation, the permutation test and the multiverse sample (>512 specifications) use Python `random.Random` (Mersenne Twister + `_randbelow` rejection). | Reproduce MT19937 and `_randbelow` exactly in C++ (`std::mt19937` matches the generator, but `getrandbits`/`_randbelow` and `random()` need exact ports), or keep those three paths in Python (option B). Simulations take 10,000 replications, so a 1-ulp difference changes nothing statistically but breaks byte identity. |
| Validated-method registry (MG-714/MG-721) | `validated_methods.json` binds each method id to a `stats.py` function checked against reference files. A C++ port would be a new implementation of a validated method. | Under option A, re-validate every id against the same `tests/r6/stats/reference/*.json` (tolerance 1e-6 closed form, 0.01 resampled), plus a parity test C++ vs Python on every reference case. Record the binding change in `validated_methods.json` with a deviation entry. Never bind a validated id to an unvalidated function during the transition. |
| Frozen-hash governance | `frozen.json` holds entry and analysis hashes. `multiplicity_registry.json`'s sha256 sits in `frozen.json`. `run_experiment.py` refuses a changed analysis (`check_analysis`). The theory, critique and paraphrase fixtures are pinned by group hashes. | A migrated analysis is a new analysis file. It gets a **deviation entry** `{date, reason, old, new}` added in the amendment window, and it never edits the Round 6 record. Generated fixtures must regenerate **byte-identically** from C++ (`studio theory fixtures check` compares with the committed manifest). A different byte is a defect, not a new version. |
| Independence of oracles | `theory_reference/` and `tests/r6/stats/stats_reference.py` exist so that the product does not check itself. | They are not migrated (class b). If stats.py is ported (option A), the Python stats becomes a second implementation and can serve as the parity oracle until removal. |
| Scope creep into Round 6 | Product commands added before the runs of record would change the evidence build's inputs. | Nothing merges before the runs of record (owner timing). Round 7 ids only. |

---

## 6. Open questions

### For the owner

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

### For research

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
