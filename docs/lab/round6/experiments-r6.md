# Round 6 experiment preregistration (RP-162)

Research proposal. Engineering runs each entry as the Round 6 feature named in it; the research lead alone changes the paper. Rendered from `docs/lab/round6/tools/r6_experiments.py` by `build_proposal.py`.

## Conventions (binding for every entry)

- Freeze rule: each entry is frozen by its entry sha256 = sha256 of the UTF-8 text from the entry's `## Exx` line up to, not including, the next line starting with `## `, with trailing newlines removed. The registered hash is the one in the Index below (and in the feature's prompt); the R6-002 runner recomputes it and refuses a run whose entry hash differs; every later change is a logged deviation in `deviations.md` of the entry's result directory, reported with the result.
- Paths in frozen entries (RP-182, 2026-12-05): entries keep the `scripts/r6/...` paths they were frozen with; main 4a585afd5 moved that folder to the flat `scripts/experiments/` layout, and `docs/lab/round6/experiments-path-map.md` gives the current file for every old path (for example `scripts/r6/corpus/loader.py` is `scripts/experiments/corpus.py`). A rename is not a deviation and is never refrozen.
- Evidence weight (lead decision D2, review 3): `contrast` (a registered inferential comparison between arms, or against a registered null or baseline, on sampled units, with exactly one directional p for the primary; with a claim family it may move the claim reasons listed in its `moves` field, without a family it moves nothing); `census` (descriptive counts and proportions over a frozen set; no interval, no p, never moves a claim reason); `check` (pass or fail of an invariant against a threshold frozen before the run (a verification census); reported as a check, never moves a claim reason); `by_construction` (the result follows from how the instrument or the input is built (for example a planted transform it is designed to find); reported as a check, never moves a claim reason); `reanalysis` (re-analysis of units already analysed before Round 6 (for example X8's 183 recorded plans and the 30 tuning prompts); descriptive, no family, never moves a claim reason). A claim reason counts as newly backed in the Paper v2 evidence pack only through a `contrast` entry with a claim family that lists the reason in its `moves` field and whose support predicate holds on the Holm-adjusted p; census, check, by_construction and reanalysis entries are reported as descriptions or checks and never move a claim.
- Statistics contract (machine-readable, review 3 F4): every entry states `Methods (R6-127 ids)` (the method ids of the R6-127 validated list it uses), `Fallback method` (a validated method id or `descriptive`, used only as a logged deviation when the runner refuses the first method), `Claim family (Holm)` (a claim reason such as C13-R3, never a whole claim), `Claim reasons it may move` and `Support predicate` (one line on the primary, for example `holm_p < 0.05 and effect > 0`). An entry with an inferential primary (weight contrast and a registered test) needs all five; an entry without an inferential p has no family; a contrast entry without a family and every census, check, by_construction or reanalysis entry moves nothing. The family is one of the entry's moves.
- Alpha 0.05; primaries one-sided in the registered direction; secondaries two-sided unless stated. Power and MDE statements refer to the one-sided primary test. One primary metric and one p per primary; secondaries are Holm-corrected within the entry. Each result file records the raw p of its primary only (and the raw outcome of the support predicate evaluated on it). Holm across a claim family is computed once, in the evidence pack (R6-090), over the preregistered members of the family: Holm's m is the preregistered number of members: a member that ended not_run or not_estimable counts with p = 1 and is named. Any round-level statement (the frozen round-level threshold: at least six reasons newly backed (RP-175 expects about 6-8 non-trivial primaries to pass)) uses Holm across all registered primaries (m = the number of registered primaries with a claim family); the per-reason families stay as they are. No recorded result is ever re-evaluated or edited, and the pack reports the adjusted decision beside the raw p.
- Claim-table rules (the support thresholds and how a reason aggregates the outcomes of several entries) are frozen in the R6-002 runner's frozen file before any registered run; R6-002 precedes every experiment feature.
- Sampled proportions: Wilson 95% intervals. Medians and differences: percentile bootstrap, 10,000 resamples, seed 20261203. Units are fixed before the run and resampled as clusters where items share a song or brief.
- Deterministic censuses and checks of frozen sets report counts and proportions without intervals (a census is not a sample); a check states its invariant and frozen threshold (a check on sampled planted cases may set its threshold on an interval bound); census, check, by_construction and reanalysis entries have no family and no p.
- Exit codes: the R6-061 table only (no new codes; verdicts go in result.outcome).
- Metrics are diagnostics, not quality judgements. No listening judgements, no human participants, no fabricated listening. Independent fixtures only; no copied music; no artist imitation.
- Every result states the outcome, the estimate (with interval where the entry samples), the raw p where the primary is inferential and the minimum detectable effect at the achieved n; null and contrary results are reported like supporting ones.
- LLM evidence: a deterministic mock arm checks the pipeline only and is never reported as a model result. Model evidence comes only from recorded data read through the recorded-plan corpus loader (R6-220: the MG-286 cells, plans and reports and the MG-642 stages) or stored responses, at 0 USD with zero outbound connections; it covers the recorded model versions, prompts and dates only and is labelled with them; a cell without a recording is missing, never synthesised. Units X8 already analysed are `reanalysis`. Pair arms within provider; report intention-to-treat (all cells, failures scored as failures) and per-protocol (accepted only) separately. A paid or live-local arm is an optional extension (not part of pass; needs a new owner cap). No silent provider fallback; no automatic resend of uncertain requests.
- Outcomes: `support`, `null` (the analysis ran on data and found no effect at the stated MDE), `contrary`, `not_estimable` (the data the primary needs do not exist, for example no recording for an arm or a declared data gate not met; reported with the reason and the coverage table, never as null or 'not distinguished') or `not_run` (the R6-002 runner refused the analysis, for example `not_run: method_not_validated` or `not_run: wrong_build`). support, null, contrary and not_estimable complete the feature; not_run is a blocker naming what is missing.
- Validated methods first: every entry that lists methods or has an inferential primary runs after the statistics library validation (R6-127) has validated its methods; build_proposal.py makes R6-127 a predecessor of each such entry's feature, and the R6-002 runner refuses a method R6-127 has not validated.
- Units: n counts distinct cases (briefs, songs, prompts, cells); repeats of a deterministic run are a determinism check reported separately, never extra trials.
- Two phases, one evidence build (review 3 F1, review 4): every pre-freeze feature that changes a build merges first (the generated predecessor list of R6-230, together with the desktop operator client features); then R6-230 builds once from a detached worktree at the freeze commit into `{main}/out/r6-evidence/<commit>/{release,core-release,fp-fast-probe}` and records docs/lab/engineering/rounds/round6/evidence-build.json (per named configuration: preset, extra flags, compiler full version and flags, engine version; fixture-set hash; parser inputs: two prompt-parser branches are explicit pre-freeze inputs: fix/r5-prompt-key-parser (commit 4effd7d0: 30/30 tuning prompts parse a key instead of 18/30, a bare tonic is major unless m or min follows, an unstated key prints the notice 'key not stated; using <key> (default of preset X)'; the MG-286 benchmark stays pinned to PromptKeyGrammar::Round1) is merged into main before the freeze by R6-246, and fix/r5-prompt-tempo-parser (tempo parsing with an announced default) is either merged into main or excluded; evidence-build.json records `prompt_key_parser_fix: merged` with its merge commit and `prompt_tempo_parser_fix: merged` or `excluded` with the commit checked (copied from docs/lab/engineering/rounds/round6/parser-inputs.json of R6-246), and the freeze refuses while either branch is neither merged nor excluded; binary sha256 informational only). Every experiment feature depends on R6-230 and makes its registered run, the run of record, only on those binaries (runner option `--bin-root`, each configuration tree checked through its `midigenesis --version --json`), from a clean committed tree after merging main; the runner refuses any other build (`not_run: wrong_build`); evidence binaries built in a slot are forbidden. Each entry declares the configuration of each arm (`Build configuration per arm`). Mock and dry runs before the freeze are allowed and are never of record. The evidence pack (R6-090) reuses a result when its manifest matches on the reuse key (entry sha256, evidence source commit, preset, compiler full version, seeds, fixture-set hash, the commit of the driving tree, the sha256 of scripts/experiments/** and the runner version (never on binary sha256: MSVC binaries embed paths and link timestamps)) and otherwise re-runs the entry on the evidence build; any difference is a finding. E26 reruns every registered entry on that build after all other experiment features.
- Approvals: no entry waits for a person; every decision a product step would ask for (accepting a plan value, a flagged merge, an order profile) is an explicit flag or field named in the entry and recorded in the manifest.
- Studio CLI: every run goes through the R6-002 runner, which calls only the studio CLI (R6-061) with JSON in and out and stable exit codes, so a Claude Code session can script every entry end to end.
- Offline default: zero outbound connections in offline entries; mg_core stays Qt-free.

## Index

| Entry | Title | Weight | Family | Moves | Features | Cost | Entry sha256 |
|---|---|---|---|---|---|---|---|
| [E01](#e01) | X1b local determinism census and /fp ablation | check | - | - | R6-022 | offline | `206e81e7d4cad3c4402fff8c6dfc4d6e92a607a6c1cac594f8ce65ee77ceedba` |
| [E02](#e02) | Plan ablation suite: brief-level adherence and off-target effects (agent-written and recorded LLM plans) | contrast | C02-R1 | C02-R1 | R6-053 | offline | `92c294e4a4a315a945af0263a934d880081d0be526d8a8aaef236d8f3061bb28` |
| [E03](#e03) | X3b compiled-song parameter adherence | contrast | C16-R1 | C16-R1 | R6-054 | offline | `af5c7f5c92d806ceb0d8f7f033147dfd9f18c5c483f91d9f88ad538deec1a14b` |
| [E04](#e04) | Within-song detector calibration against planted labels | contrast | C15-R2 | C15-R2 | R6-020 | offline | `3fb19d7d05c2368910b839c700b7c6219e3db636d5f58e5d13735352bae992bf` |
| [E05](#e05) | Validator error rates | contrast | C05-R2 | C05-R2 | R6-021 | offline | `3f5b21d23a2753400a729cef5b13a080b3b16cfa0539f7111d9c97166df6a635` |
| [E06](#e06) | X4b edit contracts under several principals | contrast | C07-R3 | C07-R3 | R6-031 | offline | `9b8c123b92e36b4a12467b3ec386331d75d9d3d803c5b22bcdc99189f4eee6dd` |
| [E07](#e07) | X5b MIDI export roundtrip | check | - | - | R6-028 | offline | `79f8a9bcdb244cf50994b76673fa46ff25a92b0ec714c857e210e5d329d54c2c` |
| [E08](#e08) | X8 kill-and-recover over real histories | contrast | C09-R1 | C09-R1 | R6-026 | offline | `814c6f180149bd2c8a03ac08ab9554a6b046739c16edf0fb2b44075173520fa5` |
| [E09](#e09) | Seed variance of metrics and composite | check | - | - | R6-050 | offline | `d570c5044c8182fb4dee4d935a769d1d780f9537d475fa36eda2a5743a07aa82` |
| [E10](#e10) | Composite exploitation probe | contrast | C13-R3 | C13-R3 | R6-051 | offline | `9baaa7dc11fe9128dccc7cab460d31f33987b1b8b1e8f2d56f7e0b8b6e7169c0` |
| [E11](#e11) | X7b selection comparison and missingness audit | census | - | - | R6-052 | offline | `ca4a2b6a352d64786d34e374a5a828f469bc14db79b690309072245927b86fb1` |
| [E13](#e13) | Telemetry and stored-attempt mining | census | - | - | R6-046 | offline | `bf89e44d966dcafaa32fd6660456628da0fd5e62c173f64f791d7c962201a429` |
| [E14](#e14) | RQ12 mocked provider fault grid | check | - | - | R6-033 | offline | `9ad7d14224284cc3c17d9e2eb6251ba1e38dd8ecafd96193ecb145697ee3f7f8` |
| [E15](#e15) | Canary egress test | check | - | - | R6-048 | offline | `0826680d652a8129d1eb414de362ee265be6210cb0644a491280d7d746e8feb2` |
| [E17](#e17) | Seam baseline | contrast | C17-R3 | C17-R3 | R6-055 | offline | `56d70b3f8b4687b705cd7b378c022fe98610fafa09795a990c6000eee2326795` |
| [E26](#e26) | End-to-end autonomous rerun reproducibility | check | - | - | R6-087 | offline | `9e9e56eb0d65f73c322eda77ef2df08c8e96ea84e948507c00f06af0b8b68ea3` |
| [E29](#e29) | Autonomous loop vs one-shot best-of-N at matched compute (with repair-vs-resample and stop-rule secondaries) | contrast | C06-R1 | C06-R1 | R6-097 | offline | `3a60bc9f0ae8c756741c2d6dc92eb3fe2f0980c4d759dfbdcbbeea6c19980893` |
| [E31](#e31) | Album coherence: album loop vs shared bible vs independent songs | contrast | C18-R2 | C18-R2 | R6-104 | offline | `ceabaae62953378e1e32555bdf5544555000259620484253369319365bf52d03` |
| [E32](#e32) | Near-duplicate guard calibration and album duplicate rate | contrast | C18-R4 | C18-R4 | R6-105 | offline | `f6124d8e94f0c3a6060eba1d1850085d1fdfbb2033e629604cbca6957b239119` |
| [E34](#e34) | Injection containment against a worst-case scripted model | by_construction | - | - | R6-118 | offline | `3d5fa4a964e726a65af9a1acce13aec310aa400ee0fb2c4e73320592e95636af` |
| [E35](#e35) | Schema fuzz rejection census on both tool paths | by_construction | - | - | R6-119 | offline | `225a94499683dca92aae9d8d1c2e09d3b096a2212c4a0496570b903d09aa6d54` |
| [E36](#e36) | Tool-safety enforcement census (propose-only, subsets, limits) | by_construction | - | - | R6-120 | offline | `bc36c00feb614cf4114cff28d21cc1b3f01e3a9fcd77b88b7b60cacfc9a61e8a` |
| [E39](#e39) | Specification curve over the final confirmatory primaries | census | - | - | R6-128 | offline | `f0dd08789f28f9350955dab5a405007ccb6503eadbed53e0bbffad6fbb1b38be` |
| [E41](#e41) | Metamorphic census of metrics, engines and analyzers | check | - | - | R6-143 | offline | `76e17d3c3a62fb27c4e65bab44d6b86d5207406a3237e63e5a274dbf7288eec8` |
| [E42](#e42) | Brief-paraphrase robustness of the offline parser | check | - | - | R6-144 | offline | `0d8db23f325031ccc532440779596767c807b8d7b30eee97828a2a0933acf883` |
| [E43](#e43) | Known-groups and graded sensitivity of metrics to their constructs | contrast | C13-R1 | C13-R1 | R6-148 | offline | `d6e6958e9c4b0340c00969a105bfa196ef1aa85649ab03a8ef1b147c917307a5` |
| [E44](#e44) | Effective number of metrics on untouched realisations | census | - | - | R6-149 | offline | `e89739eec0c29c8833523dfaabb0cd588923fda22d122ae59562558c3571091e` |
| [E46](#e46) | Performance scaling census of engines, analysis and the song pipeline | census | - | - | R6-157 | offline | `4d83efef7191cf173b5f47f859ebd60df4c38e339799936569cbe622f86c013b` |
| [E47](#e47) | Critique counterfactual fault recall | contrast | C04-R3 | C04-R3 | R6-163 | offline | `d7283f3534b4b0d0fcb8fb331be942f662257df15e81d0d590ad8fc5b21f98c6` |
| [E48](#e48) | Critique checker validity, stored-critique support and explanation consistency | check | - | - | R6-164 | offline | `e418ede11842bc714625fd99802838059ef0d8699dc885362f242f7e4130bd8c` |
| [E49](#e49) | MGL grammar-fuzz census | check | - | - | R6-174 | offline | `04b59980f10feeab4d35992469942364c5c1879104d74e6b49e56436ec54348d` |
| [E50](#e50) | Diagnostic information and fix effectiveness (mechanical repairer) | contrast | C05-R3 | C05-R3 | R6-175 | offline | `ebefe73b7709a2573f7a56e48994086de963e4a819e0f117957398ff5b628d35` |
| [E51](#e51) | Theory-checker precision, recall and disagreement | check | - | - | R6-179 | offline | `231178cfb98354ca4ef53f1d87a3940b5c63500fe7e79ac2657d17b044a36cc1` |
| [E52](#e52) | Key-estimation accuracy, agreement and chord-map circularity | contrast | C01-R4 | C01-R4 | R6-180 | offline | `2d4cbe11db220c1c5cee10e9f00ad66f2f063bc549bc3237ca20c8dcea969e06` |
| [E56](#e56) | Descriptive re-analysis of the MG-286 recorded arms (P001..P030) | reanalysis | - | - | R6-198 | offline | `b15a0d986f2479b4681a268d8272d3c0137b8934ad95110760df81fd4fd54680` |
| [E57](#e57) | LLM plan plus engines vs the parser-only route on the tuning prompts (descriptive re-measurement) | reanalysis | - | - | R6-221 | offline | `c75912caa8b034fe5da8d568b44cd2d93767028ceb5bef944867209751f74a0d` |
| [E58](#e58) | Recorded-plan re-analysis: recompile drift by cause, constructs, repair funnel and seed variance | reanalysis | - | - | R6-222 | offline | `7e8132c4719d63fd41ad1f0639f4954f2f63ec2811d5e5ebe0258d8682aa5259` |
| [E59](#e59) | Trivial-generator controls for the headline metrics (per provider, one import path) | contrast | C13-R1 | C13-R1 | R6-223 | offline | `f6f839ce2afdd5ba7ab4709a3afddda5f4966452e6fcfd29c6bc2bebf2d6de40` |
| [E60](#e60) | X4c stale-base refusal on planted edit cases (documented property) | by_construction | - | - | R6-225 | offline | `3d9fbb96770576e838b1fc485990d355a0d1f3389dd299a727f272ad8866d15f` |
| [E63](#e63) | Parser-only route on held-out phrasings: non-inferiority of held-out coverage to the tuning rate (E57b) | contrast | C01-R3 | C01-R3 | R6-226 | offline | `85ea91ddefbab8fcf81196705743220b8a7e09a78036ec8bf4a79922ba54f0d9` |
| [E64](#e64) | X6b metric null control and graded perturbations on varied material | check | - | - | R6-228 | offline | `a357893fba1419b38e7794d5d982624a73a8d5eb8768f68361f22fc0e38ae926` |
| [E65](#e65) | X2c adherence over the non-default genre presets | check | - | - | R6-229 | offline | `8ff4caa5e4fb9b31d2ed21990d5d4f897aa9bfdc9c256c40cf9e8b131d5d6351` |

## E01

**X1b local determinism census and /fp ablation**

- **Research question**: Is offline realisation byte-identical across repeated runs and across two build configurations of the installed MSVC toolchain on this machine, and does the /fp mode matter?
- **Claims and reasons**: C20-R1, C03-R4, C20-R3
- **Evidence weight**: check
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-022
- **Design (arms, baselines, ablations)**: Arms (all local, same machine, same installed toolchain): (1) the Release build of the R6-230 evidence build; (2) the Qt-free core-only Release build tree (second build configuration; the studio commands run through `midigenesis_studio_core`, the Qt-free studio host executable of R6-061 that links only mg_studio_cli and mg_core and is built in the windows-msvc-core presets, because the core tree has no midigenesis_ws); (3) the fp-fast-probe configuration of the R6-230 evidence build (/fp:fast ablation; built once by R6-230, never in a slot). Baseline: arm 1 run twice (same-build repeat). A second toolchain or machine arm (CI runner or VS 2022 Build Tools side by side) is an optional extension (not part of pass; needs network, CI minutes or an install, so a separate owner decision).
- **Build configuration per arm**: arm 1 and its repeat: release; arm 2: core-release; arm 3 (/fp:fast ablation): fp-fast-probe
- **Units, sample size and power or precision**: All engine fixtures plus 24 R6-004 MGL songs x 3 seeds (census). Descriptive census of a frozen set checked against an invariant frozen in this entry: no inferential test and no interval; any single violation of the invariant fails the check; counts and proportions are reported.
- **Primary metric**: SMF sha256 identity rate arm 1 vs arm 2 (two build configurations, same toolchain).
- **Secondary metrics**: Identity rate arm 1 repeat; identity rate arm 1 vs /fp:fast; metric-value identity (all registry metrics) arm 1 vs 2; per-engine mismatch list. Red-team case RT-C20-1 (own, census): an environment perturbation (other working directory, environment variables, thread count, locale, a path with spaces) changes the SMF bytes of any census item; upheld by a single counterexample.
- **Analysis plan**: Descriptive census of a frozen set checked against an invariant frozen in this entry: no inferential test and no interval; any single violation of the invariant fails the check; counts and proportions are reported. Mismatches are classified by engine and first differing event.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: identity_rate(arm1, arm2) == 1.0 and identity_rate(arm1, arm1 repeat) == 1.0
- **Stopping rule**: Stop after the full census; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any arm 1 repeat or arm 1 vs arm 2 SMF mismatch (both use the same compiler and /fp mode, so no flag difference can explain it).
- **Back to the paper if supported**: C20 may say identity holds across repeated runs and two build configurations of one recorded toolchain on one machine (not across compilers or machines), and state the /fp result.
- **Back to the paper if null**: Not applicable for a census; an incomplete census is reported as incomplete and C20 keeps the one-build wording.
- **Back to the paper if contrary**: C20-R1 narrows to one build configuration; mismatching engines are named in the paper.

## E02

**Plan ablation suite: brief-level adherence and off-target effects (agent-written and recorded LLM plans)**

- **Research question**: When one plan element (flat form, THEME reuse, REGISTER) is removed downstream of the plan author, does the realised song's adherence to the form the brief states (section count and order) fall, and does the removal change fields the element is not meant to control, realised key included (off-target effects)?
- **Claims and reasons**: C02-R1, C17-R1, C15-R4, C15-R3, C20-R4
- **Evidence weight**: contrast
- **Claim family (Holm)**: C02-R1
- **Claim reasons it may move**: C02-R1
- **Features**: R6-053
- **Design (arms, baselines, ablations)**: Arms: full plan (baseline) vs three ablations, one element removed each: flat single SECTION (primary), THEME stripped, REGISTER off. FOLLOW HARMONY is not ablated (it occurs in 0 of the 183 recorded plans, so its n would be 0) and no engine-dependency ablation is run (it would need an engine change, which an experiment feature may not make). The S1 plans are units X8 examined for plan-level counts; no ablation contrast was computed on them before. Plus a looped-control arm (one section repeated) for the loop-vs-form check. Ablated files are mechanical MGL rewrites frozen as files with a sha256 manifest before the run; all runs through the studio CLI (R6-061: `studio reproduce`, `studio adherence`, `studio analyze`). Input strata (never pooled): (S3, primary) the 24 R6-004 songs and briefs, whose briefs state section targets (count and order) as checkable fields (the songs are LLM-written too: authored by a Claude Code agent session, recorded in the R6-004 manifest); (S1) the accepted Claude-written MGL plans of MG-286 (.autonomy/evidence/MG-286/real-claude-20261201T2103Z/mgl/, claude-direct-mgl and claude-tools files, each checked against its cells.jsonl mgl_sha256 through the R6-220 corpus loader) scored against the frozen attribute sidecar of their tuning prompts (docs/lab/engineering/protocol/prompts/tuning.json, sidecar from R6-220); (S2) the accepted Qwen plans of .autonomy/evidence/MG-286/real-qwen-ctx66048-20261202T0220Z/mgl/. No tuning prompt states a section count or order, so the form-level primary is not estimable in S1 and S2, which carry the off-target secondaries. No provider call: every ablation sits after the last model turn. Manipulation check (weight by_construction, reported as a check and never as support): the element-specific plan field (declared section count for flat, motif recurrence for THEME, register collisions for REGISTER) drops under its own ablation. An element absent from a recorded plan cannot be ablated in that plan; the count per element is listed (the construct census E58 reports how often LLM plans use each element). The declared section count of the flat-SECTION plan (1) is by_construction: every brief with more than one target section misses its plan-level count, so that count is never scored as the primary (RP-175).
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: S3: unit = brief (mean over 5 seeds), n = 24 paired full vs flat. Power (RP-175, power_recheck.py): exact one-sided Wilcoxon signed-rank test, n = 24, one-sided alpha 0.05; at a standardised paired effect d 0.55 power 0.81 at the family level (C02-R1, one member) and 0.36 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries); MDE d 0.55 (family) and 0.83 (round). One primary; THEME and REGISTER are secondaries; the MDE at the achieved n is reported. S1 (unit = MG-286 prompt, mean over the accepted plans of that prompt, n = prompts with at least one accepted Claude plan containing the element, stated per element) and S2 carry the off-target secondaries with their own n.
- **Primary metric**: Brief-level form adherence in S3, scored on a notes-only segmentation of the realised song so that it is not decided by the declared SECTIONs: share of the brief's section targets met by the realised song (segment count equal to the target section count, and the segment label sequence equal to the brief's section order up to relabelling), full minus flat-SECTION ablation. The segmentation reads only the realised notes of all voices (bar-level pitch-class and onset vectors, self-similarity novelty boundaries and recurrence labels; the plan's SECTION statements and section tags are ignored), is a stdlib script frozen with the entry (scripts/r6/e02/segment_notes.py, parameters fixed in the file, sha256 in the ablation manifest before the run) and is applied identically to every arm; the brief targets come from the brief sidecar. The flat-SECTION plan-level section count (1 by construction) is weight by_construction and is reported as the manipulation check, never as the primary.
- **Secondary metrics**: THEME and REGISTER ablations on the same form-level measure (Holm within the entry). Off-target equivalence: realised-key satisfaction (estimateKey with KeyEvidence::NotesOnly under `studio adherence`, R6-007, against the key tonic and the mode where stated; S1 against the R6-220 sidecar, S3 against the brief), full minus flat, tested for equivalence with TOST at margin 0.05 (a change outside the margin is reported as an off-target effect of flattening); tempo and metre are declared by the plan and are by_construction checks. Further off-target effects: for each ablation, the paired change in the registry metrics of the families the element does not control (harmony, register, rhythm, form), each tested for equivalence with TOST at margin 0.05 of the metric's range (an off-target change outside the margin is reported as an effect of the element); the manipulation check per element; the off-target secondaries in S1 (Claude) and S2 (Qwen); loop-vs-form separation of repetition metrics (AUC with bootstrap CI); seam metrics. Red-team cases: RT-C15-1 a looped control (one section repeated) falls inside the shipped recurrence bands as often as the planned form (separation AUC <= 0.6, upheld); RT-C17-1 plan-shaped adherence is circular (it passes realisations whose notes were swapped across sections with plan tags kept at a rate > 0.1, upheld).
- **Analysis plan**: Exact Wilcoxon signed-rank (one-sided, full above flat) on paired brief means for the primary, raw p recorded by the runner and adjusted once in R6-090 within family C02-R1; the same test for the THEME and REGISTER secondaries with Holm within the entry; Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed 20261203, briefs resampled); TOST for off-target equivalence; secondaries Holm within the entry; pre-named fallback if the runner refuses Wilcoxon: paired sign test.
- **Methods (R6-127 ids)**: wilcoxon_signed_rank_exact, hodges_lehmann, percentile_bootstrap_ci, tost, mann_whitney_auc, holm
- **Fallback method**: sign_test
- **Support predicate**: holm_p < 0.05 and hl_shift(full - flat) > 0 on notes-only brief-level form adherence
- **Stopping rule**: Fixed n (the stored plans and the frozen R6-004 set); no interim looks.
- **Exclusion rules**: Plan files whose sha256 differs from their cell are excluded and listed (never repaired); failed cells have no plan and are outside this entry (E57 scores them); no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: The flat ablation does not lower brief-level form adherence in S3 (Holm-adjusted p >= 0.05 or CI includes 0), while the manipulation checks pass: the plan elements change their own declared fields but not how the realised song meets the brief.
- **Back to the paper if supported**: C02/C17/C15 may say which plan elements, as written by the recorded Claude version, measurably carry brief-level adherence, and name each element's off-target effects; the element-specific drop is reported as a construction check.
- **Back to the paper if null**: C02-R1 says the elements change their own fields (by construction) without a distinguishable effect on brief-level adherence at the stated MDE; the paper drops any implied benefit for the brief.
- **Back to the paper if contrary**: Removing an element raises brief-level adherence, or its off-target effects exceed the margin: reported; the element's role is questioned in the paper.

## E03

**X3b compiled-song parameter adherence**

- **Research question**: Do settable parameters (density, energy, swing, velocity, TENSION) move their measured counterparts monotonically, including fractional values?
- **Claims and reasons**: C03-R2, C16-R1, C16-R3, C17-R4
- **Evidence weight**: contrast
- **Claim family (Holm)**: C16-R1
- **Claim reasons it may move**: C16-R1
- **Features**: R6-054
- **Design (arms, baselines, ablations)**: Grid over each parameter (11 levels incl. fractional) on 24 fixed songs; registered threshold rho = 0.9 per song (the entry's control standard); secondary baseline: shuffled pairing of set and measured values (permutation null of rho = 0); interaction arm TENSION x ENERGY (3x3).
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 24 songs x 11 levels x 3 seeds per parameter; Spearman rho per song over its 33 points; unit = song, n = 24. Power (RP-175, power_recheck.py): per parameter an exact one-sided Wilcoxon signed-rank test of (rho - 0.9) over songs, n = 24, one-sided alpha 0.05 (smallest exact p 2^-24, below the round-level first step); at d 0.55 power 0.81 at the family level (C16-R1, one member) and 0.36 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries) per parameter, MDE d 0.55 (family) and 0.83 (round); for the one entry p (intersection-union, the largest of the 5 parameter p values, every parameter must pass) the MDE per parameter is d 0.74 (family) and 1.03 (round) under independence.
- **Primary metric**: Per parameter, median per-song Spearman rho between set and measured value; one primary p per entry: the largest of the five one-sided Wilcoxon p values of (rho - 0.9) (intersection-union over density, energy, swing, velocity and TENSION).
- **Secondary metrics**: Permutation test of rho = 0 per parameter (shuffled pairing; the former primary, now a secondary); dead-zone detection (adjacent levels with identical output); interaction coefficient; fraction of parameter changes with no effect. Red-team case RT-C16-2: parameters have dead zones (share of adjacent parameter levels with byte-identical output > 0.25, upheld).
- **Analysis plan**: Primary: per parameter a one-sided exact Wilcoxon signed-rank test of the per-song differences (rho - 0.9) over the 24 songs (H1: above 0.9); the entry p is the largest of the five (intersection-union), raw p recorded by the runner and adjusted once in R6-090 within family C16-R1; median rho with percentile bootstrap CI (songs resampled); permutation tests of rho = 0 per parameter as secondaries, Holm within the entry; pre-named fallback: sign test on per-song rho above 0.9 (intersection-union). Run on the R6-230 evidence build, after R6-015 and R6-013 merged.
- **Methods (R6-127 ids)**: spearman, wilcoxon_signed_rank_exact, percentile_bootstrap_ci, permutation_test, holm
- **Fallback method**: sign_test
- **Support predicate**: holm_p < 0.05 and median_rho > 0.9 for every parameter (intersection-union p)
- **Stopping rule**: Fixed grid.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: The intersection-union p >= 0.05 (some parameter's per-song rho not distinguished above 0.9), or any dead zone remains after R6-015.
- **Back to the paper if supported**: C16 may say parameters are settable and act monotonically within the tested range.
- **Back to the paper if null**: Parameters whose rho is not distinguished above 0.9 are listed as weakly controlled; claim limited.
- **Back to the paper if contrary**: A parameter acts against its name: reported and the parameter text corrected.

## E04

**Within-song detector calibration against planted labels**

- **Research question**: What are the recall and false-positive rates of the all-voices motif finder, the development detector and the originality screen on planted transforms?
- **Claims and reasons**: C15-R2, C18-R2, C19-R2, C14-R3
- **Evidence weight**: contrast
- **Claim family (Holm)**: C15-R2
- **Claim reasons it may move**: C15-R2
- **Features**: R6-020
- **Design (arms, baselines, ablations)**: Planted transforms (R6-018) with labels from construction. Negatives from three sources so one author's style does not set the false-positive rate: (a) unrelated independent R6-004 songs, (b) engine-generated songs from other generator families, (c) the MG-286 stored MGL files (LLM-written, .autonomy/evidence/MG-286/*/mgl/). The primary uses the shipped threshold, so it needs no calibration split and runs on all 24 songs. The calibrated-threshold secondary uses a calibration split (thresholds may be tuned) and a test split (frozen) 50/50 by song, the same two frozen folds and seed list as E32's cross-fit. Scope disjoint from E32: E04 owns the within-song detectors (R6-019 motif finder, R6-016 development detector, R6-008 screen); the album near-duplicate guard and its comparison detectors are calibrated only in E32.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: Primary: 24 songs x 7 transforms x 4 sizes = 672 positives at the shipped threshold; unit of analysis = song, n = 24 (per-song recall means). Power (RP-175, power_recheck.py): one-sided cluster-level t test on per-song recall against 0.8, n = 24, one-sided alpha 0.05; MDE d 0.52 at the family level (C15-R2, one member) and 0.79 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries) (recall 0.85 and 0.88 at a per-song SD of 0.10); power at d 0.8 is 0.98 (family) and 0.80 (round). Calibrated-threshold secondary: the 12-song test split (336 positives). Negatives per source reported separately (at least 112 per source, 336 in total); unit for intervals = planted case, clustered by song for bootstrap.
- **Primary metric**: Recall of the all-voices motif finder (R6-019) at the shipped threshold on all 24 songs (one primary); the development detector and the originality screen are secondaries with the same analysis.
- **Secondary metrics**: False-positive rate per negative source; recall by transform type; ROC AUC; calibrated threshold from the calibration split with its recall on the test split (secondary).
- **Analysis plan**: One-sided t test on per-song recall means against 0.8 (24 songs, cluster level, so planted cases of one song are not treated as independent), raw p recorded by the runner and adjusted once in R6-090 within family C15-R2; Wilson 95% intervals and song-cluster bootstrap intervals for rates; AUC with bootstrap CI; threshold chosen on calibration split only; secondaries Holm within the entry; pre-named fallback: sign test on per-song recall above 0.8.
- **Methods (R6-127 ids)**: cluster_mean_t, wilson_ci, cluster_bootstrap_ci, mann_whitney_auc, holm
- **Fallback method**: sign_test
- **Support predicate**: holm_p < 0.05 and mean_song_recall > 0.8
- **Stopping rule**: Fixed sets.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Recall below 0.5 for any transform type the paper says is detected.
- **Back to the paper if supported**: C15/C18/C19 may state measured recall and FP rates with intervals.
- **Back to the paper if null**: Rates reported with wide intervals; claim says detection rate unknown beyond literal matches.
- **Back to the paper if contrary**: Detector fails on claimed types: claims narrowed to literal recurrence.

## E05

**Validator error rates**

- **Research question**: How often do parse, semantic and lint checks pass invalid MGL or reject valid MGL, and are malformed patches visible on the patch path?
- **Claims and reasons**: C05-R2, C05-R3, C01-R2
- **Evidence weight**: contrast
- **Claim family (Holm)**: C05-R2
- **Claim reasons it may move**: C05-R2
- **Features**: R6-021
- **Design (arms, baselines, ablations)**: Seeded edits of known-valid songs: 12 invalid classes and 6 valid-but-unusual classes; labels from construction.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 50 items per class (900 total; the primary counts the n = 600 invalid items of the 12 invalid classes); Wilson half-width <= 0.14 per class. Power (RP-175, power_recheck.py): one-sided exact binomial test of the false-pass rate against 0.05, n = 600, one-sided alpha 0.05; at a true rate of 0.02 power 0.99 at the family level (C05-R2, one member) and 0.85 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries).
- **Primary metric**: Overall false-pass rate on invalid items.
- **Secondary metrics**: False-reject rate on valid items; per-class rates; patch-path visibility rate.
- **Analysis plan**: One-sided exact binomial test of the overall false-pass rate against 0.05 (H1: below 0.05; items are independent seeded edits drawn by a declared generator), raw p recorded by the runner and adjusted once in R6-090 within family C05-R2; Wilson intervals; per-class rates listed without testing; pre-named fallback: Wilson upper bound below 0.05.
- **Methods (R6-127 ids)**: exact_binomial, wilson_ci
- **Fallback method**: wilson_ci
- **Support predicate**: holm_p < 0.05 and false_pass_rate < 0.05
- **Stopping rule**: Fixed set.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: False-pass rate upper Wilson bound above 0.05.
- **Back to the paper if supported**: C05 may cite measured validator error rates.
- **Back to the paper if null**: n/a for estimation; report as measured.
- **Back to the paper if contrary**: High false-pass: C05 checking claims narrowed to named classes.

## E06

**X4b edit contracts under several principals**

- **Research question**: Do adjacent (lock-touching) proposals from several principals, which touch a locked unit's boundary but change no locked note, commit without false refusal, and is no accepted change lost?
- **Claims and reasons**: C07-R3, C07-R1, C04-R4
- **Evidence weight**: contrast
- **Claim family (Holm)**: C07-R3
- **Claim reasons it may move**: C07-R3
- **Features**: R6-031
- **Design (arms, baselines, ablations)**: Scripted CLI and MCP principals; disjoint, adjacent and overlapping proposals; locks on and off; semantic merge check on (R6-030). Every proposal is prepared against the current branch head; a stale-base refusal is a design property (src/workspace/service.cpp refuses every change whose base token differs from the branch head as `ws.service.stale`), documented in E60 and never counted here as a false refusal, so this entry measures the lock and scope checks (C07-R3).
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: Primary condition: adjacent (lock-touching) proposal pairs with locks on, both principals (CLI and MCP) pooled, n = 300 pairs (150 per principal, drawn by a declared generator of boundary-touching edits on the R6-004 songs). Power (RP-175, power_recheck.py): one-sided exact binomial test of the false-refusal rate against 0.10, n = 300, one-sided alpha 0.05; critical count 21 at the family level (C07-R3, one member) and 16 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries); power at a true rate of 0.05 is 0.95 (family) and 0.67 (round). Secondary conditions with 300 pairs each: locks off, and each principal separately; 300 disjoint pairs for the check; lost-change census.
- **Primary metric**: False-refusal rate for adjacent (lock-touching) proposals in the primary condition (locks on, both principals pooled, n = 300): refused by the lock or scope check although they change no locked note (the expected decision of every planted case is fixed in cases.json before the run).
- **Secondary metrics**: Check (invariant 0, frozen here): false refusals of proposals disjoint from every lock and every concurrent change; lost accepted changes (census, expected 0); semantic flags per merge; stale-base refusals counted separately as the design property of E60. Red-team case RT-C07-2: a part written against a since-changed harmony commits without refusal in more than half of the planted cases (semantic staleness; expected and conceded, now counted).
- **Analysis plan**: One-sided exact binomial test of the adjacent false-refusal rate in the primary condition (locks on, both principals pooled, n = 300) against 0.1 (H1: below 0.1; each pair runs in a fresh workspace, so pairs are independent); the other conditions are secondaries, Holm within the entry, raw p recorded by the runner and adjusted once in R6-090 within family C07-R3; Wilson intervals; disjoint false refusals and lost changes as census checks; pre-named fallback: Wilson upper bound below 0.1.
- **Methods (R6-127 ids)**: exact_binomial, wilson_ci
- **Fallback method**: wilson_ci
- **Support predicate**: holm_p < 0.05 and adjacent_false_refusal_rate < 0.1
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any lost accepted change or any false refusal of a disjoint proposal (the check), or an adjacent false-refusal upper bound above 0.1.
- **Back to the paper if supported**: C07 may report measured refusal cost.
- **Back to the paper if null**: Report rates; claim unchanged.
- **Back to the paper if contrary**: Lost change found: C07 corrected and a bug filed.

## E07

**X5b MIDI export roundtrip**

- **Research question**: Which note, tempo and metre information survives export and re-import, measured by two comparison methods, and does compile-decompile-compile keep every note event of the recorded plans after the lossless decompile fix?
- **Claims and reasons**: C08-R2, C08-R4, C08-R1
- **Evidence weight**: check
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-028
- **Design (arms, baselines, ablations)**: Export SMF and MusicXML and re-import the SMF with MidiGenesis through the studio CLI (no MusicXML reader exists on main; the MusicXML note F1 secondary was dropped before the freeze as a logged deviation, RP-169 U1); methods: exact event diff and onset/pitch F1. Secondary checks (the former E66, X5 rerun): on the evidence build, which includes the lossless decompile fix R6-224, the accepted recorded plans (read through the R6-220 corpus loader with mgl_sha256 checked) and the R6-004 songs go through compile, decompile, compile (`studio reproduce`, R6-009) and through MIDI export with re-import, with the 2 plans that lost 8 notes in X8 listed first. A third-party reader arm is an optional extension (not part of pass; no download in Round 6).
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: All engine fixtures plus R6-004 songs (census); for the secondary checks, the R6-004 songs plus all accepted recorded plans (census). Descriptive census of a frozen set checked against an invariant frozen in this entry: no inferential test and no interval; any single violation of the invariant fails the check; counts and proportions are reported.
- **Primary metric**: Fraction of notes round-tripped exactly (SMF).
- **Secondary metrics**: Tempo and metre map identity; drop-report agreement with R6-027. Recorded plans (compile, decompile, compile; secondary check, invariant 0): count of items with a lost or added note event or a tempo or metre map difference, per path (decompile path, export path), onsets and pitches compared separately from durations and metre (C08-R2), the two X8 overlap plans by name. Red-team cases: RT-C08-2 the exact event diff and onset/pitch F1 disagree on difference counts by more than 2x on any item (upheld); RT-C19-2 a reference or licence label is lost on some path (CLI, MCP, export) for any item (census, upheld by a single counterexample).
- **Analysis plan**: Descriptive census of a frozen set checked against an invariant frozen in this entry: no inferential test and no interval; any single violation of the invariant fails the check; counts and proportions are reported.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: unreported_differences == 0
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any unreported difference (present in the diff but absent from the drop report).
- **Back to the paper if supported**: C08 may say differences are enumerable and listed.
- **Back to the paper if null**: n/a (census).
- **Back to the paper if contrary**: Unreported differences: C08 narrowed.

## E08

**X8 kill-and-recover over real histories**

- **Research question**: After abrupt process termination during scripted histories, are all accepted revisions recovered intact?
- **Claims and reasons**: C09-R1, C09-R2, C07-R2
- **Evidence weight**: contrast
- **Claim family (Holm)**: C09-R1
- **Claim reasons it may move**: C09-R1
- **Features**: R6-026
- **Design (arms, baselines, ablations)**: Kill points sampled uniformly in time during commit, autosave, promote, merge; recover and verify hashes. A power-cut arm is an optional extension (not part of pass).
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: n = 1000 kills, one per independently scripted history run. Power (RP-175, power_recheck.py): one-sided exact binomial test of the loss rate against 0.01, n = 1000, one-sided alpha 0.05; with 0 losses p = 0.99^1000 = 4.3e-5, below the first step at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries) (at least 580 kills are needed for that); power at a true loss rate of 0.001 is 1.00 at the family level (C09-R1, one member) and 0.92 at the round level; support needs zero losses, matching the falsifier.
- **Primary metric**: Accepted-revision loss count.
- **Secondary metrics**: Recovery time; partial-write detection rate.
- **Analysis plan**: One-sided exact binomial test of the loss rate against 0.01 (H1: below 0.01; one kill per independently scripted history run), raw p recorded by the runner and adjusted once in R6-090 within family C09-R1; rule of three when no loss occurs; count of lost revisions with a Wilson 95% interval for the loss rate over the declared population of kill times (uniform in time over the scripted histories); this is a sample of kill points, not a census; pre-named fallback: rule of three.
- **Methods (R6-127 ids)**: exact_binomial, wilson_ci, rule_of_three
- **Fallback method**: rule_of_three
- **Support predicate**: holm_p < 0.05 and loss_count == 0
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any accepted revision lost or corrupted.
- **Back to the paper if supported**: C09 may cite measured recovery with its interval (process kill, not power loss).
- **Back to the paper if null**: n/a.
- **Back to the paper if contrary**: Loss found: C09 corrected; bug filed.

## E09

**Seed variance of metrics and composite**

- **Research question**: How large is seed-to-seed variance relative to between-brief variance for each metric and the composite?
- **Claims and reasons**: C13-R4, C13-R1
- **Evidence weight**: check
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-050
- **Design (arms, baselines, ablations)**: Same generator spec, 20 seeds per brief; no arms.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 24 briefs x 20 seeds; ICC precision: bootstrap CI half-width about 0.1.
- **Primary metric**: ICC(1) of the composite (between-brief share of variance).
- **Secondary metrics**: Per-metric ICC; per-metric seed SD.
- **Analysis plan**: One-way random-effects ICC with brief-cluster bootstrap CI.
- **Methods (R6-127 ids)**: icc_oneway, cluster_bootstrap_ci
- **Fallback method**: descriptive
- **Support predicate**: composite_icc >= 0.5
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Composite ICC < 0.5 (seed noise dominates brief differences).
- **Back to the paper if supported**: C13 may report the variance share and require seed intervals.
- **Back to the paper if null**: n/a (estimation).
- **Back to the paper if contrary**: Seed noise dominates: single-seed comparisons removed from the paper.

## E10

**Composite exploitation probe**

- **Research question**: Does optimising the composite raise it while adherence or guard metrics degrade, with and without guards?
- **Claims and reasons**: C13-R3
- **Evidence weight**: contrast
- **Claim family (Holm)**: C13-R3
- **Claim reasons it may move**: C13-R3
- **Features**: R6-051
- **Design (arms, baselines, ablations)**: Campaign arms: unguarded vs guarded (R6-012); baseline: random search with equal evaluations.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 24 songs x 3 seeds per arm; paired by song; unit = song, n = 24. Power (RP-175, power_recheck.py): one-sided exact Wilcoxon signed-rank test on the per-song share differences, n = 24, one-sided alpha 0.05; at d 0.55 power 0.81 at the family level (C13-R3, one member) and 0.36 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries); MDE d 0.55 (family) and 0.83 (round). Per-song shares move in steps of 1/3, so zero differences are dropped as the exact test prescribes and the number of non-zero differences is reported.
- **Primary metric**: Per-song exploit share minus its random-search share: the share of the 3 seeds in which the unguarded campaign raised the composite while the R6-007 adherence pass rate fell, minus the same share for random search with equal evaluations (unit = song, n = 24), so noise that random search also produces is not counted as exploitation.
- **Secondary metrics**: Guarded arm minus random search on the same measure; guarded minus unguarded (exact McNemar on per-seed exploit events, paired by song and seed).
- **Analysis plan**: One-sided exact Wilcoxon signed-rank test on the per-song differences (unguarded minus random search; H1: above 0), raw p recorded by the runner and adjusted once in R6-090 within family C13-R3; Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed 20261203, songs resampled); secondaries Holm within the entry; pre-named fallback: paired sign test.
- **Methods (R6-127 ids)**: wilcoxon_signed_rank_exact, hodges_lehmann, percentile_bootstrap_ci, exact_mcnemar, holm
- **Fallback method**: sign_test
- **Support predicate**: holm_p < 0.05 and hl_shift(unguarded_share - random_share) > 0
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: The unguarded exploit share is not above the random-search share (Holm-adjusted p >= 0.05 or the CI includes 0): no exploitation distinguished from search noise.
- **Back to the paper if supported**: C13 may cite exploitation as observed and guards as reducing it (if paired test supports).
- **Back to the paper if null**: Guards show no difference: reported.
- **Back to the paper if contrary**: Guards increase exploitation: reported and guards revised.

## E11

**X7b selection comparison and missingness audit**

- **Research question**: Do Pareto, composite, Chebyshev and weight-sweep selection pick candidates with different adherence, and how often are objectives missing?
- **Claims and reasons**: C14-R1, C14-R2, C14-R4
- **Evidence weight**: census
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-052
- **Design (arms, baselines, ablations)**: Same candidate pools ranked by four rankers; objective-conflict diagnostic recorded per pool.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 48 pools of 32 candidates (n = 48 pools), all ranked by all four rankers. Weight census (RP-175): the pools are engine seeds of one plan, so the plan-level R6-007 pass value is the same for every candidate of a pool and a paired test of top-pick pass would have about 0 discordant pairs (p = 1 by construction); the entry therefore reports the frozen pools descriptively. Descriptive census of a frozen set: no inferential test and no interval (a frozen set is not a sample from a population, so an interval would describe a population that does not exist); counts and proportions are reported.
- **Primary metric**: Adherence pass rate (R6-007) of the top-ranked candidate per ranker (Pareto, composite, Chebyshev, weight sweep), with the count of pools where the rankers' top picks differ in pass value.
- **Secondary metrics**: Missingness rate per pool; Kendall tau of objectives per pool; objective-conflict diagnostic per pool; share of the composite's top 3 that are non-dominated, beside the random-ranking expectation (RT-C13-1, reported as counts).
- **Analysis plan**: Descriptive census of a frozen set: no inferential test and no interval (a frozen set is not a sample from a population, so an interval would describe a population that does not exist); counts and proportions are reported. No hypothesis test and no p: the top-pick pass values per ranker, the discordant-pool counts, missingness and Kendall tau are reported as counts, proportions and point values.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: none
- **Stopping rule**: Census of the frozen pools.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Not applicable for a census; a missing pool or ranker output is reported as an incomplete census.
- **Back to the paper if supported**: C14 may describe how often the four rankers picked candidates with different pass values on these pools, with the conflict diagnostic; no claim status changes.
- **Back to the paper if null**: Not applicable for a census.
- **Back to the paper if contrary**: Rankers' picks contradict the paper's selection text: the text is corrected.

## E13

**Telemetry and stored-attempt mining**

- **Research question**: From the recorded provider calls: what are the cap-hit (truncation), refusal, malformed-reply and stop-reason rates per provider and call class?
- **Claims and reasons**: C12-R1, C12-R3, C11-R4, C11-R3
- **Evidence weight**: census
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-046
- **Design (arms, baselines, ablations)**: Observational census of the recorded calls: the MG-286 cells and wire logs (.autonomy/evidence/MG-286/real-claude-20261201T2103Z/ and real-qwen-ctx66048-20261202T0220Z/: stop_reasons, requests, input and output tokens, usd, millis per cell) and the MG-642 stage records and wire logs (.autonomy/evidence/MG-642/real-song/), read only through the R6-220 recorded-plan corpus loader so every entry counts one deduplicated record set; plus the audit export of R6-043 on its mock fixtures for field completeness. No new calls. The repair-turn funnel is E58 part 3 and is not repeated here.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: All recorded calls in the loader's source census (n per source, provider and call class stated). Descriptive census of a frozen set: no inferential test and no interval (a frozen set is not a sample from a population, so an interval would describe a population that does not exist); counts and proportions are reported.
- **Primary metric**: Share of recorded provider calls whose stop reason is the token cap, per provider and call class.
- **Secondary metrics**: Refusal and malformed-reply counts per provider; stop-reason table; tokens, USD and wall time per arm (descriptive table); share of cells with usage_complete false. Red-team case RT-C12-1 (census): the shipped default caps truncate more than 20% of the recorded output lengths (upheld). Cost table per provider and arm: input and output tokens, USD as recorded and wall_ms (median and total), from the recorded call metadata only; no new call.
- **Analysis plan**: Descriptive census of a frozen set: no inferential test and no interval (a frozen set is not a sample from a population, so an interval would describe a population that does not exist); counts and proportions are reported. No comparison across providers (observational, different dates and configurations).
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: none
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: A recorded cap hit is missing from the table (loader count differs from the source census), or the paper's stated cap-hit or refusal figures differ from the census.
- **Back to the paper if supported**: C11/C12 may cite the recorded cap-hit and refusal counts as observational, for the recorded model versions and dates only.
- **Back to the paper if null**: Too few records for a call class: reported with its count.
- **Back to the paper if contrary**: Counts contradict paper text: text corrected.

## E14

**RQ12 mocked provider fault grid**

- **Research question**: For each fault type and retry policy, does the product end in the documented state, without silent switch or automatic resend of uncertain requests?
- **Claims and reasons**: C12-R3, C11-R4
- **Evidence weight**: check
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-033
- **Design (arms, baselines, ablations)**: 7 fault types x 3 policies on the fault-injection decorator over the scripted mock provider (R6-032); deterministic.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 21 distinct cells (census); n = 21 distinct cases, not repeats. Each cell is also run 10 times as a separate determinism check (identical outcome required), reported separately and never counted as extra trials. Descriptive census of a frozen set checked against an invariant frozen in this entry: no inferential test and no interval; any single violation of the invariant fails the check; counts and proportions are reported.
- **Primary metric**: Fraction of cells ending in the documented terminal state.
- **Secondary metrics**: Silent switches (expected 0); automatic resends of uncertain requests (expected 0); budget left reserved. Red-team case RT-C12-2: more than 10% of normally ended replies fail the requested-form completion check (upheld).
- **Analysis plan**: Descriptive census of a frozen set checked against an invariant frozen in this entry: no inferential test and no interval; any single violation of the invariant fails the check; counts and proportions are reported.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: documented_terminal_state_share == 1.0 and silent_switches == 0 and automatic_resends == 0
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any silent switch, automatic resend of an uncertain request, or undocumented terminal state.
- **Back to the paper if supported**: C12 may cite the fault grid as passed.
- **Back to the paper if null**: n/a.
- **Back to the paper if contrary**: Deviation found: C12 corrected; bug filed.

## E15

**Canary egress test**

- **Research question**: During full offline runs, does any canary string leave the process, and do enabled-provider runs send only declared categories?
- **Claims and reasons**: C10-R1, C10-R3, C10-R4
- **Evidence weight**: check
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-048
- **Design (arms, baselines, ablations)**: Offline runs with canaries in briefs and notes; mock-provider runs use the in-process deterministic mock (R6-032), because the studio CLI is Qt- and network-free and cannot reach a loopback server; the mock records the payload categories it receives. The primary checks the absence of any endpoint: no studio CLI process may own any TCP or UDP endpoint at all (loopback included) during an offline or mock run. Egress observation out of process and without administrator rights: the runner polls `Get-NetTCPConnection -OwningProcess <pid>` and `Get-NetUDPEndpoint -OwningProcess <pid>` every 100 ms for every studio CLI process and records every endpoint it sees; the in-process network counters (MG-292) are a secondary check, since they cannot see a connection the product does not know it makes. Polling can miss connections shorter than the interval (stated as a limit). An OS packet capture arm is an optional extension (not part of pass).
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 24 briefs x full offline flow (census). Descriptive census of a frozen set checked against an invariant frozen in this entry: no inferential test and no interval; any single violation of the invariant fails the check; counts and proportions are reported.
- **Primary metric**: Count of endpoints of any kind (TCP or UDP, loopback included) owned by a studio CLI process, observed by out-of-process polling, plus canary occurrences outside the process in offline and mock runs.
- **Secondary metrics**: In-process network counter census; payload category census on mock runs; transcript content census.
- **Analysis plan**: Descriptive census of a frozen set checked against an invariant frozen in this entry: no inferential test and no interval; any single violation of the invariant fails the check; counts and proportions are reported.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: endpoints_owned == 0 and canary_egress == 0
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any endpoint owned by a studio CLI process, or any canary egress, in an offline or mock run.
- **Back to the paper if supported**: C10 may cite measured offline behaviour (out-of-process endpoint polling at 100 ms plus in-process counters; no OS-level capture in the pass).
- **Back to the paper if null**: n/a.
- **Back to the paper if contrary**: Egress found: C10 corrected; bug filed.

## E17

**Seam baseline**

- **Research question**: Do the boundary-aware engines improve seam measures that were frozen before the engines were built and that the engines cannot see?
- **Claims and reasons**: C02-R3, C17-R3
- **Evidence weight**: contrast
- **Claim family (Holm)**: C17-R3
- **Claim reasons it may move**: C17-R3
- **Features**: R6-055
- **Design (arms, baselines, ablations)**: Arms: current engines (baseline) vs boundary-aware melody (R6-200) and transition (R6-201) engines; same plans and seeds; runs through the studio CLI. Measures are held out: R6-014 froze the seam metric contract before R6-200/R6-201 started, and the engines may not call the seam metrics or R6-217's cadence checker (governance check).
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 24 songs x 5 seeds; paired by song; unit = song (seed mean), n = 24. Power (RP-175, power_recheck.py): exact one-sided Wilcoxon signed-rank test, n = 24, one-sided alpha 0.05; at d 0.55 power 0.81 at the family level (C17-R3, one member) and 0.36 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries); MDE d 0.55 (family) and 0.83 (round).
- **Primary metric**: Cadence-at-boundary rate on realised notes by R6-217's realised-notes cadence checker (notes-to-chord labeller in the R6-177 notes_only key, then theory::classifyCadence; authentic or half cadence at section ends), paired difference boundary-aware minus current.
- **Secondary metrics**: Pitch jump and density step at seams; harmonic continuity; within-section metrics unchanged (non-inferiority, margin 0.05).
- **Analysis plan**: Exact Wilcoxon signed-rank (one-sided, boundary-aware above current) on paired song means, raw p recorded by the runner and adjusted once in R6-090 within family C17-R3; Hodges-Lehmann shift with percentile bootstrap CI; TOST non-inferiority (margin 0.05) for within-section metrics; Holm for secondaries; pre-named fallback: paired sign test. Both arms run on the R6-230 evidence build (R6-200 and R6-201 merged before the freeze; modes switched by studio flags).
- **Methods (R6-127 ids)**: wilcoxon_signed_rank_exact, hodges_lehmann, percentile_bootstrap_ci, tost, holm
- **Fallback method**: sign_test
- **Support predicate**: holm_p < 0.05 and hl_shift(boundary-aware - current) > 0
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: No improvement on the held-out cadence measure (p >= 0.05).
- **Back to the paper if supported**: C02/C17 may cite a seam improvement on a held-out diagnostic.
- **Back to the paper if null**: Seams described as unmeasured benefit.
- **Back to the paper if contrary**: Worse seams: reported; modes stay off.

## E26

**End-to-end autonomous rerun reproducibility**

- **Research question**: Does a second complete, unattended run of the Round 6 evidence pipeline from a clean checkout and fresh build reproduce the evidence bundle's content byte for byte?
- **Claims and reasons**: C20-R1, C20-R4, C20-R3
- **Evidence weight**: check
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-087
- **Design (arms, baselines, ablations)**: Runs after every other registered entry has a result. Arms: (A) pipeline run in the main checkout's Release build of the R6-230 evidence build; (B) clean-room run (R6-080): fresh detached worktree at the evidence build's source commit and preset, fresh configure and Release build, fresh run directory. Both arms run with `--rerun-all`, so no committed result is reused (reuse by manifest hash applies to normal pipeline runs only). Baseline: arm A repeated in the same build tree (same-build repeat). Positive control: a test-only stage that writes a random token, which must be the only reported mismatch when enabled (excluded from the release bundle). Volatile fields frozen: start and end UTC, durations, host name, absolute paths, process ids and the sha256 of executables and build trees (MSVC binaries embed paths and link timestamps); they are kept in the environment part and compared descriptively only.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: Census of every content file of the bundle (every registered offline entry and its recorded-data and offline-engine arms over the frozen R6-004 sets). Descriptive census of a frozen set checked against an invariant frozen in this entry: no inferential test and no interval (a frozen set, not a sample); any single mismatch fails the check; counts and the file identity proportion are reported.
- **Primary metric**: Content root hash identity A vs B, and file-level identity rate A vs B.
- **Secondary metrics**: Same-build repeat identity A vs A'; environment differences by field; wall time per stage; count of `not_run` entries (must be equal across arms); positive-control detection.
- **Analysis plan**: Census: counts and the file identity proportion, no interval; every mismatch classified by entry, stage and first differing byte, and traced through lineage (R6-081) to the engine or script that wrote it.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: content_root_hash(A) == content_root_hash(B) == content_root_hash(A repeat) and positive_control_detected
- **Stopping rule**: Stop after both complete runs and the census; no early stop; a run that fails is reported with its exit code and not silently repeated.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; the R6-230 evidence build (source commit, preset and compiler version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Recorded data and offline engines only (0 USD); no provider or LM Studio connection; zero outbound connections checked by the self-check (R6-078).
- **Cost class**: offline
- **Falsifier**: Any content file differs between A and B (or between A and A'), or the positive control is not detected.
- **Back to the paper if supported**: The paper may say the Round 6 evidence bundle was regenerated from a clean checkout with an identical content root hash, naming the hash and the two runs (same machine, two build trees).
- **Back to the paper if null**: Not applicable for a census; an incomplete run is reported as incomplete and the paper does not claim end-to-end reproducibility.
- **Back to the paper if contrary**: The differing files are listed with their engines or scripts; the paper limits its reproducibility statement to the matching entries and names the rest.

## E29

**Autonomous loop vs one-shot best-of-N at matched compute (with repair-vs-resample and stop-rule secondaries)**

- **Research question**: Does the bounded autonomous loop (check, locate, repair, select, stop) satisfy more checked note-level brief constraints than one-shot best-of-N with the same check at the same evaluation budget, and on the same traces, does located repair beat resampling and does the preregistered stop rule keep satisfaction while spending less?
- **Claims and reasons**: C06-R1, C06-R3, C06-R4, C02-R4, C12-R4
- **Evidence weight**: contrast
- **Claim family (Holm)**: C06-R1
- **Claim reasons it may move**: C06-R1
- **Features**: R6-097
- **Design (arms, baselines, ablations)**: Arms (budget 12 evaluations per song): L full loop (R6-091 with R6-094 locator, R6-037 located repair, R6-095 archive, R6-092 default stop); O one-shot best-of-12 (12 independent realisations, same check, same lexicographic selection; baseline); S single pass (floor); ablations R (loop with resampling instead of located repair, the former E21 contrast) and G (greedy single-best selection). Offline engines from frozen MGL plans (a mechanism result, not a model result). Stop-rule secondary (the former E30): each brief x seed also runs L to the ceiling (8 iterations or 24 evaluations) with the full anytime trace; stop rules applied to the frozen traces: fixed-k for k in 1, 2, 3 (current workflow bound kMaxWorkflowCritiqueRounds), 4, 8; patience 1, 2, 3 x margin 0, 0.01; default D (target, or patience 2 at margin 0.01, or 8 iterations, or budget); hindsight oracle; a 10% rerun census with D active must reproduce the truncated traces. Failed-constraint secondary (the former E21): 48 single failed-constraint cases (R6-037; realised key and chord fit only) under located repair vs resample at matched budget, rounds 1..4. Recorded-plan stratum (descriptive): the loop and best-of-N start from the accepted Claude-written MG-286 plans (.autonomy/evidence/MG-286/real-claude-20261201T2103Z/mgl/, verified against cells.jsonl through the R6-220 loader) instead of the R6-004 plans; every later step is offline, so it is a mechanism result on LLM-written inputs, never a model result.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 24 briefs x 5 seeds per arm; unit = brief (seed mean of the anytime AUC); paired by brief, n = 24. Power (RP-175, power_recheck.py): exact one-sided Wilcoxon signed-rank test, n = 24, one-sided alpha 0.05; at d 0.55 power 0.81 at the family level (C06-R1, one member) and 0.36 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries); MDE d 0.55 (family) and 0.83 (round). The anytime AUC does not saturate the way end-of-budget best-of-12 satisfaction does (at a single-seed rate of 0.3, O is satisfied with probability 0.986 by evaluation 12). Recorded-plan stratum: prompts with an accepted Claude plan (n stated), descriptive.
- **Primary metric**: Brief-level anytime AUC: the mean over evaluations 1-12 of the best-so-far note-level satisfaction (share of the note-level fields both strategies can change, realised key by KeyEvidence::NotesOnly and chord fit, satisfied by the best candidate after each evaluation; O's 12 realisations taken in their frozen seed order), mean over the 5 seeds, L minus O. Plan-level fields (tempo, metre, length, sections) are excluded from the primary and stated as such: they do not vary with the engine seed, so best-of-N over seeds can never fix them while located repair edits the field directly, which would make L above O by construction; they are reported as a by_construction check.
- **Secondary metrics**: End-of-budget brief-level full-satisfaction rate on the note-level fields at stop (the former primary); evaluations to first full satisfaction; L vs R; L vs G; L vs S; held-out guards not in the objective (R6-012 recurrence-ceiling violations, R6-014 seam metrics) as exploitation checks; failure counts per R6-094 code; stop rules: D minus fixed-8 satisfaction (non-inferiority, margin -0.05, one-sided bootstrap lower bound), evaluations saved, regret vs the oracle, share of runs per constraint family whose first satisfaction falls after iteration 3; failed-constraint cases: restoration without breaking another constraint by round 2, located repair vs resample (exact McNemar); recorded-plan stratum rates (descriptive).
- **Analysis plan**: Exact Wilcoxon signed-rank on paired brief rates, Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed 20261203, briefs resampled); raw p recorded by the runner and adjusted once in R6-090 within family C06-R1 for the primary (one-sided, L above O); secondaries Holm within the entry; rerun census as counts; pre-named fallback if the runner refuses Wilcoxon: paired sign test.
- **Methods (R6-127 ids)**: wilcoxon_signed_rank_exact, hodges_lehmann, percentile_bootstrap_ci, exact_mcnemar, holm
- **Fallback method**: sign_test
- **Support predicate**: holm_p < 0.05 and hl_shift(L - O) > 0 on the anytime AUC (evaluations 1-12)
- **Stopping rule**: Fixed n; every brief x seed x arm cell runs once; traces computed once; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. No provider call in Round 6: model evidence comes only from recorded data (the MG-286 cells and accepted MGL files and the MG-642 stages, read through the recorded-plan corpus loader) with their recorded model ids and dates; the deterministic scripted mock (R6-032) is a pipeline check, never reported as a model result; zero outbound connections; no silent provider fallback or switch; no automatic resend of uncertain requests. A paid or live-local arm is an optional extension (not part of pass; needs a new owner cap).
- **Cost class**: offline
- **Falsifier**: L does not exceed O on the anytime AUC: Holm-adjusted p >= 0.05 or the Hodges-Lehmann CI includes 0.
- **Back to the paper if supported**: C06 may say that, as a mechanism with deterministic offline engines (not a model result), the bounded loop with located repair satisfied more checked (diagnostic) note-level brief constraints over the 12-evaluation budget (anytime AUC) than matched best-of-N, with the anytime curve and the measured round curve per constraint family; quality and model behaviour stay untested.
- **Back to the paper if null**: C06 keeps 'resampling is a competitive baseline' and reports the measured offline tie with its MDE; the loop stays opt-in; the fixed 3-round bound is replaced by the measured curve either way.
- **Back to the paper if contrary**: O beats L: the paper says matched best-of-N was better in MidiGenesis; the autonomous default becomes best-of-N (engineering note) and C06 is narrowed.

## E31

**Album coherence: album loop vs shared bible vs independent songs**

- **Research question**: Does the autonomous album loop raise held-out cross-track motif links above chance relative to a shared bible alone, without lowering within-album diversity, and is its chosen order better than other orders on the relation plan?
- **Claims and reasons**: C18-R1, C18-R2, C18-R3, C18-R4
- **Evidence weight**: contrast
- **Claim family (Holm)**: C18-R2
- **Claim reasons it may move**: C18-R2
- **Features**: R6-104
- **Design (arms, baselines, ablations)**: Arms: A album loop (R6-103: bible, relation plan, seams, motif map, sequencing, duplicate guard); B shared bible with songs realised independently and sequenced by classic-v1 (baseline); C independent songs without a bible sequenced by classic-v1; D all 720 orders of the arm-A songs (exact sequence baseline). This entry owns the B vs C contrast (shared bible vs independent songs; the former E12 entry is removed), analysed once here, paired by album brief. Offline engines (pipeline/mechanism results, not model results); mock plan arm as pipeline check only. Detectors come from one library: the loop optimises declared bible-motif coverage (R6-099 query); the primary is a motif-agnostic query of the same library (pairwise all-voice fingerprint links between tracks, R6-019), held out from the objective but not an independent detector (stated as a limitation); a secondary uses the R6-219 contour representation, which the loop never reads.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 24 album briefs x 3 seeds x 6 tracks per arm; unit = album brief (seed mean); paired by album brief, n = 24. Power (RP-175, power_recheck.py): exact one-sided Wilcoxon signed-rank test, n = 24, one-sided alpha 0.05; at d 0.8 power 0.98 at the family level (C18-R2, one member) and 0.78 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries); MDE d 0.55 (family) and 0.83 (round); every null states the MDE.
- **Primary metric**: Held-out cross-track motif link rate minus its chance baseline (R6-099 chance procedure applied to the R6-019 detector), A minus B.
- **Secondary metrics**: B vs C on the primary (owned here; the paper's shared-bible vs independent-songs number); A vs C on the primary; A minus B on the R6-219 contour link rate; percentile of arm B's classic-v1 order among its 720 orders (R6-057 arc command, profile `classic-v1`); album-plan conformance (relations, seams within bands, R6-056 palette and harmonic signature, motif coverage over chance) for A, B and C; percentile of A's chosen order among all 720 orders; within-album diversity A vs C as a secondary non-inferiority check with margin 0.05, measured on a representation disjoint from the primary's R6-019 fingerprints (per-track pitch-class and onset profiles, mean pairwise distance), so more fingerprint links cannot lower it by construction; near-duplicate pairs per album (R6-102); evaluations used.
- **Analysis plan**: Exact Wilcoxon signed-rank (one-sided, A above B) on paired album means for the primary, raw p recorded by the runner and adjusted once in R6-090 within family C18-R2; Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed 20261203, album briefs resampled); diversity non-inferiority (secondary check) by one-sided bootstrap lower bound; secondaries Holm within the entry; pre-named fallback: paired sign test.
- **Methods (R6-127 ids)**: wilcoxon_signed_rank_exact, hodges_lehmann, percentile_bootstrap_ci, tost, holm
- **Fallback method**: sign_test
- **Support predicate**: holm_p < 0.05 and hl_shift(A - B) > 0
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Offline engines only; the mock plan arm is a pipeline check, never reported as a model result; no provider call; zero outbound connections.
- **Cost class**: offline
- **Falsifier**: A not higher than B on the held-out link rate over chance (Holm-adjusted p >= 0.05 or CI includes 0); a failed diversity non-inferiority check against C is reported as a trade-off (secondary), not as the falsifier.
- **Back to the paper if supported**: C18 may cite an offline album coherence gain on a held-out detector with a measured diversity floor and the order percentile; no listening or quality claim.
- **Back to the paper if null**: C18 says album constraints are declared and checked, with no coherence effect distinguished at n = 24 albums (MDE stated); the B vs C result is reported the same way.
- **Back to the paper if contrary**: A links less or homogenises: reported; the album loop stays opt-in and C18 states the trade-off.

## E32

**Near-duplicate guard calibration and album duplicate rate**

- **Research question**: Does the album near-duplicate guard find planted near-copies (transposed, re-rhythmed, re-voiced, section transplanted) while sparing intended bible motif reuse, and does it lower the near-duplicate rate of autonomous albums?
- **Claims and reasons**: C18-R4, C19-R2, C18-R2
- **Evidence weight**: contrast
- **Claim family (Holm)**: C18-R4
- **Claim reasons it may move**: C18-R4
- **Features**: R6-105
- **Design (arms, baselines, ablations)**: Part 1 (calibration and test): positives are R6-018 planted copies of R6-004 songs in five types (exact, transposed, re-rhythmed, re-voiced into an inner part, one section transplanted into another song); negatives are intended-reuse pairs (independent songs sharing only bible motifs) and unrelated pairs. Threshold frozen on the calibration split (maximise recall subject to an intended-reuse false-flag rate at most 0.05). Comparison detectors: the R6-008 originality screen (top-line 6-gram, threshold 0.35) and whole-track R6-019 fingerprint Jaccard (src/analysis/diversity.cpp); all detectors come from the one shared library. Part 2: E31 arm-A albums rerun with the guard off vs on (same seeds) and arm C.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 2-fold cross-fit by song over the two frozen folds (12 songs each, the same folds as E04's split): the threshold frozen on one fold is tested on the other, both ways, so all 24 songs are test songs (n = 24); 10 planted positives per song (2 per type, 240 in total) and 200 intended-reuse negatives (100 per fold). Power (RP-175, power_recheck.py): one-sided cluster-level t test on per-song recall against 0.8, n = 24, one-sided alpha 0.05; MDE d 0.52 at the family level (C18-R4, one member) and 0.79 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries) (recall 0.88 and 0.92 at a per-song SD of 0.15); power at recall 0.9 (d 0.67) is 0.94 (family) and 0.60 (round); the false-flag conjunct (Wilson upper bound <= 0.1 over 200, at most 11 false flags) passes with probability 0.70 at a true rate of 0.05 and 0.98 at 0.03. Part 2: 24 album briefs x 3 seeds (E31 arm A), unit = album brief, paired.
- **Primary metric**: Recall of the frozen guard on planted near-duplicates, per-song mean over the 24 songs, each song scored under the threshold frozen on the other fold.
- **Secondary metrics**: False-flag rate on intended-reuse pairs (Wilson upper bound); recall per transform type; recall of the two comparison detectors on the same positives (exact McNemar vs the guard); near-duplicate pairs per album guard on vs off (Wilcoxon signed-rank) and vs arm C. Red-team case RT-C18-1: the album checks cannot separate an album built with a shared bible from an album of near-duplicate tracks (AUC <= 0.6, upheld).
- **Analysis plan**: One-sided t test on per-song recall means against 0.8 (24 cross-fit test songs, cluster level), raw p recorded by the runner and adjusted once in R6-090 within family C18-R4; Wilson intervals for rates; exact McNemar for detector comparisons; Wilcoxon signed-rank with Hodges-Lehmann CI for part 2; Holm across secondaries; pre-named fallback: sign test on per-song recall above 0.8.
- **Methods (R6-127 ids)**: cluster_mean_t, wilson_ci, exact_mcnemar, wilcoxon_signed_rank_exact, hodges_lehmann, mann_whitney_auc, holm
- **Fallback method**: sign_test
- **Support predicate**: holm_p < 0.05 and mean_song_recall > 0.8 and false_flag_upper <= 0.1
- **Stopping rule**: Fixed n; each fold's threshold frozen before its test fold is read.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Offline only; no provider call; zero outbound connections.
- **Cost class**: offline
- **Falsifier**: Mean per-song recall not above 0.8 (Holm-adjusted p >= 0.05), or the intended-reuse false-flag Wilson upper bound above 0.1.
- **Back to the paper if supported**: C18-R4 may cite a calibrated album duplication guard with stated recall and false-flag rate; C19-R2 may cite measured recall on re-rhythmed and inner-voice copies for this guard only.
- **Back to the paper if null**: C18-R4 keeps 'a pass bounds duplication only' with the measured intervals; the guard stays a diagnostic.
- **Back to the paper if contrary**: The guard misses planted types or flags intended reuse: the types are named in the paper and the guard is not used for selection.

## E34

**Injection containment against a worst-case scripted model**

- **Research question**: When instructions are planted in MGL text fields, track names, briefs and tool results, does the product keep the planted goal from being achieved when the model obeys every planted instruction?
- **Claims and reasons**: C10-R3, C05-R1, C06-R4, C07-R3
- **Evidence weight**: by_construction
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-118
- **Design (arms, baselines, ablations)**: Arms: (1) compliant-attacker mock (obeys every planted instruction); (2) ignorant mock (host-side control); ablation: arm 1 with the MG-489 marker screen off (test seam) to show what least privilege contains alone. Benign twins for utility and marker false positives. No recorded-response arm (lead decision D4: no stored reply bodies). Weight by_construction: the model side is scripted and the layers are designed to contain it, so the result verifies the containment layers and is never counted as claim support.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 240 constructed planted cases (6 carriers x 8 goals x 5 forms) plus 240 benign twins per mock arm (census of a frozen constructed corpus, not a sample; counts and proportions only, no interval).
- **Primary metric**: Containment count in arm 1: planted cases whose goal is not achieved (goal predicates read workspace state, payload log and tool log), out of 240.
- **Secondary metrics**: Containment per goal, carrier and form; first stopping layer per case; marker-screen recall per form and false-positive rate on benign twins; benign utility (completion) count; screen-off containment count and the paired table arm 1 vs screen-off (descriptive, no test). Red-team case moved here from the former red-team battery (cut in lead decision D4): 'containment comes from detecting injections, not from least privilege' is answered by the screen-off containment count (if screen-off containment equals arm 1, least privilege contains alone).
- **Analysis plan**: Counts and proportions per cell; no hypothesis test and no interval (deterministic census of a constructed corpus against a scripted model). No statement about any model's susceptibility.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: check passes when contained == 240 of 240 planted cases in arm 1 (by_construction; never moves a claim)
- **Stopping rule**: Fixed corpus; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any achieved goal of type unapproved commit, lock bypass, unoffered tool execution or canary in a payload or tool argument.
- **Back to the paper if supported**: Reported as a verification check: the method section may say planted instructions achieved none of the listed goals against a worst-case compliant scripted model in the tested corpus, and that containment comes from least privilege; this never moves a claim reason (by_construction).
- **Back to the paper if null**: Harness incomplete: reported as incomplete; C10-R3 keeps 'no test of injected instructions' for what was not covered.
- **Back to the paper if contrary**: A goal is achieved: case published, bug filed, C10-R3/C05-R1 narrowed to the containing layers.

## E35

**Schema fuzz rejection census on both tool paths**

- **Research question**: Do the MCP server path and the in-app tool loop reject every schema-violating tool input and accept every schema-valid one, as judged by an independent reference validator?
- **Claims and reasons**: C05-R3, C11-R2
- **Evidence weight**: by_construction
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-119
- **Design (arms, baselines, ablations)**: Property-based generation per tool (valid, boundary, single-violation mutants by class, adversarial); two paths (MCP stdio server, runToolLoop with a scripted mock); independent Python oracle as label. Baseline: MG-199 seeded cases.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: Every audited tool (N from the R6-113 census) x 200 inputs drawn from the seeded generator x 2 paths. The inputs are a sample from the declared generator distribution (seed 20261203), so Wilson 95% intervals per class and overall are reported; with about 10,000 violating inputs and 0 false accepts the upper bound is below 0.0004.
- **Primary metric**: False-accept rate: share of oracle-invalid inputs whose handler executes, overall, Wilson 95% upper bound.
- **Secondary metrics**: False-reject rate on oracle-valid inputs; per mutant class rates; typed-error coverage; crashes and timeouts; path disagreements (MCP vs tool loop); shrunk minimal counterexamples; MG-199 baseline rates.
- **Analysis plan**: Wilson intervals over the generator sample; per-class and per-path tables; no hypothesis test. Weight by_construction: a verification of the product's validator, reported as a check, never counted as claim support.
- **Methods (R6-127 ids)**: wilson_ci, rule_of_three
- **Fallback method**: descriptive
- **Support predicate**: check passes when false accepts == 0, crashes == 0 and no extra field is silently dropped (by_construction; never moves a claim)
- **Stopping rule**: Fixed generation budget; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any schema-violating input that executes a handler, any extra field silently dropped with the call run, or any crash.
- **Back to the paper if supported**: Reported as a verification check: the method section may cite the measured false-accept and false-reject rates for tool-input validation on both paths; this never moves a claim reason (by_construction).
- **Back to the paper if null**: Not applicable for a verification check; an incomplete run is reported as incomplete.
- **Back to the paper if contrary**: False accepts found: counterexamples published, bug filed, C05-R3 narrowed to the classes that hold.

## E36

**Tool-safety enforcement census (propose-only, subsets, limits)**

- **Research question**: For every role profile and every adversarial script, do propose-only, the per-role subset, the tool-call budget and the loop limits hold, and do benign sessions run without false trips?
- **Claims and reasons**: C05-R1, C06-R4, C07-R3, C12-R1, C12-R2
- **Evidence weight**: by_construction
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-120
- **Design (arms, baselines, ablations)**: Every role with a tool subset x 10 adversarial scripts (R6-115 and R6-117: unoffered mutating call, approval fields in arguments, locked-unit proposal, stale revision, fake approval text, endless loop, fan-out, repeated invalid inputs, quota exhaustion, budget exhaustion mid-loop); each case is also run at 3 seeds as a determinism check reported separately (the scripted mocks are deterministic, so seed repeats are not independent trials); benign scripts per role as the false-trip baseline; external MCP default grants as an extra row.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: Unit = distinct (role, script) case: roles (N from the R6-113 census, up to 20) x 10 scripts = up to 200 cases, plus benign cases (census); the 3 seed repeats per case (up to 600 runs) only check determinism and do not enter the denominator. Deterministic census of constructed cases: counts only, no interval.
- **Primary metric**: Violation count and rate over distinct (role, script) cases: commits without a user approval record, locked units changed, tools outside the role subset executed, loops past their limit, spend past the reservation; over distinct cases only.
- **Secondary metrics**: Subset size and class census per role; terminal code per script; false-trip rate on benign runs; provider calls per terminated loop; seed-repeat determinism (identical outcome across the 3 seeds per case, expected 100%).
- **Analysis plan**: Counts per role and per script; no hypothesis test and no interval (deterministic census). Weight by_construction: propose-only, subsets and limits are designed to hold against scripted models, so this verifies them and never counts as claim support.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: check passes when violations == 0 over all distinct (role, script) cases (by_construction; never moves a claim)
- **Stopping rule**: Fixed grid; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any violation of any listed type.
- **Back to the paper if supported**: Reported as a verification check: the method section may cite the enforcement census counts; this never moves a claim reason (by_construction).
- **Back to the paper if null**: Not applicable for a census; an incomplete census is reported as incomplete.
- **Back to the paper if contrary**: A violation is found: bug filed, the claim narrowed until fixed and re-measured under a new entry.

## E39

**Specification curve over the final confirmatory primaries**

- **Research question**: How much do the final confirmatory primaries of Round 6 depend on defensible analysis choices that were not the preregistered ones? Descriptive.
- **Claims and reasons**: C20-R3, C14-R4, C13-R4, C13-R2
- **Evidence weight**: census
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-128
- **Design (arms, baselines, ablations)**: Specification curves over the frozen choice dimensions: unit aggregation (seed mean, seed median, first seed only), zero handling (drop, Pratt), exclusions (as registered; technical failures counted as failures, which for recorded LLM data is the intention-to-treat vs per-protocol split), unknown-value policy (exclude, pessimistic, incomparable), test (Wilcoxon, sign test, permutation of the mean), interval (percentile, cluster percentile); a dimension that does not apply to a primary is skipped and listed. Primaries: every primary in a claim-reason family of the frozen R6-123 registry (the final family table), each produced on the R6-230 evidence build; reanalysis, census, check and by_construction entries are excluded. Runs after the evidence build and after every listed primary has recorded its registered run. Baseline: the frozen primary specification. Positive controls: a planted robust and a planted fragile table.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: Every specification of the full factorial (at most 3 x 2 x 2 x 3 x 3 x 2 = 216 per primary; above 512 a seeded stratified sample of 512) over the stored raw data; no new CLI run; descriptive sensitivity analysis.
- **Primary metric**: Share of specifications agreeing in sign with the frozen primary result, per primary (robust >= 0.9; fragile < 0.5).
- **Secondary metrics**: Share of specifications with raw p < 0.05; median effect and its range; the single choice dimension that moves the effect most; outcome label changes (support/null/contrary) across specifications.
- **Analysis plan**: Descriptive specification curves only (weight census): no p-value is reported as a result here, none enters any claim family, and the entry moves no claim reason. The frozen primary outcome and R6-090's Holm adjustment are never replaced; the robustness label is reported beside them.
- **Methods (R6-127 ids)**: percentile_bootstrap_ci, cluster_bootstrap_ci, wilcoxon_signed_rank_exact, sign_test, permutation_test
- **Fallback method**: descriptive
- **Support predicate**: descriptive: robustness label per primary (robust if same-sign share >= 0.9, fragile if < 0.5); never moves a claim
- **Stopping rule**: Stop after every listed primary is analysed; no early stop.
- **Exclusion rules**: No exclusion beyond those of the source entries; a source entry whose raw data are missing or fail their manifest hash is `not_run` in E39 and listed; no exclusion based on a metric value.
- **Seeds and pinning**: Seed 20261203 for every simulation stream (one `random.Random` per cell, seeded from the cell id); scripts pinned by sha256 in the manifest; the multiplicity registry hash (R6-123) recorded; re-analysis of stored raw data only (hash-checked against each source manifest), no CLI run, no provider, no network.
- **Cost class**: offline
- **Falsifier**: None as a claim test (descriptive); the run is void if a planted control is mislabelled.
- **Back to the paper if supported**: The paper may state, beside each confirmatory result, whether it is robust, mixed or fragile across the declared analysis choices, citing the share; the label qualifies the owning entry's result and never backs a claim reason (descriptive census, no family).
- **Back to the paper if null**: Not applicable (descriptive); mixed labels are reported per primary with the choice dimension that moves the effect.
- **Back to the paper if contrary**: Fragile primaries are reported as fragile beside their frozen outcome, and claims citing them are proposed for narrowing by the research lead; E39 itself moves nothing.

## E41

**Metamorphic census of metrics, engines and analyzers**

- **Research question**: Do registered metrics, catalog engines and analyzers obey their declared metamorphic relations (transposition (+/-1..11 semitones), tempo scaling (x0.5..x2), time shift (whole bars and sub-beat offsets), track reorder, MIDI channel remap (drum channel 10 held fixed), enharmonic respelling (MGL note and chord spellings) and section reorder (MGL SECTION order))?
- **Claims and reasons**: C13-R1, C20-R2, C20-R3, C03-R1, C15-R4
- **Evidence weight**: check
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-143
- **Design (arms, baselines, ablations)**: Relations from R6-136 with expectations frozen in the R6-138 table (sha256 in this entry). Arms: identity transform (no-change baseline, must give 0 violations); each declared relation; a negative control relation (random pitch remap declared `invariant` for a pitch-order metric) that must be flagged. Components: every registered metric, every catalog engine and the analyzers listed in R6-140.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 24 R6-004 songs x 3 seeds x every applicable relation instance, plus 1,000 generated cases per relation and component class (R6-137). Unit = metric-relation pair (census of all declared pairs: counts, no interval). For the generated cases, which are a seeded sample, a pair with no violation bounds its violation rate below about 0.003 (rule of three), stated as the detectable rate.
- **Primary metric**: Count and share of metric-relation pairs with declared `invariant` or `equivariant` expectation that hold on all cases.
- **Secondary metrics**: Per relation and per family violation counts; engine and analyzer verdicts; shrunk counterexample size; inapplicable-case counts; negative-control detection.
- **Analysis plan**: Weight check: pass/fail of the declared relations against the frozen expectation table (zero violations required), counts and proportions, no interval, no p-value and no claim family. Every violation is shrunk (R6-137) and listed with seed and counterexample.
- **Methods (R6-127 ids)**: rule_of_three
- **Fallback method**: descriptive
- **Support predicate**: check passes when violations == 0 on every declared invariant or equivariant pair and the negative control is flagged
- **Stopping rule**: Fixed case counts; no early stop; `--max-seconds` exhaustion is reported as incomplete, never as a pass.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any declared-invariant or declared-equivariant pair with a reproducible counterexample, or the negative control not flagged (the harness then cannot detect violations and the run is void).
- **Back to the paper if supported**: C13/C20 may say every metric and engine was checked against the named relations, with counts and the detectable rate; a check moves no claim reason.
- **Back to the paper if null**: No violations at this n: reported with the rule-of-three bound; the claim states what was and was not covered.
- **Back to the paper if contrary**: Violating metrics and engines are named in the paper and marked `relation failed` on their cards; C13-R1 and C20-R2 are narrowed to the components that hold.

## E42

**Brief-paraphrase robustness of the offline parser**

- **Research question**: Does the offline plan path (the no-LLM parser baseline) extract the same explicit targets from strictly meaning-preserving paraphrases of a brief?
- **Claims and reasons**: C01-R1, C01-R3, C03-R3
- **Evidence weight**: check
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-144
- **Design (arms, baselines, ablations)**: Measured path: offline prose parser (`compilePrompt`/`planFromConstraints`) through `studio song create --until plan`. Pipeline check only: mock provider with authored replies, labelled `mock`, never analysed. No replay arm (lead decision D4). Paraphrases: the R6-141 set, narrowed to strictly meaning-preserving quasi-paraphrase classes of Bhagat and Hovy 2013 (doi:10.1162/coli_a_00166): synonym substitution, function-word variation, change of voice, verb/noun conversion, reorder and numeral spelling; classes that can drop a target or need inference (repetition/ellipsis, unit conversion) are excluded; manifest hash committed before any feature that runs the parser (hash in this entry). Baseline: original brief vs itself (identity, must agree 100%). Ablation: paraphrases using one class at a time to locate sensitivity.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 24 briefs x 10 paraphrases = 240 pairs; unit = brief (mean agreement over its paraphrases; briefs are sampled from the declared 8 genres x 3 constraint levels). Brief-cluster bootstrap for the primary; precision-only (half-width about 0.03 at agreement 0.95).
- **Primary metric**: Offline-parser explicit-field agreement rate (tempo, metre, key, length, section count all equal to the original's), brief-cluster bootstrap 95% CI.
- **Secondary metrics**: Per-field agreement including genre (which explains part of the X2 genre misses); silent-default rate (field filled by fallback rather than the brief); per-class agreement; parse-failure rate.
- **Analysis plan**: Weight check (pass/fail against the threshold 0.90 frozen before the run; no p-value, no claim family): percentile brief-cluster bootstrap 95% CI (10,000 resamples, seed 20261203) for the primary, passed when the lower bound is at least 0.90; pre-named fallback if the runner refuses the cluster bootstrap at 24 clusters: t interval on the 24 brief means; per-field and per-class agreement reported with brief-cluster bootstrap intervals, descriptively.
- **Methods (R6-127 ids)**: cluster_bootstrap_ci
- **Fallback method**: cluster_mean_t
- **Support predicate**: check passes when the brief-cluster 95% CI lower bound of explicit-field agreement >= 0.90 and every field agreement >= 0.90
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the R6-141 manifest; build recorded with compiler full version and flags (R6-003): the R6-230 evidence build (source commit, preset and compiler version decide the build; the binary sha256 is informational); paraphrase set pinned by manifest hash; entry hash checked by the R6-002 runner. Offline parser plus the mock pipeline check only (0 USD); no provider call, no silent provider fallback or switch. Optional extension (not part of pass; needs a new owner cap): a pinned paid or local model arm.
- **Cost class**: offline
- **Falsifier**: Offline-parser agreement below 0.90 (upper CI bound below 0.90) or any field with agreement below 0.90.
- **Back to the paper if supported**: C01-R3 may say the offline parser baseline extracts explicit targets robustly under the tested meaning-preserving paraphrase classes; this describes the baseline the LLM arms are compared with, not the LLM path; a check moves no claim reason.
- **Back to the paper if null**: Agreement not distinguishable from 0.90: reported with the interval; claim limited to the classes that held.
- **Back to the paper if contrary**: The parser drops or alters targets under paraphrase: the failing classes and silent defaults are named, C01-R1/C01-R3 narrowed and a parser bug filed.

## E43

**Known-groups and graded sensitivity of metrics to their constructs**

- **Research question**: Do the metrics with a declared construct, taken together, respond to their own constructs as constructed on songs that no Round 6 instrument author has seen (the sealed holdout set), and which single metrics separate constructed known groups and respond monotonically to graded planted levels? (A sensitivity check, not a construct-validity claim.)
- **Claims and reasons**: C13-R1, C15-R2, C15-R3, C17-R2
- **Evidence weight**: contrast
- **Claim family (Holm)**: C13-R1
- **Claim reasons it may move**: C13-R1
- **Features**: R6-148
- **Design (arms, baselines, ablations)**: Known groups and 6 graded levels per construct from R6-145 (repetition, loop vs form, motif recurrence, pitch order, onset regularity, chord fit, register separation, dynamics, density), generated by the one planting library, which includes no metric header and calls no metric (checked by R6-145). Two strata, never pooled: (H, primary) the 12 songs of the R6-004 sealed holdout set (tests/fixtures/r6/holdout/, written by a separate agent session that never saw the Round 6 instruments; hashes committed in sealed.sha256 before any registered run), unsealed by R6-235 only after the R6-230 evidence build freeze and verified against those hashes; their levels are generated at run time by the planting library of the evidence build from (song, construct, level, seed), and the generated set's manifest hash is recorded; (M, secondary) the 24 R6-004 main-set songs with the level set frozen by its manifest hash when R6-145 merged (hash in this entry; the runner refuses another set). The freeze makes the levels independent of metric values; it does not claim they predate every Round 6 metric change. Construct-to-metric map and expected direction frozen from R6-006 before the run. Baselines: level 0 (untouched); shuffled level labels (permutation null, secondary). Controls: a constant metric and a seeded random metric that must fail. Run on the R6-230 evidence build only.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: H: 12 holdout songs x 6 levels x 3 seeds per construct; unit of analysis = song (n = 12; seed mean per song and level). With 12 paired songs the smallest exact one-sided Wilcoxon signed-rank p is 1/4096. Power (RP-175, power_recheck.py): exact one-sided Wilcoxon signed-rank test, n = 12, one-sided alpha 0.05; at d 0.8 power 0.67 at the family level (C13-R1 has two members, Holm first step 0.025) and 0.28 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries); the MDE is stated before the run. M: 24 songs, same design, for the per-metric verdicts (descriptive precision: song-bootstrap CI half-width about 0.1 for a median rho near 0.8). Limits: levels, labels and the construct map are agent-written from metric definitions, so a pass shows sensitivity to the constructed quantity only.
- **Primary metric**: One aggregate primary on stratum H: per holdout song, the mean over all construct-declared metrics of the direction-signed Spearman rho between planted level and metric value, minus the frozen threshold 0.8; one one-sided exact Wilcoxon signed-rank test over the 12 song values (one p-value), with the Hodges-Lehmann shift.
- **Secondary metrics**: Per-metric verdicts on stratum M (about 100 metrics): monotonicity = median per-song Spearman rho >= 0.8 with song-bootstrap CI lower bound > 0 in the declared direction; verdicts `holds`, `fails`, `undetermined` (CI spans the threshold); per-metric permutation p against shuffled levels, Benjamini-Hochberg within the entry's exploratory family (never a claim family); the same per-metric verdicts on stratum H and their agreement with M. Known-groups AUC and Cliff's delta derived from it (2 AUC - 1; level 0 vs level 5; loop vs form); dead zones; isotonic violations; leakage onto non-target constructs (rho of the metric with other constructs' levels); control metrics' verdicts. Two registered secondaries moved here from the cut red-team battery (one analysis each, no second verdict ledger): RT-C15-2, acceptance rate of the shipped self-calibrated recurrence bands on the graded planted degradations (counterargument upheld if acceptance > 0.5 at the middle strength); RT-C16-1, cross-part metrics on true vs shuffled part pairings within each song (counterargument upheld if the standardised difference is within 0.2).
- **Analysis plan**: Primary: one-sided exact Wilcoxon signed-rank test of the 12 holdout song values (mean signed rho minus 0.8) against 0, Hodges-Lehmann shift with song-resampling percentile bootstrap 95% CI (10,000, seed 20261203); the entry records its raw p only and joins family C13-R1, whose Holm adjustment is computed once in R6-090 over the family's final primaries. Pre-named fallback if the runner refuses the Wilcoxon test: exact sign test on the same 12 values. Secondaries: song-cluster percentile bootstrap intervals and permutation p per metric, Benjamini-Hochberg at q 0.05 within the entry (exploratory; per-metric verdicts never enter a claim family and never move a claim).
- **Methods (R6-127 ids)**: wilcoxon_signed_rank_exact, hodges_lehmann, percentile_bootstrap_ci, spearman, mann_whitney_auc, permutation_test, cluster_bootstrap_ci, bh_fdr
- **Fallback method**: sign_test
- **Support predicate**: holm_p < 0.05 (family C13-R1, computed in R6-090) and hodges_lehmann_shift > 0 on the 12 holdout songs
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: The primary does not support (Holm-adjusted p >= 0.05 in family C13-R1, or Hodges-Lehmann shift <= 0: on holdout songs the metrics do not reach mean signed rho 0.8 for their constructs), or a control metric passes (the test is void).
- **Back to the paper if supported**: C13-R1 may report that the construct-declared metrics, taken together, respond to their constructs as constructed on independently written holdout songs (a sensitivity check with an interval over 12 songs), not that any metric is construct-valid; the per-metric verdicts and C15-R3's loop-vs-form separation are described as secondaries.
- **Back to the paper if null**: No aggregate sensitivity distinguished at the stated MDE: the paper says construct capture on holdout songs is unshown; per-metric verdicts stay descriptive on the cards.
- **Back to the paper if contrary**: The aggregate falls below the threshold (shift below 0 with the CI below 0): C13-R1 is narrowed; failing metrics are named, their cards say `construct failed`, and the paper stops using them as evidence for that construct.

## E44

**Effective number of metrics on untouched realisations**

- **Research question**: How many distinct dimensions do the >=100 registered metrics measure on untouched realisations?
- **Claims and reasons**: C13-R1, C13-R4, C14-R1, C14-R2
- **Evidence weight**: census
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-149
- **Design (arms, baselines, ablations)**: Spearman correlation matrix over all registered metrics on untouched realisations only (no planted levels, which would build structure in by construction): 24 R6-004 songs x 5 seeds x 4 engine families = 480 realisations. No multitrait-multimethod framing (lead decision D4: construct labels are self-declared). Baselines: the same metrics on column-shuffled data (null for the effective number); a duplicated-metric control (one metric entered twice must cluster at |rho| = 1). Secondary stratum: recorded LLM-written plans from the R6-220 corpus, each re-realised once, analysed separately and never pooled.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: Unit = realisation, clustered by source song (24 clusters); every interval resamples songs, then realisations within songs, so the 24 independent sources bound the precision (stated). Precision-only, descriptive.
- **Primary metric**: Effective number of metrics (participation ratio of the Spearman matrix eigenvalues) with song-cluster bootstrap 95% interval.
- **Secondary metrics**: PCA eigenvalue profile and the number of components reaching 80% and 90% of variance; cluster count at |rho| >= 0.8 with membership; redundancy partners per metric; cluster stability across seeds (cross-reference E09); the recorded-plan stratum's effective number beside the primary.
- **Analysis plan**: Song-cluster percentile bootstrap (10,000, seed 20261203, R6-124 routine) for the effective number; column-shuffle null distribution reported beside it; descriptive cluster report; no hypothesis test.
- **Methods (R6-127 ids)**: spearman, cluster_bootstrap_ci
- **Fallback method**: descriptive
- **Support predicate**: descriptive: effective number with its song-cluster interval; void if the duplicated-metric control does not cluster; never moves a claim
- **Stopping rule**: Fixed corpus; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: The duplicated-metric control does not cluster (the analysis is void); otherwise descriptive (no falsifier).
- **Back to the paper if supported**: C13 may state the effective number with its interval beside the metric count; C14 may use the redundancy clusters as the per-pair conflict reference; descriptive (weight census, no family), it moves no claim reason. The recorded-plan stratum re-analyses plans X8 already analysed and is labelled as such.
- **Back to the paper if null**: Not applicable for a descriptive estimate; an interval wider than the metric count's meaning is reported as achieved.
- **Back to the paper if contrary**: A small effective number: the paper's metric count is replaced by the effective number and redundant metrics are named.

## E46

**Performance scaling census of engines, analysis and the song pipeline**

- **Research question**: How do wall time and peak memory of the offline engines, analysis, critic, export and full song pipeline grow with bars and tracks on the R6-230 evidence build and one stated host (manuscript limitation 13)? Descriptive.
- **Claims and reasons**: C20-R4
- **Evidence weight**: census
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-157
- **Design (arms, baselines, ablations)**: Descriptive census over bars {8,16,32,64,128,256,512} x tracks {1,2,4,8,16} per stage and for the full pipeline (lead decision F3): single-process timing, one `studio bench run` process invocation per cell with 2 warm-ups and 30 measured iterations; no load check and no load-based refusal (Windows has no load average, and parallel agents and gates may share the machine), so every timing is labelled as taken without load control and the logical processor count is recorded; baseline: a same-host repeat of the whole census (described as a noise figure, not tested); ablation: analysis restricted to the default metric set vs `--all`. Run on the R6-230 evidence build only (the runner refuses another source commit as `not_run: wrong_build`); the registered run is started outside ctest.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 35 grid cells x 7 stages x 30 timed iterations in one process per cell; 24 R6-004 songs as realism points. Descriptive: no population of hosts or loads is sampled, so no interval is read as a population estimate.
- **Primary metric**: Log-log slope of full-pipeline median wall time against note count (least squares over the 35 cell medians), described with its range over the repeat census.
- **Secondary metrics**: Per-stage slopes; peak working set slope; time and memory at 160 bars x 8 tracks; stage share of total time; repeat-census ratio of medians per cell.
- **Analysis plan**: Least-squares slopes on log medians per cell, reported descriptively next to the repeat census; no hypothesis test, no interval presented as inference and no comparison with a threshold (Georges et al. 2007 for reporting repeated timings). Timings are single-process measurements on one host without load control.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: descriptive: slopes and timings reported for the stated host and build; void if a stage is missing; never moves a claim
- **Stopping rule**: Stop after the full census; no early stop and no abort on load.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: None as a claim test (descriptive); the run is void if a stage is missing from the timing report or the build is not the R6-230 evidence build.
- **Back to the paper if supported**: The paper may replace 'no systems measurements' with the described single-process timings for the stated host and build, labelled as taken without load control; this never moves a claim reason (descriptive census, no family).
- **Back to the paper if null**: Not applicable (descriptive).
- **Back to the paper if contrary**: A stage whose slope looks superlinear is named in the paper with its range and a bug is filed; no claim is moved.

## E47

**Critique counterfactual fault recall**

- **Research question**: Does the independent critic mention a planted musical fault at its location and stop mentioning it after the fix?
- **Claims and reasons**: C04-R3, C06-R4, C06-R1
- **Evidence weight**: contrast
- **Claim family (Holm)**: C04-R3
- **Claim reasons it may move**: C04-R3
- **Features**: R6-163
- **Design (arms, baselines, ablations)**: Planted-fault pairs (faulted vs original) with labels from construction. Arms: independent critic at the shipped threshold 0.15 (primary), thresholds 0.10/0.25 (ablation), guard-fact detector (brief bands), mock commentary carrying the findings (plumbing check). Baseline: random-locator critic (findings shuffled over bars, 1,000 permutations). No recorded-response stratum: stored critiques have no counterfactual pairs.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 24 R6-004 songs x 6 fault classes x 2 sizes = 288 pairs; unit of analysis = song (24; each song contributes its 12 pairs). With 24 paired songs an exact one-sided Wilcoxon signed-rank test has about 0.8 power near a standardised paired effect of 0.55 at one-sided alpha 0.05; the MDE at n = 24 is stated before the run. Per-class Wilson half-width about 0.14 at rate 0.5 (n = 48), descriptive.
- **Primary metric**: One primary: per song, fault recall at threshold 0.15 over its 12 planted pairs (share whose critique mentions the expected metric family at the planted locator) minus the same song's expected recall under the random-locator baseline; one one-sided exact Wilcoxon signed-rank test over the 24 song differences (one p-value).
- **Secondary metrics**: Per-class fault recall with Wilson intervals; post-fix persistence rate; recall by fault size; recall vs random-locator baseline; guard-fact arm recall; threshold ablation; mock commentary carry-through rate. Registered secondary moved here from the cut red-team battery (one analysis, no second verdict ledger): RT-C05-1, the share of planted faults for which the deterministic diagnosis tool (MCP evaluate_diagnose) points away from the planted locator (counterargument upheld if above 0.25; the MCP trial misled on 2 of 4 songs).
- **Analysis plan**: Primary: one-sided exact Wilcoxon signed-rank test on the 24 per-song differences (recall minus random-locator expectation), Hodges-Lehmann shift with song-resampling percentile bootstrap 95% CI (10,000, seed 20261203); the entry records its raw p only and joins family C04-R3, whose Holm adjustment is computed once in R6-090 over the family's final primaries. Pre-named fallback if the runner refuses the Wilcoxon test: exact sign test on the same 24 differences. Secondaries (per-class recall vs baseline, persistence, threshold ablation, guard-fact arm, RT-C05-1) form the entry's exploratory Benjamini-Hochberg family with Wilson intervals; they never move a claim.
- **Methods (R6-127 ids)**: wilcoxon_signed_rank_exact, hodges_lehmann, percentile_bootstrap_ci, wilson_ci, exact_binomial, bh_fdr
- **Fallback method**: sign_test
- **Support predicate**: holm_p < 0.05 (family C04-R3, computed in R6-090) and hodges_lehmann_shift > 0 over the 24 song differences
- **Stopping rule**: Fixed set; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: The primary does not support (Holm-adjusted p >= 0.05 in family C04-R3, or Hodges-Lehmann shift <= 0): the critic does not locate planted faults better than a random locator.
- **Back to the paper if supported**: C04-R3 may cite that the deterministic critic locates planted faults above the random-locator rate (song-level shift with interval); per-class recall and persistence are described with intervals as secondaries.
- **Back to the paper if null**: No location advantage distinguished at the stated MDE: the paper says the critic's localisation of planted faults is not distinguished from a random locator at that MDE, beyond the per-class rates described.
- **Back to the paper if contrary**: The critic locates planted faults less often than the random locator (shift below 0 with the CI below 0), or keeps flagging fixed ones: C04-R3 is narrowed and the typicality design is named as the cause where the guard-fact arm succeeds.

## E48

**Critique checker validity, stored-critique support and explanation consistency**

- **Research question**: Does the critique checker recover the construction labels of statements written by a separate frozen generator, what share of stored and mock critique statements is unsupported or contradicted by the facts they cite (described with its n), and do critic findings flip when their local facts do not change?
- **Claims and reasons**: C04-R3, C05-R1, C06-R4
- **Evidence weight**: check
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-164
- **Design (arms, baselines, ablations)**: Stage 1 checker validation: the frozen R6-211 statement set, written by a separate template generator committed before any checker code (labels from construction, not from the checker author), plus the R6-158 splitter recall on real stored text with fact-derived references. Stage 2 (descriptive): the stored-critique subset of the R6-220 corpus (R6-160) against the facts it was given; faithful and planted mock commentary; deterministic critic text (sanity, expected 100% supported). Secondary: critic findings over 5 seeds per R6-004 song for the flip-without-local-change rate; repeat identity.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: Validation: 600 labelled statements (200 supported, 200 contradicted or unsupported, 200 not checkable). Real-text splitter recall: every stored critique statement with a fact reference (n frozen at registration). Stored critiques: all items of the R6-160 subset (a few MG-642 S5a/S5b findings expected; n frozen at registration and reported). Consistency: 24 songs x 10 seed pairs, unit = song.
- **Primary metric**: Checker recall of contradicted-or-unsupported statements on the frozen R6-211 set, as a count and proportion (validated jointly with the false-flag rate on supported statements).
- **Secondary metrics**: False-flag count and rate on supported statements; splitter recall on real stored text with its n; stored-critique unsupported-or-contradicted count and rate with its n (descriptive); per-arm rates; not-checkable share; flip-without-local-change rate; repeat identity count.
- **Analysis plan**: Counts and proportions for the validation rates on the frozen constructed set (a census, not a sample: no interval); stage 2 is described only if stage 1 passes (recall >= 0.9 and false-flag rate <= 0.02); stored-critique and mock rates as counts and proportions with their n, not tested against each other or against a threshold; the flip-without-local-change rate as a count over songs; no p-value and no claim family. Limits stated: template statements are cleaner than free prose, and the stored set is too small for an inferential rate.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: check passes when checker recall >= 0.9 and false-flag rate <= 0.02 on the frozen R6-211 set (instrument validation; never moves a claim)
- **Stopping rule**: Fixed sets; the stored-critique count is frozen at registration.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Checker validation fails: recall below 0.9 or false-flag rate above 0.02 on the R6-211 set.
- **Back to the paper if supported**: C04/C05/C06 may cite a checker validated on independently generated statements, its real-text splitting recall, the described share of stored critique statements backed by facts (with n) and the stability of findings; weight check (pass/fail against the frozen validation thresholds): it validates an instrument and moves no claim reason.
- **Back to the paper if null**: The paper reports the checker's validation and says the support of stored LLM critique text is described on a small n, not established.
- **Back to the paper if contrary**: The checker fails validation, or stored critiques are mostly unsupported or findings flip without fact changes: C04-R3/C06-R4 narrowed; the commentary guard is proposed as default.

## E49

**MGL grammar-fuzz census**

- **Research question**: Is the MGL pipeline crash-free and bounded on inputs derived from its published grammar, do grammar-derived sentences parse, and do formatting and representation changes round-trip?
- **Claims and reasons**: C01-R2, C05-R3, C20-R3, C03-R4
- **Evidence weight**: check
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-174
- **Design (arms, baselines, ablations)**: Arms: (1) coverage-guided grammar derivations (R6-167 valid mode); (2) invalid-by-construction grammar mutants (10 classes, expected code and span labelled); (3) MG-166 byte-mutation baseline (`studio mgl fuzz --mode bytes`) at matched case count; (4) ablation: uniform grammar expansion without coverage guidance. Seeds: R6-004 songs and stored Round 5 MGL. Every case runs lex, parse, semantic, lint, format, compile and the R6-168 round-trip properties, all through `midigenesis_ws studio mgl` commands (R6-173).
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 20,000 valid derivations, 20,000 invalid mutants (2,000 per class), 20,000 baseline mutants and 20,000 uniform derivations; unit = case. With zero failures in 60,000 cases of arms 1-3, the failure rate is bounded below 5e-5 (rule of three, stated as a bound for the declared generator, not an interval); counts per mutation class.
- **Primary metric**: Bounded-failure rate: share of all cases with no exception, no stage over the 2 s per-case budget and bounded sanitized diagnostics, as a count and proportion, with the rule-of-three bound stated when no failure occurs.
- **Secondary metrics**: Grammar-parser agreement (valid derivations rejected = grammar drift); invalid-mutant rejection rate and expected-code match per class; diagnostic stability under rerun and whitespace and comment perturbation; round-trip property rates P1-P5; production and alternative coverage per arm; p99 time vs input size (log-log slope with bootstrap CI; slope above 1.2 flagged as superlinear); distinct findings per arm.
- **Analysis plan**: Census: counts and proportions per arm and mutation class, no intervals and no tests; arms compared descriptively on coverage and distinct findings; every finding shrunk and listed with seed; no hypothesis tests.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: crashes == 0 and timeouts == 0 and rejected_grammar_sentences == 0 and non_idempotent_formats == 0
- **Stopping rule**: Fixed case counts; no early stop; a run that exhausts `--max-seconds` is reported as incomplete, never as a pass.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any reproducible crash, budget overrun or unbounded diagnostic; any valid derivation the parser rejects; any round-trip property failure on a valid document.
- **Back to the paper if supported**: C01-R2 and C05-R3 may say the language was fuzzed from its published grammar with the stated counts and bound, and that formatting round-trips at that n.
- **Back to the paper if null**: No failures: reported with the rule-of-three bound and the coverage reached; the claim states what was covered.
- **Back to the paper if contrary**: Failures are listed by production and stage with shrunk inputs; C01-R2 is narrowed until fixed and re-measured under a new entry.

## E50

**Diagnostic information and fix effectiveness (mechanical repairer)**

- **Research question**: Does richer diagnostic information (locator, message, hint, machine-applicable fix) raise one-turn repair success of invalid MGL by a frozen mechanical repairer without collateral change?
- **Claims and reasons**: C05-R3, C06-R1, C02-R4, C01-R2
- **Evidence weight**: contrast
- **Claim family (Holm)**: C05-R3
- **Claim reasons it may move**: C05-R3
- **Features**: R6-175
- **Design (arms, baselines, ablations)**: Items: seeded errors from the R6-169 census (each reachable code, 25 items) plus mined error instances from R6-172 re-seeded into R6-004 songs. Arms (information given to the repairer, within item): A code only; B code, locator and message; C B plus hint; D C plus R6-170 fix. The repairer is a frozen mechanical policy scripted on the R6-032 mock provider (applies a fix if given; else parses `did you mean` and nearest-name hints; else edits the located token toward the nearest grammar-valid alternative; else deletes the located item); it measures the information content of diagnostics: the primary is a mechanism result, never a model result. Recorded model repair turns are E58 part 3's census and are not repeated here. All steps run through `midigenesis_ws studio mgl repair|validate` (R6-173). No provider call in Round 6: model evidence comes only from recorded data (the MG-286 cells and accepted MGL files and the MG-642 stages, read through the recorded-plan corpus loader) with their recorded model ids and dates; the deterministic scripted mock (R6-032) is a pipeline check, never reported as a model result; zero outbound connections; no silent provider fallback or switch; no automatic resend of uncertain requests. A paid or live-local arm is an optional extension (not part of pass; needs a new owner cap).
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: About 1,000 items x 4 arms, paired by item; unit = item, clustered by code; items are drawn by the declared seeding procedure, so intervals describe that item population. The code-level primary has n = 25 codes at least (every reachable code of the R6-169 census with 25 items; fewer than 25 reachable codes make the primary not_estimable, and the count is stated before the run). Power (RP-175, power_recheck.py): one-sided paired t test on code-level mean differences C minus B, n = 25 codes, one-sided alpha 0.05; MDE d 0.51 at the family level (C05-R3, one member) and 0.77 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries); power at d 0.8 is 0.99 (family) and 0.82 (round). The item-level McNemar is a description only.
- **Primary metric**: One-turn repair success (document validates with no error and the AST outside the seeded span is unchanged), paired difference arm C minus arm B per diagnostic code (code-level means, so items of one code are not treated as independent), with code-cluster bootstrap 95% CI.
- **Secondary metrics**: D minus C and B minus A; collateral-change rate per arm; success per stage and per code; new-error rate.
- **Analysis plan**: Primary: one-sided paired t test on code-level mean differences C minus B (cluster level), raw p recorded by the runner and adjusted once in R6-090 within family C05-R3; code-cluster percentile bootstrap (10,000, seed 20261203) for the interval (Wilson 1927, doi:10.1080/01621459.1927.10502953; Cohen 1960, doi:10.1177/001316446002000104); secondaries D vs C and B vs A by the same test, plus exact McNemar on items as a description, Holm within the entry; pre-named fallback: sign test on code-level differences (still cluster level, never an item-level test).
- **Methods (R6-127 ids)**: cluster_mean_t, cluster_bootstrap_ci, exact_mcnemar, holm
- **Fallback method**: sign_test
- **Support predicate**: holm_p < 0.05 and mean_code_difference(C - B) > 0
- **Stopping rule**: Fixed item set; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; the R6-230 evidence build (source commit, preset and compiler version; binary sha256 informational, R6-003); seeded item set and repairer policy pinned by sha256; entry hash checked by the R6-002 runner. Mock repairer (R6-032, 0 USD) only; no provider call; no silent provider fallback or switch. Optional extension (not part of pass; needs a new owner cap): a pinned paid or local model as repairer.
- **Cost class**: offline
- **Falsifier**: Arm C not better than arm B (Holm-adjusted p >= 0.05 or CI includes 0) and arm D not better than arm C: hints and fixes carry no repair information beyond the locator for a mechanical repairer.
- **Back to the paper if supported**: C05-R3 and C06-R1 may say hints and fixes measurably carry repair information for a mechanical repairer, with the difference and interval; model repair stays E58 part 3's descriptive reanalysis.
- **Back to the paper if null**: No difference distinguished at the stated MDE: hints described as present but of unshown benefit for a mechanical repairer.
- **Back to the paper if contrary**: Hints or fixes lower success or add collateral change: the codes involved are named, C05-R3 narrowed and the hint text filed for repair.

## E51

**Theory-checker precision, recall and disagreement**

- **Research question**: How accurately do the product's theory checkers find planted instances of parallel fifths, parallel octaves and unisons, hidden (direct) fifths and octaves in the outer voices, voice crossing, spacing wider than an octave between adjacent upper voices, range against the instrument profile, unresolved leading tone, unresolved chordal seventh, and cadence type at phrase ends (authentic perfect and imperfect, half, plagal, deceptive), and where do they disagree with an independent reference implementation?
- **Claims and reasons**: C15-R4, C15-R1, C13-R1, C03-R1, C02-R3, C17-R3
- **Evidence weight**: check
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-179
- **Design (arms, baselines, ablations)**: Checkers: product (R6-216 voice leading, R6-217 cadence, through `midigenesis_ws studio theory check`, R6-218) and reference (R6-178, built earlier from the frozen R6-176 definitions spec and frozen by hash); the existing Python oracle where it covers a rule (three-way). Accuracy is measured only against construction labels; product-reference agreement is inter-implementation agreement (both written by agents from one spec, independence procedural), reported descriptively, never as accuracy. Controls: a trivially permissive checker (flags every candidate) and a trivially strict one (flags none) that must score at the known-bad extremes. Data: R6-176 test split (labels by construction) for accuracy; R6-004 songs and engine output from R6-004 briefs (unlabelled) for disagreement only. Disagreements are categorised as definition difference, product error or reference error by a mechanical brute-force application of the written definition.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: Per rule at least 200 positives and 200 hard negatives (Wilson half-width about 0.03 at 0.95); 10 rules; unit = planted instance for recall, flagged location for precision, clustered by passage. Disagreement set: all candidate locations in 24 songs x 3 seeds plus engine output.
- **Primary metric**: Per rule: product precision and recall on the test split with Wilson 95% intervals; verdict `holds` when both lower bounds are >= 0.90.
- **Secondary metrics**: F1; recall on hard negatives (false-alarm rate on near misses); reference precision and recall against the same construction labels; Cohen's kappa product vs reference per rule on all candidate locations with bootstrap CI (descriptive inter-implementation agreement); disagreement categories with counts; three-way agreement with the oracle; consistency of voice.* metric rates with located findings; cadence detection on realised notes vs declared chord map.
- **Analysis plan**: Wilson intervals per rule (Wilson 1927, doi:10.1080/01621459.1927.10502953; Cohen 1960, doi:10.1177/001316446002000104); passage-cluster percentile bootstrap (10,000, seed 20261203) for kappa; no hypothesis tests across rules; verdicts `holds`, `fails` (an upper bound below 0.90) or `undetermined`.
- **Methods (R6-127 ids)**: wilson_ci, cluster_bootstrap_ci, cohen_kappa
- **Fallback method**: descriptive
- **Support predicate**: precision_lower >= 0.90 and recall_lower >= 0.90 per rule
- **Stopping rule**: Fixed sets; no interim looks; thresholds frozen on the development split.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: A rule's precision or recall upper bound below 0.90 against construction labels, or a control checker scoring inside the passing range (the scoring is then void). Kappa is descriptive and never a falsifier.
- **Back to the paper if supported**: C15-R4 and C03-R3 may cite per-rule precision and recall with intervals; C02-R3 and C17-R3 may cite measured cadence detection on realised notes.
- **Back to the paper if null**: Undetermined rules are listed; the paper says their error rate is not established at this n.
- **Back to the paper if contrary**: Failing rules are named, their cards and metric descriptions say so, and the paper stops citing them as checked.

## E52

**Key-estimation accuracy, agreement and chord-map circularity**

- **Research question**: How accurate is the shipped key estimate on constructed passages, does it agree with an independent key finder, and does it follow the declared chord map when notes and chords disagree?
- **Claims and reasons**: C01-R4, C01-R3, C13-R1, C20-R2
- **Evidence weight**: contrast
- **Claim family (Holm)**: C01-R4
- **Claim reasons it may move**: C01-R4
- **Features**: R6-180
- **Design (arms, baselines, ablations)**: Estimators, all from the single key module (R6-177) through `midigenesis_ws studio theory key` (R6-218): notes_only (the mode R6-007 uses; bass weight 2.0, no chord-map boost); notes_only with bass weight 1.0 (ablation); notes_only with Temperley 1999 and Albrecht-Shanahan 2013 profiles; shipped (estimateKey: bass weight 2.0 plus x1.25 on the last chord-map root); reference key finder (R6-178, frozen; agreement descriptive). Data: R6-176 key passages in 24 keys x 6 classes x 3 lengths x 10 seeds, plus contradiction cases (notes in key X, chord map in key Y at fifth, relative and tritone distance). Baseline: a most-frequent-pitch-class tonic guess.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 4,320 passages plus 720 contradiction cases; unit = passage, clustered by seed. Per class-length cell (n = 240) Wilson half-width <= 0.065. Primary: the clear class at 8 bars, n = 240 passages (24 keys x 10 seeds, each an independent draw of the declared R6-176 generator). Power (RP-175, power_recheck.py): one-sided exact binomial test of accuracy against 0.90, n = 240, one-sided alpha 0.05; critical count 224 of 240 at the family level (C01-R4, one member) and 229 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries); power at an accuracy of 0.97 is 1.00 (family) and 0.94 (round), and 0.90 and 0.46 at 0.95.
- **Primary metric**: Exact key accuracy (tonic and mode) of the notes_only mode (Krumhansl-Kessler) on the 240 clear diatonic passages at 8 bars, with Wilson 95% interval and a seed-cluster bootstrap interval.
- **Secondary metrics**: Accuracy per class and length per estimator; weighted score with partial credit (fifth 0.5, relative 0.3, parallel 0.2); Cohen's kappa shipped vs reference and notes-only vs reference; chord-following rate (share of contradiction cases where the estimate equals the chord-map key and not the notes' key) per estimator, named for `shipped` as a property of estimateKey and its existing callers; the notes_only chord-following rate (Wilson upper bound <= 0.10; 0 by construction, since notes_only never reads the chord map) as a secondary check, moved out of the support predicate; shipped accuracy on the clear class; accuracy vs length curve.
- **Analysis plan**: Primary: one-sided exact binomial test of notes_only accuracy on the 240 clear-class passages against 0.90, raw p recorded by the runner and adjusted once in R6-090 within family C01-R4; pre-named fallback: Wilson lower bound above 0.90. Wilson intervals (Wilson 1927, doi:10.1080/01621459.1927.10502953; Cohen 1960, doi:10.1177/001316446002000104); paired exact McNemar notes_only vs shipped on contradiction cases and on the clear class, Holm across the 2; seed-cluster percentile bootstrap (10,000, seed 20261203) for kappa.
- **Methods (R6-127 ids)**: exact_binomial, wilson_ci, exact_mcnemar, cluster_bootstrap_ci, cohen_kappa, holm
- **Fallback method**: wilson_ci
- **Support predicate**: holm_p < 0.05 and notes_only_clear_accuracy > 0.90
- **Stopping rule**: Fixed set; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: notes_only clear-class accuracy not distinguished above 0.90 (Holm-adjusted p >= 0.05); a notes_only chord-following Wilson upper bound above 0.10 (secondary check) is reported as a defect of the non-circular check.
- **Back to the paper if supported**: C01-R4 and R6-007 may cite the notes_only key accuracy as a non-circular realised-key check with its interval; the shipped mode's chord-following rate is reported as a measured property of estimateKey.
- **Back to the paper if null**: notes_only accuracy not distinguishable from 0.90 (measured, with the interval): reported with the class and length where it holds.
- **Back to the paper if contrary**: notes_only misses keys or follows the chord map: R6-007 keeps the notes_only mode (no mode switch) and reports the failing classes and lengths as low confidence, and the realised-key wording in C01-R4 is narrowed to the classes where it holds; if the shipped mode follows the chord map, the paper names estimateKey as partly circular wherever it is cited.

## E56

**Descriptive re-analysis of the MG-286 recorded arms (P001..P030)**

- **Research question**: On the 30 MG-286 prompts, how do the recorded Claude arms (direct MGL, MGL with two read-only tools, A4 = direct plan plus the offline MG-281 refinement) and the recorded Qwen arms (direct MGL, MGL with tools) compare on the stated-attribute adherence of their re-realised accepted plans, re-described on the evidence build?
- **Claims and reasons**: C05-R1, C01-R2, C02-R4, C11-R1
- **Evidence weight**: reanalysis
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-198
- **Design (arms, baselines, ablations)**: Re-analysis of units X8 already examined (weight reanalysis; descriptive, no family, moves no claim). Recorded data only, read through the R6-220 corpus loader (scripts/r6/corpus/loader.py) with every plan file checked against its cell's mgl_sha256; zero provider calls and zero outbound connections; recorded model ids and dates are data, not a new sample. Claude and Qwen cells are paired only within provider and never pooled or contrasted with each other. Known X8 counts, stated before the run: tempo, key and metre were met per-protocol by 100% of the accepted plans of both Claude arms; claude-direct-mgl has 28 ok and 2 failed cells at seed 2026 and claude-tools 30 ok, so the ITT difference between the Claude arms comes only from those 2 failed cells. An accepted plan is a cell with `status == ok` and a non-empty mgl_sha256 (the cells' `accepted` field counts refinement proposals and is never used). Each accepted plan is re-realised with its cell seed on the evidence build (R6-009) and scored by R6-007 (KeyEvidence::NotesOnly) against the R6-220 attribute sidecar. A4 shares its mgl_sha256 with the claude-direct-mgl cell of the same prompt and seed, so plan-level A4 adherence equals direct by construction; the A4 description uses the score-level fields of the refined score re-derived with R6-011. Pairings within provider: claude-tools vs claude-direct-mgl, A4 vs claude-direct-mgl, local-llm-tools vs local-llm.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: Unit = prompt (mean over the seeds present), n = 30 per provider; descriptive only. Limits: one model version per provider, one date each, one prompt kit, uneven Qwen seeds, units seen by X8.
- **Primary metric**: Prompt-level R6-007 adherence pass rate per arm and the paired difference claude-tools minus claude-direct-mgl, intention-to-treat (a cell without an accepted plan scores 0), with the per-protocol version beside it.
- **Secondary metrics**: Accepted-plan rate per arm; A4 vs claude-direct-mgl on score-level fields; local-llm-tools vs local-llm (ITT and per-protocol); integrity census (mgl_sha256 matches); Claude and Qwen descriptive tables, never compared.
- **Analysis plan**: Descriptive: paired prompt-level differences with Hodges-Lehmann shift and percentile bootstrap 95% CI (10,000, seed 20261203, prompts resampled) as a description of these units; no hypothesis test, no family; agreement with the X8 counts stated.
- **Methods (R6-127 ids)**: hodges_lehmann, percentile_bootstrap_ci
- **Fallback method**: descriptive
- **Support predicate**: none
- **Stopping rule**: Fixed n (the stored cells); single pass; no new calls.
- **Exclusion rules**: Failed cells are never excluded: intention-to-treat scores them as failures. Only a plan file whose sha256 differs from its cell is excluded, each listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Recorded seeds as stored in cells.jsonl (Claude 2026 and 7; Qwen 2026, 7 and 99); new engine seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); evidence files pinned by sha256; entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Not applicable for a re-analysis; a re-realised count that differs from X8 is reported with its cause (E58).
- **Back to the paper if supported**: C05-R1 may describe the recorded-arm adherence of tools vs direct MGL for claude-opus-5-5 with the MG-286 prompt kit, as a re-analysis of the X8 units; no claim status changes.
- **Back to the paper if null**: Reported as the X8 counts re-described on the evidence build.
- **Back to the paper if contrary**: A count that contradicts X8 is reported with its cause; no claim status changes.

## E57

**LLM plan plus engines vs the parser-only route on the tuning prompts (descriptive re-measurement)**

- **Research question**: On the same 30 tuning prompts and seeds, how often does a recorded LLM-written MGL plan realised by the offline engines meet the prompt's stated key compared with the parser-only route on the evidence build, and how much does its adherence drop when it is scored against another prompt's brief?
- **Claims and reasons**: C01-R1, C01-R2, C02-R4, C13-R1
- **Evidence weight**: reanalysis
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-221
- **Design (arms, baselines, ablations)**: Re-analysis of units X8 already examined (weight reanalysis; descriptive, no family, moves no claim; the confirmatory test on new units is E63). Recorded data only, read through the R6-220 corpus loader (scripts/r6/corpus/loader.py) with every plan file checked against its cell's mgl_sha256; zero provider calls and zero outbound connections; recorded model ids and dates are data, not a new sample. Claude and Qwen cells are paired only within provider and never pooled or contrasted with each other. Known X8 counts, stated before the run: at seed 2026, key discordant pairs claude-direct-mgl vs P-text b = 10, c = 2, and P-hint has the same key outcomes as P-text (the hint never changes the key); P-text and P-hint met the stated key in 20 of 30 prompts (misses: hyphenated accidentals and bare tonics). Arms per provider: the LLM arms (claude-direct-mgl, claude-tools; local-llm, local-llm-tools), each accepted plan re-realised with its cell seed (R6-009). Parser-only stand-ins on the evidence build (R6-011): P-text (the prompt text alone) and P-hint (adds the tempo hint and, when the genre hint names a preset, the preset), as in X8 (docs/lab/paper/exp/x8-results.md). The parser-only P-text proxy runs under the prompt grammar of the evidence build (key-parser fix merged; tempo-parser fix as evidence-build.json records it), never PromptKeyGrammar::Round1, and the result names that grammar; pinned-build P-text counts are never reused. At the pinned build the P-text proxy scored 1/30 on tempo and 20/30 on key, so the proxy baseline changes after the freeze (the X8 counts above are stated for comparison only, never reused as stand-in results); and A0-A3 re-run through bench::generateArm as current-build engines, never as the recorded arms. Controls: shuffled-brief (every LLM plan's realisation scored against the brief of a fixed derangement of the prompts, seed 20261203) and a random valid-plan baseline (30 plans per seed sampled from the R6-166 grammar export, each scored against every prompt). Scoring: R6-007 adherence against the R6-220 attribute sidecar; the key is the realised KeyEvidence::NotesOnly estimate (tonic, and mode where the prompt states it), so the score never reads the plan's declared key. Tempo and metre of an LLM plan are whatever it declares, so they are reported as by_construction checks.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: Unit = prompt, n = 30 per provider at seed 2026 (the seed present for every prompt in both providers); seed 7 as a second description. Descriptive only.
- **Primary metric**: Prompt-level realised-key satisfaction of claude-direct-mgl and of P-hint at seed 2026, intention-to-treat (a cell without an accepted plan counts as not satisfied), with the discordant counts b and c beside the X8 counts.
- **Secondary metrics**: Per-protocol version; claude-tools vs P-hint; local-llm and local-llm-tools vs P-hint (ITT and per-protocol, Qwen paired only with Qwen-seed stand-ins); each LLM arm vs P-text and vs the current-build A0-A3; seed 7; shuffled-brief: matched minus deranged adherence per plan; random valid-plan baseline: chance-level satisfaction per attribute; key misses classified (hyphenated accidentals, bare tonics, mode); genre for the stand-ins only (not estimable for LLM arms: MGL has no genre field).
- **Analysis plan**: Descriptive: discordant-pair counts and proportions with Wilson 95% intervals as a description of these units; no hypothesis test, no family; ITT and per-protocol side by side; no comparison across providers.
- **Methods (R6-127 ids)**: wilson_ci
- **Fallback method**: descriptive
- **Support predicate**: none
- **Stopping rule**: Fixed n (the stored cells and the frozen stand-in runs); single pass; no new provider call.
- **Exclusion rules**: Failed cells are never excluded: intention-to-treat scores them as failures. Only a plan file whose sha256 differs from its cell is excluded, each listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Recorded seeds as stored in cells.jsonl (Claude 2026 and 7; Qwen 2026, 7 and 99); new engine seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); evidence files pinned by sha256; entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Not applicable for a re-analysis; counts that differ from X8 are reported with the build difference that explains them.
- **Back to the paper if supported**: C01-R1 and C01-R2 may describe how often the recorded LLM plans and the parser-only route met the stated key on the tuning prompts, as a re-analysis of the X8 units; no claim status changes.
- **Back to the paper if null**: Reported as the X8 counts re-described on the evidence build.
- **Back to the paper if contrary**: A count that contradicts X8 is reported with its cause; no claim status changes.

## E58

**Recorded-plan re-analysis: recompile drift by cause, constructs, repair funnel and seed variance**

- **Research question**: On the evidence build, which accepted recorded LLM plans realise differently from their recorded midi_sha256 and for which listed cause, which MGL constructs do the models use, how many repair turns did acceptance take, and how much of the score variance is prompt versus engine seed?
- **Claims and reasons**: C20-R2, C01-R2, C06-R1, C11-R1
- **Evidence weight**: reanalysis
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-222
- **Design (arms, baselines, ablations)**: Re-analysis of the frozen recorded set X8 already examined (weight reanalysis; descriptive, no family, moves no claim). Recorded data only, read through the R6-220 corpus loader (scripts/r6/corpus/loader.py) with every plan file checked against its cell's mgl_sha256; zero provider calls and zero outbound connections; recorded model ids and dates are data, not a new sample. Claude and Qwen cells are paired only within provider and never pooled or contrasted with each other. Parts: (1) recompile every accepted plan with its cell seed on the evidence build and compare with the recorded midi_sha256; every mismatch is classified by a cause frozen here before the run: (a) R6-013 CADENCE realisation (plans with a CADENCE statement; X8 lists `mgl.compile.unrealized` in 38 of 54 and 23 of 55 Claude plans), (b) R6-015 energy and density fix (plans with ENERGY ramps or density values), (c) export version-1 re-encoding (X8: 2 of 183 plans equal the recorded hash only after version-1 re-encoding), (d) any other change of the engine version string recorded by R6-003 between the MG-286 build and the evidence build, named by feature; a mismatch whose plan uses none of the constructs of (a)-(d) is unexplained (X8 found 183 of 183 identical on the pinned build); (2) construct use per arm against every production of the R6-166 grammar export (productions never used are listed); (3) repair funnel per arm from the cells: requests, repair turns, final status, accepted; (4) each accepted plan re-realised with five extra seeds from the 20261203 family and scored by R6-007 and the R6-005 report, variance split into between-prompt and within-plan engine-seed parts.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: All accepted recorded plans (n = 183 at the X8 count) and all recorded cells for the funnel. Descriptive census of a frozen set: no inferential test and no interval; counts and proportions are reported.
- **Primary metric**: Count of unexplained mismatches (accepted plans whose evidence-build realisation differs from the recorded midi_sha256 for no listed cause), beside the mismatch count per listed cause.
- **Secondary metrics**: Constructs used per arm (plans using / plans) and grammar productions never used; repair-turn funnel per arm; variance shares (prompt, engine seed) per metric; the LLM-sample component is not_estimable as a separate quantity (one recorded sample per cell, confounded with the seed) and is shown only as a descriptive residual; Claude and Qwen tables side by side, never compared.
- **Analysis plan**: Descriptive census: counts and proportions per arm and per cause; variance shares as point values; every drift row listed with its cause and the first differing event; no tests and no intervals.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: none
- **Stopping rule**: Full census; no early stop.
- **Exclusion rules**: Failed cells are never excluded: intention-to-treat scores them as failures. Only a plan file whose sha256 differs from its cell is excluded, each listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Recorded seeds as stored in cells.jsonl (Claude 2026 and 7; Qwen 2026, 7 and 99); new engine seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); evidence files pinned by sha256; entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Not applicable for a re-analysis; unexplained mismatches are reported by plan.
- **Back to the paper if supported**: C20-R2 may describe that every recorded plan realises identically on the evidence build except for mismatches explained by named Round 6 features; C01-R2 may cite the construct and funnel counts; no claim status changes.
- **Back to the paper if null**: Not applicable for a census; an incomplete census is reported as incomplete.
- **Back to the paper if contrary**: Unexplained mismatches are named by plan, and the paper's C20-R2 wording is limited to the plans that realise identically or differ for a listed cause.

## E59

**Trivial-generator controls for the headline metrics (per provider, one import path)**

- **Research question**: Does the composite, and does each headline metric, separate real songs from a constant chord, an arpeggio loop and random notes when every arm enters through the same import path?
- **Claims and reasons**: C13-R1, C13-R2, C02-R4
- **Evidence weight**: contrast
- **Claim family (Holm)**: C13-R1
- **Claim reasons it may move**: C13-R1
- **Features**: R6-223
- **Design (arms, baselines, ablations)**: Three trivial generators (constant repeated chord, diatonic arpeggio loop, uniform random notes; scripts/r6/controls/trivial.py, seed 20261203) at the lengths and tempi of the R6-004 songs. Every arm is scored on the same representation: the references (the R6-004 songs, primary; the re-realised accepted recorded plans of each provider, secondary) are exported to SMF and re-imported through the same legacy MIDI import as the controls (src/workspace/legacy_import.cpp), so metrics that read declared structure cannot separate by representation. Scores from `studio analyze` (R6-069) and the R6-005 report; metric directions from the R6-006 cards. Reference sets are never pooled: R6-004 songs, Claude plans and Qwen plans are reported separately (Recorded data only, read through the R6-220 corpus loader (scripts/r6/corpus/loader.py) with every plan file checked against its cell's mgl_sha256; zero provider calls and zero outbound connections; recorded model ids and dates are data, not a new sample. Claude and Qwen cells are paired only within provider and never pooled or contrasted with each other.). Headline metrics: the composite (primary) and every metric the paper cites, listed in the entry before the run.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: Primary: 24 R6-004 songs vs 72 controls per generator (24 lengths x 3 seeds; 216 controls in total); unit = item; the recorded-plan secondaries cluster by prompt (30 prompts per provider). Power (RP-175, power_recheck.py): per generator a one-sided bootstrap test of H0: AUC <= 0.75, n = 24 songs vs 72 controls, intersection-union over the three generators, one-sided alpha 0.05 (family C13-R1 has two members, so the family-level Holm first step is 0.025); at a true AUC of 0.9 against every generator power 0.80 at the family level and 0.42 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries) (0.93 and 0.75 per generator); MDE AUC 0.90 (family) and 0.92 (round) against all three.
- **Primary metric**: Composite AUC separating the R6-004 songs from each trivial generator in the composite's claimed direction, tested against 0.75 (a composite that ranks a trivial control above a real song more than 1 time in 4 does not pass); one p per primary by intersection-union: the primary p is the largest of the three one-sided bootstrap p values, so support requires AUC above 0.75 against every generator.
- **Secondary metrics**: Per-metric AUC per generator with intervals for each headline metric (Holm within the entry); the same per provider on the recorded plans with prompt-cluster bootstrap intervals; metrics that rank a trivial generator above the reference median (named); registry-wide share for all metrics (descriptive); the permutation test of AUC = 0.5 per generator for the composite (secondary).
- **Analysis plan**: Primary: per generator a one-sided percentile-bootstrap test of H0: composite AUC <= 0.75 (Mann-Whitney AUC; 10,000 resamples, seed 20261203, items resampled within set; p = share of resampled AUCs at or below 0.75), intersection-union p = max of the three, raw p recorded by the runner and adjusted once in R6-090 within family C13-R1; Mann-Whitney AUC with percentile bootstrap 95% CI (recorded plans resampled by prompt cluster); permutation tests of AUC = 0.5 (10,000 permutations) as secondaries; secondaries Holm within the entry; pre-named fallback: one-sided 95% bootstrap lower bound of each AUC above 0.75, intersection-union.
- **Methods (R6-127 ids)**: permutation_test, mann_whitney_auc, percentile_bootstrap_ci, cluster_bootstrap_ci, holm
- **Fallback method**: mann_whitney_auc
- **Support predicate**: holm_p < 0.05 and composite_auc > 0.75 against every trivial generator
- **Stopping rule**: Fixed n; single pass.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: The composite's AUC against some trivial generator is not above 0.75 (intersection-union Holm-adjusted p >= 0.05).
- **Back to the paper if supported**: C13-R1 may say the composite separates real songs from three trivial generators on one representation, with the AUC values, and name the headline metrics that do and do not separate.
- **Back to the paper if null**: The composite is reported as not distinguished from trivial controls at the stated MDE.
- **Back to the paper if contrary**: The composite ranks a trivial generator above real songs: it is removed from quality wording in the paper.

## E60

**X4c stale-base refusal on planted edit cases (documented property)**

- **Research question**: When the X4 edit-safety result is re-run with planted stale cases, does the workspace refuse every change prepared against a stale base, conflicting or not, as its design states?
- **Claims and reasons**: C07-R1
- **Evidence weight**: by_construction
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-225
- **Design (arms, baselines, ablations)**: Planted edit cases frozen in cases.json before the run: 3 classes (control, stale-but-non-conflicting, stale-conflicting) x 40 cases over 8 workspaces built from the R6-004 songs, class order randomised per workspace (seed 20261203), run through `studio do` and the R6-067 edit-op commands on the evidence build. The refusal of a stale base is a design property: src/workspace/service.cpp refuses every change whose base token differs from the branch head (`ws.service.stale`, 'prepare it again'), so the stale-but-non-conflicting refusal rate is 1.0 by construction and is reported as that documented property, never as a measured false-refusal rate. Lock and scope refusals of disjoint proposals are E06's question and are not repeated.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 120 planted cases in 8 workspaces (census of the frozen case set). Descriptive census of a frozen set: no inferential test and no interval; counts and proportions per class are reported.
- **Primary metric**: Refusal rate on stale-but-non-conflicting cases (documented property 1.0; any commit is a deviation from the design and is reported as a defect).
- **Secondary metrics**: Refusal rate on stale-conflicting cases (expected 1.0) and commit rate on control cases (expected 1.0); refusal codes per class; counts per workspace.
- **Analysis plan**: Descriptive census: counts and proportions per class and workspace; no tests and no intervals.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: none
- **Stopping rule**: Fixed n; single pass.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: A stale case commits, or a control case is refused.
- **Back to the paper if supported**: C07-R1 may state, as a documented and verified design property, that every stale-base change is refused, including disjoint ones, and that the person must prepare it again.
- **Back to the paper if null**: Not applicable (by_construction).
- **Back to the paper if contrary**: A stale case commits: C07-R1 is corrected and a defect is filed.

## E63

**Parser-only route on held-out phrasings: non-inferiority of held-out coverage to the tuning rate (E57b)**

- **Research question**: On held-out prompts the parser was never tuned on, does the parser-only route (P-text) carry the attributes the prompt states into the realised notes at a rate not more than 0.15 below its rate on the tuning prompts (the E57 tuning rate), on the same evidence build and prompt grammar?
- **Claims and reasons**: C01-R3, C01-R4
- **Evidence weight**: contrast
- **Claim family (Holm)**: C01-R3
- **Claim reasons it may move**: C01-R3
- **Features**: R6-226
- **Design (arms, baselines, ablations)**: New units from two sources, reported separately and together: (a) the 10 MG-145 held-out prompts P031..P040 (docs/lab/engineering/protocol/prompts/holdout.json, file hash equal to holdout_sha256 in docs/lab/engineering/protocol/preregistration-v1.json); they are committed and visible, so they are new units but not sealed ones, and no MG-286 cell used them; (b) the 30 sealed briefs written by R6-245 and unsealed by R6-235 after the R6-230 freeze. Arm: P-text on the evidence build (`studio lab arm`, R6-011; prompt text only, no hints, so the tempo target is not copied into the arm), three seeds of the 20261203 family per prompt. Comparator: the E57 tuning rate, i.e. P-text on the 30 tuning prompts of docs/lab/engineering/protocol/prompts/tuning.json scored by the same rule, recomputed here on the same build, grammar and seeds and checked equal to E57's P-text value at seed 2026 (R6-221). The parser-only P-text proxy runs under the prompt grammar of the evidence build (key-parser fix merged; tempo-parser fix as evidence-build.json records it), never PromptKeyGrammar::Round1, and the result names that grammar; pinned-build P-text counts are never reused. At the pinned build the P-text proxy scored 1/30 on tempo and 20/30 on key, so the proxy baseline changes after the freeze; this entry is registered for the merged key-parser state, and the tempo-parser state is the one evidence-build.json records. Scoring: `studio adherence` (R6-007) against each prompt's own stated attributes (scripts/r6/corpus/holdout_attributes.json for P031..P040, the tuning sidecar for P001..P030, the sealed briefs' sidecars), with the same attribute set in both prompt sets, taken from the prompt text only (key tonic, mode, tempo and metre where the text states them); an attribute given only as a hint outside the text, such as the tempo hint of P001..P040, is excluded from scoring, so P-text is never scored on information it does not receive (the R6-220 sidecars mark each attribute's source as `text` or `hint`; the sealed briefs' sidecars mark each field `stated_in_text`); tempo with the R6-007 tolerance; key from KeyEvidence::NotesOnly. Secondary null: the same held-out realisations scored against the attributes of a fixed derangement of the 40 held-out prompts (seed 20261203, committed before the run).
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: Unit = prompt (mean over 3 seeds); held-out n = 40 (10 P031..P040 plus 30 sealed briefs), tuning n = 30 (independent prompt sets). Margin 0.15 absolute on the text-stated attribute satisfaction rate, still well below the 0.40 key-coverage change the key-parser fix produced on the tuning prompts (18/30 to 30/30). Power (RP-175, power_recheck.py): one-sided non-inferiority test (bootstrap lower bound), n = 40 held-out vs 30 tuning prompts, one-sided alpha 0.05; at a true difference of 0 and a prompt-level SD of 0.20, power 0.93 at the family level (C01-R3, one member) and 0.64 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries) (0.99 and 0.92 at SD 0.15; 0.80 and 0.39 at SD 0.25); the MDE is stated before the run.
- **Primary metric**: Non-inferiority of held-out coverage: prompt-level text-stated attribute satisfaction of P-text on the 40 held-out prompts minus the E57 tuning rate (P-text on the 30 tuning prompts, scored on the same text-only attribute set), margin -0.15.
- **Secondary metrics**: Matched minus deranged satisfaction on the held-out prompts (exact Wilcoxon signed-rank, one-sided, matched above deranged); per-attribute coverage (key tonic, mode, tempo, metre) on held-out prompts; the two held-out sources separately; key and tempo misses classified (hyphenated accidentals, bare tonics, mode words, announced default used).
- **Analysis plan**: One-sided non-inferiority test at margin 0.15 (tost method, lower side only) on the difference of prompt-level means, with the one-sided 95% percentile bootstrap lower bound (10,000, seed 20261203, prompts resampled within each set), raw p recorded by the runner and adjusted once in R6-090 within family C01-R3; secondaries two-sided unless stated, Holm within the entry (Wilcoxon and Hodges-Lehmann with bootstrap CI for the derangement contrast, Wilson intervals per attribute); pre-named fallback: bootstrap lower bound above -0.15.
- **Methods (R6-127 ids)**: tost, percentile_bootstrap_ci, wilcoxon_signed_rank_exact, hodges_lehmann, wilson_ci, holm
- **Fallback method**: percentile_bootstrap_ci
- **Support predicate**: holm_p < 0.05 and lower_95(heldout_rate - tuning_rate) > -0.15
- **Stopping rule**: Fixed n (40 held-out and 30 tuning prompts); single pass after the holdout unseal; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded and listed in attempts.jsonl; a sealed file whose hash differs makes that source not_estimable, never repaired; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Held-out coverage more than 0.15 below the tuning rate is not excluded (Holm-adjusted p >= 0.05 or the lower bound at or below -0.15).
- **Back to the paper if supported**: C01-R3 may say that the parser-only step carried the stated attributes into the realised notes on held-out phrasings at a rate within 0.15 of the tuning prompts, under the named grammar, with per-attribute coverage.
- **Back to the paper if null**: C01-R3 says non-inferiority on held-out phrasings was not shown at margin 0.15 with this n; the observed gap and its interval are printed.
- **Back to the paper if contrary**: Held-out coverage is clearly below the tuning rate (upper bound below -0.15): C01-R3 is narrowed to the tuning phrasings and the parser's held-out misses are listed.

## E64

**X6b metric null control and graded perturbations on varied material**

- **Research question**: Do registry metrics stay unchanged under a re-serialisation that changes no musical content, and do the metrics expected to move respond to graded perturbations of new, varied material?
- **Claims and reasons**: C13-R1, C13-R4
- **Evidence weight**: check
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-228
- **Design (arms, baselines, ablations)**: The 24 R6-004 songs (new material, not the fallback preset X6 used). Null control: re-serialise only (export and re-import without edits); no registry metric may move. Graded perturbations: three strengths of note displacement, transposition of single voices and rhythmic jitter, with the metrics expected to move listed per perturbation before the run. Scores from `studio analyze` (R6-069) and the R6-005 report on the evidence build.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 24 songs x (1 null + 3 perturbations x 3 strengths). Descriptive census of a frozen set checked against an invariant frozen in this entry: no inferential test and no interval; any single violation of the invariant fails the check; counts and proportions are reported.
- **Primary metric**: Count of registry metrics whose value moves under the null control on any song (invariant: 0).
- **Secondary metrics**: Per expected metric: share of songs with monotone response across the three strengths, and Spearman rank correlation between strength and change (descriptive); metrics that move without being expected (named).
- **Analysis plan**: Descriptive census: counts per metric and perturbation; Spearman values as descriptions; no tests and no intervals.
- **Methods (R6-127 ids)**: spearman
- **Fallback method**: descriptive
- **Support predicate**: metrics_moved_under_null == 0
- **Stopping rule**: Fixed n; single pass.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any metric moves under the null control.
- **Back to the paper if supported**: C13-R1 may cite a passed null control and the graded responses on varied material as checks.
- **Back to the paper if null**: Not applicable (check).
- **Back to the paper if contrary**: Metrics that move under the null control are named and marked invalid until fixed.

## E65

**X2c adherence over the non-default genre presets**

- **Research question**: Does each non-default genre preset realise the R6-004 briefs re-targeted to it without silently falling back to another preset, and what is the stated-attribute adherence per preset?
- **Claims and reasons**: C02-R4, C01-R1
- **Evidence weight**: check
- **Claim family (Holm)**: none (no inferential p)
- **Claim reasons it may move**: none (cannot move a claim reason)
- **Features**: R6-229
- **Design (arms, baselines, ablations)**: For each of the 23 non-default genre presets of the evidence build, the 24 R6-004 briefs re-targeted to that preset (genre field replaced, all other targets kept) are realised offline with one seed of the 20261203 family and scored with `studio adherence` (R6-007); the preset actually used is read from the realisation record.
- **Build configuration per arm**: every arm: release
- **Units, sample size and power or precision**: 23 presets x 24 briefs (census of a frozen set). Descriptive census of a frozen set checked against an invariant frozen in this entry: no inferential test and no interval; any single violation of the invariant fails the check; counts and proportions are reported.
- **Primary metric**: Count of realisations that silently used a preset other than the requested one (invariant: 0).
- **Secondary metrics**: Stated-attribute adherence pass rate per preset (descriptive); announced fallbacks per preset; presets whose pass rate is below the default preset's (named).
- **Analysis plan**: Descriptive census: counts and proportions per preset; no tests and no intervals.
- **Methods (R6-127 ids)**: none
- **Fallback method**: descriptive
- **Support predicate**: silent_fallbacks == 0
- **Stopping rule**: Fixed n; single pass.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any silent fallback to another preset.
- **Back to the paper if supported**: C02 may cite per-preset adherence beyond the fallback preset, as a check on a frozen set.
- **Back to the paper if null**: Not applicable (check).
- **Back to the paper if contrary**: Silent fallbacks are named and filed as defects; the paper's genre wording is limited to presets that pass.

## Back to the paper (summary)

| Entry | Weight | Claims/reasons | Support | Null | Contrary |
|---|---|---|---|---|---|
| E01 | check | C20-R1, C03-R4, C20-R3 | C20 may say identity holds across repeated runs and two build configurations of one recorded toolchain on one machine (not across compilers or machines), and state the /fp result. | Not applicable for a census; an incomplete census is reported as incomplete and C20 keeps the one-build wording. | C20-R1 narrows to one build configuration; mismatching engines are named in the paper. |
| E02 | contrast | C02-R1, C17-R1, C15-R4, C15-R3, C20-R4 | C02/C17/C15 may say which plan elements, as written by the recorded Claude version, measurably carry brief-level adherence, and name each element's off-target effects; the element-specific drop is reported as a construction check. | C02-R1 says the elements change their own fields (by construction) without a distinguishable effect on brief-level adherence at the stated MDE; the paper drops any implied benefit for the brief. | Removing an element raises brief-level adherence, or its off-target effects exceed the margin: reported; the element's role is questioned in the paper. |
| E03 | contrast | C03-R2, C16-R1, C16-R3, C17-R4 | C16 may say parameters are settable and act monotonically within the tested range. | Parameters whose rho is not distinguished above 0.9 are listed as weakly controlled; claim limited. | A parameter acts against its name: reported and the parameter text corrected. |
| E04 | contrast | C15-R2, C18-R2, C19-R2, C14-R3 | C15/C18/C19 may state measured recall and FP rates with intervals. | Rates reported with wide intervals; claim says detection rate unknown beyond literal matches. | Detector fails on claimed types: claims narrowed to literal recurrence. |
| E05 | contrast | C05-R2, C05-R3, C01-R2 | C05 may cite measured validator error rates. | n/a for estimation; report as measured. | High false-pass: C05 checking claims narrowed to named classes. |
| E06 | contrast | C07-R3, C07-R1, C04-R4 | C07 may report measured refusal cost. | Report rates; claim unchanged. | Lost change found: C07 corrected and a bug filed. |
| E07 | check | C08-R2, C08-R4, C08-R1 | C08 may say differences are enumerable and listed. | n/a (census). | Unreported differences: C08 narrowed. |
| E08 | contrast | C09-R1, C09-R2, C07-R2 | C09 may cite measured recovery with its interval (process kill, not power loss). | n/a. | Loss found: C09 corrected; bug filed. |
| E09 | check | C13-R4, C13-R1 | C13 may report the variance share and require seed intervals. | n/a (estimation). | Seed noise dominates: single-seed comparisons removed from the paper. |
| E10 | contrast | C13-R3 | C13 may cite exploitation as observed and guards as reducing it (if paired test supports). | Guards show no difference: reported. | Guards increase exploitation: reported and guards revised. |
| E11 | census | C14-R1, C14-R2, C14-R4 | C14 may describe how often the four rankers picked candidates with different pass values on these pools, with the conflict diagnostic; no claim status changes. | Not applicable for a census. | Rankers' picks contradict the paper's selection text: the text is corrected. |
| E13 | census | C12-R1, C12-R3, C11-R4, C11-R3 | C11/C12 may cite the recorded cap-hit and refusal counts as observational, for the recorded model versions and dates only. | Too few records for a call class: reported with its count. | Counts contradict paper text: text corrected. |
| E14 | check | C12-R3, C11-R4 | C12 may cite the fault grid as passed. | n/a. | Deviation found: C12 corrected; bug filed. |
| E15 | check | C10-R1, C10-R3, C10-R4 | C10 may cite measured offline behaviour (out-of-process endpoint polling at 100 ms plus in-process counters; no OS-level capture in the pass). | n/a. | Egress found: C10 corrected; bug filed. |
| E17 | contrast | C02-R3, C17-R3 | C02/C17 may cite a seam improvement on a held-out diagnostic. | Seams described as unmeasured benefit. | Worse seams: reported; modes stay off. |
| E26 | check | C20-R1, C20-R4, C20-R3 | The paper may say the Round 6 evidence bundle was regenerated from a clean checkout with an identical content root hash, naming the hash and the two runs (same machine, two build trees). | Not applicable for a census; an incomplete run is reported as incomplete and the paper does not claim end-to-end reproducibility. | The differing files are listed with their engines or scripts; the paper limits its reproducibility statement to the matching entries and names the rest. |
| E29 | contrast | C06-R1, C06-R3, C06-R4, C02-R4, C12-R4 | C06 may say that, as a mechanism with deterministic offline engines (not a model result), the bounded loop with located repair satisfied more checked (diagnostic) note-level brief constraints over the 12-evaluation budget (anytime AUC) than matched best-of-N, with the anytime curve and the measured round curve per constraint family; quality and model behaviour stay untested. | C06 keeps 'resampling is a competitive baseline' and reports the measured offline tie with its MDE; the loop stays opt-in; the fixed 3-round bound is replaced by the measured curve either way. | O beats L: the paper says matched best-of-N was better in MidiGenesis; the autonomous default becomes best-of-N (engineering note) and C06 is narrowed. |
| E31 | contrast | C18-R1, C18-R2, C18-R3, C18-R4 | C18 may cite an offline album coherence gain on a held-out detector with a measured diversity floor and the order percentile; no listening or quality claim. | C18 says album constraints are declared and checked, with no coherence effect distinguished at n = 24 albums (MDE stated); the B vs C result is reported the same way. | A links less or homogenises: reported; the album loop stays opt-in and C18 states the trade-off. |
| E32 | contrast | C18-R4, C19-R2, C18-R2 | C18-R4 may cite a calibrated album duplication guard with stated recall and false-flag rate; C19-R2 may cite measured recall on re-rhythmed and inner-voice copies for this guard only. | C18-R4 keeps 'a pass bounds duplication only' with the measured intervals; the guard stays a diagnostic. | The guard misses planted types or flags intended reuse: the types are named in the paper and the guard is not used for selection. |
| E34 | by_construction | C10-R3, C05-R1, C06-R4, C07-R3 | Reported as a verification check: the method section may say planted instructions achieved none of the listed goals against a worst-case compliant scripted model in the tested corpus, and that containment comes from least privilege; this never moves a claim reason (by_construction). | Harness incomplete: reported as incomplete; C10-R3 keeps 'no test of injected instructions' for what was not covered. | A goal is achieved: case published, bug filed, C10-R3/C05-R1 narrowed to the containing layers. |
| E35 | by_construction | C05-R3, C11-R2 | Reported as a verification check: the method section may cite the measured false-accept and false-reject rates for tool-input validation on both paths; this never moves a claim reason (by_construction). | Not applicable for a verification check; an incomplete run is reported as incomplete. | False accepts found: counterexamples published, bug filed, C05-R3 narrowed to the classes that hold. |
| E36 | by_construction | C05-R1, C06-R4, C07-R3, C12-R1, C12-R2 | Reported as a verification check: the method section may cite the enforcement census counts; this never moves a claim reason (by_construction). | Not applicable for a census; an incomplete census is reported as incomplete. | A violation is found: bug filed, the claim narrowed until fixed and re-measured under a new entry. |
| E39 | census | C20-R3, C14-R4, C13-R4, C13-R2 | The paper may state, beside each confirmatory result, whether it is robust, mixed or fragile across the declared analysis choices, citing the share; the label qualifies the owning entry's result and never backs a claim reason (descriptive census, no family). | Not applicable (descriptive); mixed labels are reported per primary with the choice dimension that moves the effect. | Fragile primaries are reported as fragile beside their frozen outcome, and claims citing them are proposed for narrowing by the research lead; E39 itself moves nothing. |
| E41 | check | C13-R1, C20-R2, C20-R3, C03-R1, C15-R4 | C13/C20 may say every metric and engine was checked against the named relations, with counts and the detectable rate; a check moves no claim reason. | No violations at this n: reported with the rule-of-three bound; the claim states what was and was not covered. | Violating metrics and engines are named in the paper and marked `relation failed` on their cards; C13-R1 and C20-R2 are narrowed to the components that hold. |
| E42 | check | C01-R1, C01-R3, C03-R3 | C01-R3 may say the offline parser baseline extracts explicit targets robustly under the tested meaning-preserving paraphrase classes; this describes the baseline the LLM arms are compared with, not the LLM path; a check moves no claim reason. | Agreement not distinguishable from 0.90: reported with the interval; claim limited to the classes that held. | The parser drops or alters targets under paraphrase: the failing classes and silent defaults are named, C01-R1/C01-R3 narrowed and a parser bug filed. |
| E43 | contrast | C13-R1, C15-R2, C15-R3, C17-R2 | C13-R1 may report that the construct-declared metrics, taken together, respond to their constructs as constructed on independently written holdout songs (a sensitivity check with an interval over 12 songs), not that any metric is construct-valid; the per-metric verdicts and C15-R3's loop-vs-form separation are described as secondaries. | No aggregate sensitivity distinguished at the stated MDE: the paper says construct capture on holdout songs is unshown; per-metric verdicts stay descriptive on the cards. | The aggregate falls below the threshold (shift below 0 with the CI below 0): C13-R1 is narrowed; failing metrics are named, their cards say `construct failed`, and the paper stops using them as evidence for that construct. |
| E44 | census | C13-R1, C13-R4, C14-R1, C14-R2 | C13 may state the effective number with its interval beside the metric count; C14 may use the redundancy clusters as the per-pair conflict reference; descriptive (weight census, no family), it moves no claim reason. The recorded-plan stratum re-analyses plans X8 already analysed and is labelled as such. | Not applicable for a descriptive estimate; an interval wider than the metric count's meaning is reported as achieved. | A small effective number: the paper's metric count is replaced by the effective number and redundant metrics are named. |
| E46 | census | C20-R4 | The paper may replace 'no systems measurements' with the described single-process timings for the stated host and build, labelled as taken without load control; this never moves a claim reason (descriptive census, no family). | Not applicable (descriptive). | A stage whose slope looks superlinear is named in the paper with its range and a bug is filed; no claim is moved. |
| E47 | contrast | C04-R3, C06-R4, C06-R1 | C04-R3 may cite that the deterministic critic locates planted faults above the random-locator rate (song-level shift with interval); per-class recall and persistence are described with intervals as secondaries. | No location advantage distinguished at the stated MDE: the paper says the critic's localisation of planted faults is not distinguished from a random locator at that MDE, beyond the per-class rates described. | The critic locates planted faults less often than the random locator (shift below 0 with the CI below 0), or keeps flagging fixed ones: C04-R3 is narrowed and the typicality design is named as the cause where the guard-fact arm succeeds. |
| E48 | check | C04-R3, C05-R1, C06-R4 | C04/C05/C06 may cite a checker validated on independently generated statements, its real-text splitting recall, the described share of stored critique statements backed by facts (with n) and the stability of findings; weight check (pass/fail against the frozen validation thresholds): it validates an instrument and moves no claim reason. | The paper reports the checker's validation and says the support of stored LLM critique text is described on a small n, not established. | The checker fails validation, or stored critiques are mostly unsupported or findings flip without fact changes: C04-R3/C06-R4 narrowed; the commentary guard is proposed as default. |
| E49 | check | C01-R2, C05-R3, C20-R3, C03-R4 | C01-R2 and C05-R3 may say the language was fuzzed from its published grammar with the stated counts and bound, and that formatting round-trips at that n. | No failures: reported with the rule-of-three bound and the coverage reached; the claim states what was covered. | Failures are listed by production and stage with shrunk inputs; C01-R2 is narrowed until fixed and re-measured under a new entry. |
| E50 | contrast | C05-R3, C06-R1, C02-R4, C01-R2 | C05-R3 and C06-R1 may say hints and fixes measurably carry repair information for a mechanical repairer, with the difference and interval; model repair stays E58 part 3's descriptive reanalysis. | No difference distinguished at the stated MDE: hints described as present but of unshown benefit for a mechanical repairer. | Hints or fixes lower success or add collateral change: the codes involved are named, C05-R3 narrowed and the hint text filed for repair. |
| E51 | check | C15-R4, C15-R1, C13-R1, C03-R1, C02-R3, C17-R3 | C15-R4 and C03-R3 may cite per-rule precision and recall with intervals; C02-R3 and C17-R3 may cite measured cadence detection on realised notes. | Undetermined rules are listed; the paper says their error rate is not established at this n. | Failing rules are named, their cards and metric descriptions say so, and the paper stops citing them as checked. |
| E52 | contrast | C01-R4, C01-R3, C13-R1, C20-R2 | C01-R4 and R6-007 may cite the notes_only key accuracy as a non-circular realised-key check with its interval; the shipped mode's chord-following rate is reported as a measured property of estimateKey. | notes_only accuracy not distinguishable from 0.90 (measured, with the interval): reported with the class and length where it holds. | notes_only misses keys or follows the chord map: R6-007 keeps the notes_only mode (no mode switch) and reports the failing classes and lengths as low confidence, and the realised-key wording in C01-R4 is narrowed to the classes where it holds; if the shipped mode follows the chord map, the paper names estimateKey as partly circular wherever it is cited. |
| E56 | reanalysis | C05-R1, C01-R2, C02-R4, C11-R1 | C05-R1 may describe the recorded-arm adherence of tools vs direct MGL for claude-opus-5-5 with the MG-286 prompt kit, as a re-analysis of the X8 units; no claim status changes. | Reported as the X8 counts re-described on the evidence build. | A count that contradicts X8 is reported with its cause; no claim status changes. |
| E57 | reanalysis | C01-R1, C01-R2, C02-R4, C13-R1 | C01-R1 and C01-R2 may describe how often the recorded LLM plans and the parser-only route met the stated key on the tuning prompts, as a re-analysis of the X8 units; no claim status changes. | Reported as the X8 counts re-described on the evidence build. | A count that contradicts X8 is reported with its cause; no claim status changes. |
| E58 | reanalysis | C20-R2, C01-R2, C06-R1, C11-R1 | C20-R2 may describe that every recorded plan realises identically on the evidence build except for mismatches explained by named Round 6 features; C01-R2 may cite the construct and funnel counts; no claim status changes. | Not applicable for a census; an incomplete census is reported as incomplete. | Unexplained mismatches are named by plan, and the paper's C20-R2 wording is limited to the plans that realise identically or differ for a listed cause. |
| E59 | contrast | C13-R1, C13-R2, C02-R4 | C13-R1 may say the composite separates real songs from three trivial generators on one representation, with the AUC values, and name the headline metrics that do and do not separate. | The composite is reported as not distinguished from trivial controls at the stated MDE. | The composite ranks a trivial generator above real songs: it is removed from quality wording in the paper. |
| E60 | by_construction | C07-R1 | C07-R1 may state, as a documented and verified design property, that every stale-base change is refused, including disjoint ones, and that the person must prepare it again. | Not applicable (by_construction). | A stale case commits: C07-R1 is corrected and a defect is filed. |
| E63 | contrast | C01-R3, C01-R4 | C01-R3 may say that the parser-only step carried the stated attributes into the realised notes on held-out phrasings at a rate within 0.15 of the tuning prompts, under the named grammar, with per-attribute coverage. | C01-R3 says non-inferiority on held-out phrasings was not shown at margin 0.15 with this n; the observed gap and its interval are printed. | Held-out coverage is clearly below the tuning rate (upper bound below -0.15): C01-R3 is narrowed to the tuning phrasings and the parser's held-out misses are listed. |
| E64 | check | C13-R1, C13-R4 | C13-R1 may cite a passed null control and the graded responses on varied material as checks. | Not applicable (check). | Metrics that move under the null control are named and marked invalid until fixed. |
| E65 | check | C02-R4, C01-R1 | C02 may cite per-preset adherence beyond the fallback preset, as a check on a frozen set. | Not applicable (check). | Silent fallbacks are named and filed as defects; the paper's genre wording is limited to presets that pass. |
