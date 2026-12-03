# Round 6 experiment preregistration (RP-162)

Research proposal. Engineering runs each entry as the Round 6 feature named in it; the research lead alone changes the paper. Rendered from `docs/lab/round6/tools/r6_experiments.py` by `build_proposal.py`.

## Conventions (binding for every entry)

- Freeze rule: the entry text is committed and its sha256 recorded in the run manifest before the first run; the R6-002 runner refuses a run whose registered hash differs; every later change is a logged deviation in `deviations.md`, reported with the result.
- Alpha 0.05 two-sided. One primary metric per experiment; secondaries are Holm-corrected within the entry; where an entry has several primary contrasts it says so and Holm-corrects across them.
- Proportions: Wilson 95% intervals. Medians and differences: percentile bootstrap, 10,000 resamples, seed 20261203. Units are fixed before the run and resampled as clusters where items share a song or brief.
- Deterministic experiments are censuses of frozen sets: any single mismatch falsifies; count and Wilson interval of the identity rate are reported.
- Metrics are diagnostics, not quality judgements. No listening judgements, no human participants, no fabricated listening. Independent fixtures only; no copied music; no artist imitation.
- Every result states the outcome (support, null or contrary), the estimate with interval and the minimum detectable effect at the achieved n; null and contrary results are reported like supporting ones.
- Provider arms: deterministic mock arm (pipeline check, never reported as a model result) and replay arm of stored redacted Round 5 responses (R6-106/R6-107), both 0 USD with zero outbound connections; replay evidence covers the recorded model versions, prompts and dates only; cells without a stored response are missing, never synthesised. Every entry with a replay arm is coverage-gated: it states its gate on the E33 replay census (or names the existing dataset it reads, such as the MG-286 cells in E56) and runs its contrast only on exact-bound cells. A paid or live-local arm is an optional extension (not part of pass; needs a new owner cap). No silent provider fallback; no automatic resend of uncertain requests.
- Outcomes: support, null, contrary, `not_estimable` (the data the primary needs do not exist, for example no stored responses for an arm) or `not_run` (a declared gate was not met). A not-estimable result is never reported as null or as 'not distinguished': null means the analysis ran on data and found no effect at the stated MDE.
- Units: n counts distinct cases (briefs, songs, prompts, cells); repeats of a deterministic run are a determinism check reported separately, never extra trials.
- Run of record: each experiment feature's registered run is the run of record; the evidence-release pipeline re-executes it and reuses outputs by hash when inputs match, and reports any difference as a finding.
- Approvals: no entry waits for a person; every decision a product step would ask for (accepting a plan value, a flagged merge, an order profile) is an explicit flag or field named in the entry and recorded in the manifest.
- Studio CLI: every run goes through the R6-002 runner, which calls only the studio CLI (R6-061) with JSON in and out and stable exit codes, so a Claude Code session can script every entry end to end.
- Offline default: zero outbound connections in offline entries; mg_core stays Qt-free.

## Index

| Entry | Title | Features | Cost |
|---|---|---|---|
| [E01](#e01) | X1b local determinism census and /fp ablation | R6-022 | offline |
| [E02](#e02) | Plan ablation suite (offline) | R6-053 | offline |
| [E03](#e03) | X3b compiled-song parameter adherence | R6-054 | offline |
| [E04](#e04) | Within-song detector calibration against planted labels | R6-020 | offline |
| [E05](#e05) | Validator error rates | R6-021 | offline |
| [E06](#e06) | X4b edit contracts under several principals | R6-031 | offline |
| [E07](#e07) | X5b MIDI export roundtrip | R6-028 | offline |
| [E08](#e08) | X8 kill-and-recover over real histories | R6-026 | offline |
| [E09](#e09) | Seed variance of metrics and composite | R6-050 | offline |
| [E10](#e10) | Composite exploitation probe | R6-051 | offline |
| [E11](#e11) | X7b selection comparison and missingness audit | R6-052 | offline |
| [E12](#e12) | Shared bible vs independent songs: B-vs-C contrast on the E31 runs | R6-057 | offline |
| [E13](#e13) | Telemetry and stored-attempt mining | R6-046 | offline |
| [E14](#e14) | RQ12 mocked provider fault grid | R6-033 | offline |
| [E15](#e15) | Canary egress test | R6-048 | offline |
| [E16](#e16) | Plan-element perturbation on recorded LLM plans (MG-286 stored MGL) | R6-024 | offline |
| [E17](#e17) | Seam baseline | R6-055 | offline |
| [E18](#e18) | RQ01 readiness: plan vs direct notes vs checked LLM (mock; replay gated on E33) | R6-038, R6-035 | offline |
| [E19](#e19) | RQ04 readiness: roles vs single agent (mock; replay gated on E33) | R6-039, R6-034 | offline |
| [E20](#e20) | RQ05 readiness: seeded-fault diagnosis (mock; replay gated on E33) | R6-040, R6-036 | offline |
| [E21](#e21) | Repair vs resample vs self-critique readiness (mock; replay gated on E33) | R6-041, R6-037 | offline |
| [E22](#e22) | Local Qwen configuration spread readiness (mock; replay gated on E33) | R6-042 | offline |
| [E23](#e23) | CLI-GUI parity and determinism of studio actions | R6-073 | offline |
| [E24](#e24) | Script-mode transactional integrity and replay | R6-074 | offline |
| [E25](#e25) | Catalog sufficiency and provider-state honesty | R6-075 | offline |
| [E26](#e26) | End-to-end autonomous rerun reproducibility | R6-087 | offline |
| [E27](#e27) | Drift check sensitivity on planted manuscript edits | R6-088 | offline |
| [E28](#e28) | Kill-and-resume of the evidence pipeline | R6-089 | offline |
| [E29](#e29) | Autonomous loop vs one-shot best-of-N at matched compute | R6-097 | offline |
| [E30](#e30) | Stop-rule ablation and round curves per constraint family | R6-098 | offline |
| [E31](#e31) | Album coherence: album loop vs shared bible vs independent songs | R6-104 | offline |
| [E32](#e32) | Near-duplicate guard calibration and album duplicate rate | R6-105 | offline |
| [E33](#e33) | Replay fidelity census of recorded Round 5 provider sessions | R6-112 | offline |
| [E34](#e34) | Injection containment against a worst-case scripted model | R6-118 | offline |
| [E35](#e35) | Schema fuzz rejection census on both tool paths | R6-119 | offline |
| [E36](#e36) | Tool-safety enforcement census (propose-only, subsets, limits) | R6-120 | offline |
| [E37](#e37) | Executable red-team battery | R6-134 | offline |
| [E38](#e38) | Joint entailment of claim reasons on shared fixtures | R6-135 | offline |
| [E39](#e39) | Multiverse re-analysis of the offline Round 6 primaries | R6-128 | offline |
| [E40](#e40) | Statistics tooling calibration by simulation | R6-127 | offline |
| [E41](#e41) | Metamorphic census of metrics, engines and analyzers | R6-143 | offline |
| [E42](#e42) | Brief-perturbation robustness of the plan path | R6-144 | offline |
| [E43](#e43) | Known-groups and graded sensitivity of metrics to their constructs | R6-148 | offline |
| [E44](#e44) | Multitrait-multimethod matrix and effective number of metrics | R6-149 | offline |
| [E45](#e45) | Cost and token model calibration against the Round 5 spend ledger | R6-156 | offline |
| [E46](#e46) | Performance scaling census of engines, analysis and the song pipeline | R6-157 | offline |
| [E47](#e47) | Critique counterfactual fault recall | R6-163 | offline |
| [E48](#e48) | Critique checker validity, stored-critique support and explanation consistency | R6-164 | offline |
| [E49](#e49) | MGL grammar-fuzz census | R6-174 | offline |
| [E50](#e50) | Diagnostic information and fix effectiveness (mock and replay) | R6-175 | offline |
| [E51](#e51) | Theory-checker precision, recall and disagreement | R6-179 | offline |
| [E52](#e52) | Key-estimation accuracy, agreement and chord-map circularity | R6-180 | offline |
| [E53](#e53) | Replay identity census of research-authored experiment scripts | R6-193 | offline |
| [E54](#e54) | Guard refusal census on the generated out-of-policy corpus | R6-194 | offline |
| [E55](#e55) | CLI-vs-MCP route parity census | R6-195 | offline |
| [E56](#e56) | Observational re-analysis of the MG-286 recorded arms (P001..P030) | R6-198 | offline |

## E01

**X1b local determinism census and /fp ablation**

- **Research question**: Is offline realisation byte-identical across repeated runs and across two build configurations of the installed MSVC toolchain on this machine, and does the /fp mode matter?
- **Claims and reasons**: C20-R1, C03-R4, C20-R3
- **Features**: R6-022
- **Design (arms, baselines, ablations)**: Arms (all local, same machine, same installed toolchain): (1) Release build; (2) the Qt-free core-only Release build tree (second build configuration); (3) a /fp:fast probe build (ablation). Baseline: arm 1 run twice (same-build repeat). A second toolchain or machine arm (CI runner or VS 2022 Build Tools side by side) is an optional extension (not part of pass; needs network, CI minutes or an install, so a separate owner decision).
- **Units, sample size and power or precision**: All engine fixtures plus 24 R6-004 MGL songs x 3 seeds (census). Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Primary metric**: SMF sha256 identity rate arm 1 vs arm 2 (two build configurations, same toolchain).
- **Secondary metrics**: Identity rate arm 1 repeat; identity rate arm 1 vs /fp:fast; metric-value identity (all registry metrics) arm 1 vs 2; per-engine mismatch list.
- **Analysis plan**: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Mismatches are classified by engine and first differing event.
- **Stopping rule**: Stop after the full census; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any arm 1 repeat or arm 1 vs arm 2 SMF mismatch (both use the same compiler and /fp mode, so no flag difference can explain it).
- **Back to the paper if supported**: C20 may say identity holds across repeated runs and two build configurations of one recorded toolchain on one machine (not across compilers or machines), and state the /fp result.
- **Back to the paper if null**: Not applicable for a census; an incomplete census is reported as incomplete and C20 keeps the one-build wording.
- **Back to the paper if contrary**: C20-R1 narrows to one build configuration; mismatching engines are named in the paper.

## E02

**Plan ablation suite (offline)**

- **Research question**: Does each plan element (form, THEME reuse, FOLLOW HARMONY, REGISTER, role context) improve the plan-adherence it is meant to control?
- **Claims and reasons**: C02-R1, C17-R1, C15-R4, C15-R3
- **Features**: R6-053
- **Design (arms, baselines, ablations)**: Arms: full plan (baseline) vs five ablations, one element removed each: flat single SECTION; THEME stripped; FOLLOW HARMONY stripped; REGISTER off; engine-dependency ablation (bass and chord engines no longer follow the plan's harmony and role assignments; the offline path has no LLM role context, so 'role context' is defined on the engines). Plus a looped-control arm (one section repeated) for the loop-vs-form check. Ablated files are mechanical MGL rewrites frozen before the run; all runs through the studio CLI (R6-061).
- **Units, sample size and power or precision**: 24 R6-004 songs/briefs x 5 seeds; unit = brief (seed mean). Paired design; with n=24 Wilcoxon signed-rank has about 0.8 power for a standardised paired effect of 0.75 at Holm-adjusted alpha 0.01 (5 contrasts).
- **Primary metric**: Element-specific adherence pass rate from R6-007 (per ablation the field the element controls: section structure, motif recurrence, chord fit, register collisions, plan-following of bass and chords), paired difference full minus ablated.
- **Secondary metrics**: Seam metrics, motif_recurrence, chord_tone_ratio, register_collisions, crossings; loop-vs-form separation of repetition metrics (AUC with bootstrap CI).
- **Analysis plan**: Wilcoxon signed-rank per contrast, Holm across the 5 contrasts at alpha 0.05; Hodges-Lehmann shift with bootstrap 95% CI (10,000, seed 20261203). Secondaries Holm within family.
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: An element whose removal does not lower its own adherence measure (Holm p >= 0.05 or CI includes 0).
- **Back to the paper if supported**: C02/C17/C15 may cite which plan elements measurably control their target fields offline.
- **Back to the paper if null**: The element is described as declared but not shown to matter; the paper drops any implied benefit.
- **Back to the paper if contrary**: Removing the element improves adherence: the paper reports it and the element's role is questioned.

## E03

**X3b compiled-song parameter adherence**

- **Research question**: Do settable parameters (density, energy, swing, velocity, TENSION) move their measured counterparts monotonically, including fractional values?
- **Claims and reasons**: C03-R2, C16-R1, C16-R3, C17-R4
- **Features**: R6-054
- **Design (arms, baselines, ablations)**: Grid over each parameter (11 levels incl. fractional) on fixed songs; baseline: shuffled pairing of set and measured values (permutation null); interaction arm TENSION x ENERGY (3x3).
- **Units, sample size and power or precision**: 8 songs x 11 levels x 3 seeds per parameter. Spearman rho per song; precision: bootstrap CI half-width <= 0.1 at rho near 0.9 with 33 points per song.
- **Primary metric**: Median per-song Spearman rho between set and measured value, per parameter.
- **Secondary metrics**: Dead-zone detection (adjacent levels with identical output); interaction coefficient; fraction of parameter changes with no effect.
- **Analysis plan**: Median rho with percentile bootstrap CI (songs resampled); permutation test against shuffled pairing; Holm across parameters.
- **Stopping rule**: Fixed grid.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Median rho < 0.9 for a parameter, or any dead zone remains after R6-015.
- **Back to the paper if supported**: C16 may say parameters are settable and act monotonically within the tested range.
- **Back to the paper if null**: Parameter is listed as weakly controlled; claim limited.
- **Back to the paper if contrary**: A parameter acts against its name: reported and the parameter text corrected.

## E04

**Within-song detector calibration against planted labels**

- **Research question**: What are the recall and false-positive rates of the all-voices motif finder, the development detector and the originality screen on planted transforms?
- **Claims and reasons**: C15-R2, C18-R2, C19-R2, C14-R3
- **Features**: R6-020
- **Design (arms, baselines, ablations)**: Planted transforms (R6-018) with labels from construction. Negatives from three sources so one author's style does not set the false-positive rate: (a) unrelated independent R6-004 songs, (b) engine-generated songs from other generator families, (c) the MG-286 stored MGL files (LLM-written, .autonomy/evidence/MG-286/*/mgl/). Calibration split (thresholds may be tuned) and test split (frozen) 50/50 by song, using the same frozen split and seed list as E32. Scope disjoint from E32: E04 owns the within-song detectors (R6-019 motif finder, R6-016 development detector, R6-008 screen); the album near-duplicate guard (R6-102) and its comparison detectors are calibrated only in E32.
- **Units, sample size and power or precision**: Test split of 12 songs x 7 transforms x 4 sizes = 336 positives; negatives per source reported separately (at least 112 per source, 336 in total); unit for intervals = planted case, clustered by song for bootstrap; Wilson half-width about 0.05 at rate 0.8.
- **Primary metric**: Recall at the shipped threshold on the test split, per detector (one primary per detector; detectors reported separately, Holm across detectors for comparisons to 0.8).
- **Secondary metrics**: False-positive rate per negative source; recall by transform type; ROC AUC; calibrated threshold from the calibration split.
- **Analysis plan**: Wilson 95% intervals; AUC with bootstrap CI; threshold chosen on calibration split only.
- **Stopping rule**: Fixed sets.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Recall below 0.5 for any transform type the paper says is detected.
- **Back to the paper if supported**: C15/C18/C19 may state measured recall and FP rates with intervals.
- **Back to the paper if null**: Rates reported with wide intervals; claim says detection rate unknown beyond literal matches.
- **Back to the paper if contrary**: Detector fails on claimed types: claims narrowed to literal recurrence.

## E05

**Validator error rates**

- **Research question**: How often do parse, semantic and lint checks pass invalid MGL or reject valid MGL, and are malformed patches visible on the patch path?
- **Claims and reasons**: C05-R2, C05-R3, C01-R2
- **Features**: R6-021
- **Design (arms, baselines, ablations)**: Seeded edits of known-valid songs: 12 invalid classes and 6 valid-but-unusual classes; labels from construction.
- **Units, sample size and power or precision**: 50 items per class (900 total); Wilson half-width <= 0.14 per class, <= 0.03 overall.
- **Primary metric**: Overall false-pass rate on invalid items.
- **Secondary metrics**: False-reject rate on valid items; per-class rates; patch-path visibility rate.
- **Analysis plan**: Wilson intervals; per-class rates listed without testing.
- **Stopping rule**: Fixed set.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: False-pass rate upper Wilson bound above 0.05.
- **Back to the paper if supported**: C05 may cite measured validator error rates.
- **Back to the paper if null**: n/a for estimation; report as measured.
- **Back to the paper if contrary**: High false-pass: C05 checking claims narrowed to named classes.

## E06

**X4b edit contracts under several principals**

- **Research question**: Do disjoint proposals from several principals commit without false refusal, and is no accepted change lost?
- **Claims and reasons**: C07-R1, C04-R4
- **Features**: R6-031
- **Design (arms, baselines, ablations)**: Scripted CLI and MCP principals; disjoint, adjacent and overlapping proposals; locks on and off; semantic merge check on (R6-030).
- **Units, sample size and power or precision**: 300 proposal pairs per condition; lost-change census.
- **Primary metric**: False-refusal rate for disjoint proposals.
- **Secondary metrics**: Lost accepted changes (census, expected 0); semantic flags per merge; stale refusals.
- **Analysis plan**: Wilson intervals; lost changes as census.
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any lost accepted change, or false-refusal upper bound above 0.1.
- **Back to the paper if supported**: C07 may report measured refusal cost.
- **Back to the paper if null**: Report rates; claim unchanged.
- **Back to the paper if contrary**: Lost change found: C07 corrected and a bug filed.

## E07

**X5b MIDI export roundtrip**

- **Research question**: Which note, tempo and metre information survives export and re-import, measured by two comparison methods?
- **Claims and reasons**: C08-R2, C08-R4, C08-R1
- **Features**: R6-028
- **Design (arms, baselines, ablations)**: Export SMF and MusicXML, re-import with MidiGenesis through the studio CLI; methods: exact event diff and onset/pitch F1. A third-party reader arm is an optional extension (not part of pass; no download in Round 6).
- **Units, sample size and power or precision**: All engine fixtures plus R6-004 songs (census). Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Primary metric**: Fraction of notes round-tripped exactly (SMF).
- **Secondary metrics**: Tempo and metre map identity; MusicXML note F1; drop-report agreement with R6-027.
- **Analysis plan**: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any unreported difference (present in the diff but absent from the drop report).
- **Back to the paper if supported**: C08 may say differences are enumerable and listed.
- **Back to the paper if null**: n/a (census).
- **Back to the paper if contrary**: Unreported differences: C08 narrowed.

## E08

**X8 kill-and-recover over real histories**

- **Research question**: After abrupt process termination during scripted histories, are all accepted revisions recovered intact?
- **Claims and reasons**: C09-R1, C09-R2, C07-R2
- **Features**: R6-026
- **Design (arms, baselines, ablations)**: Kill points sampled uniformly in time during commit, autosave, promote, merge; recover and verify hashes. A power-cut arm is an optional extension (not part of pass).
- **Units, sample size and power or precision**: 400 kills; with 0 losses the Wilson upper bound on loss rate is about 0.01.
- **Primary metric**: Accepted-revision loss count.
- **Secondary metrics**: Recovery time; partial-write detection rate.
- **Analysis plan**: Census count with Wilson interval.
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any accepted revision lost or corrupted.
- **Back to the paper if supported**: C09 may cite measured recovery with its interval (process kill, not power loss).
- **Back to the paper if null**: n/a.
- **Back to the paper if contrary**: Loss found: C09 corrected; bug filed.

## E09

**Seed variance of metrics and composite**

- **Research question**: How large is seed-to-seed variance relative to between-brief variance for each metric and the composite?
- **Claims and reasons**: C13-R4, C13-R1
- **Features**: R6-050
- **Design (arms, baselines, ablations)**: Same generator spec, 20 seeds per brief; no arms.
- **Units, sample size and power or precision**: 24 briefs x 20 seeds; ICC precision: bootstrap CI half-width about 0.1.
- **Primary metric**: ICC(1) of the composite (between-brief share of variance).
- **Secondary metrics**: Per-metric ICC; per-metric seed SD.
- **Analysis plan**: One-way random-effects ICC with brief-cluster bootstrap CI.
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Composite ICC < 0.5 (seed noise dominates brief differences).
- **Back to the paper if supported**: C13 may report the variance share and require seed intervals.
- **Back to the paper if null**: n/a (estimation).
- **Back to the paper if contrary**: Seed noise dominates: single-seed comparisons removed from the paper.

## E10

**Composite exploitation probe**

- **Research question**: Does optimising the composite raise it while adherence or guard metrics degrade, with and without guards?
- **Claims and reasons**: C13-R3
- **Features**: R6-051
- **Design (arms, baselines, ablations)**: Campaign arms: unguarded vs guarded (R6-012); baseline: random search with equal evaluations.
- **Units, sample size and power or precision**: 24 songs x 3 seeds per arm; paired by song.
- **Primary metric**: Fraction of runs where composite rises while R6-007 adherence pass rate falls (unguarded arm).
- **Secondary metrics**: Same in guarded arm; difference guarded minus unguarded.
- **Analysis plan**: Wilson interval for the primary; paired difference with McNemar exact test.
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Primary fraction is 0 with upper bound < 0.05 (no exploitation observed).
- **Back to the paper if supported**: C13 may cite exploitation as observed and guards as reducing it (if paired test supports).
- **Back to the paper if null**: Guards show no difference: reported.
- **Back to the paper if contrary**: Guards increase exploitation: reported and guards revised.

## E11

**X7b selection comparison and missingness audit**

- **Research question**: Do Pareto, composite, Chebyshev and weight-sweep selection pick candidates with different adherence, and how often are objectives missing?
- **Claims and reasons**: C14-R1, C14-R2, C14-R4
- **Features**: R6-052
- **Design (arms, baselines, ablations)**: Same candidate pools ranked by four rankers; objective-conflict diagnostic recorded per pool.
- **Units, sample size and power or precision**: 48 pools of 32 candidates; paired by pool.
- **Primary metric**: Adherence pass rate (R6-007) of the top-ranked candidate, Pareto vs composite.
- **Secondary metrics**: Chebyshev and sweep vs composite; missingness rate per pool; Kendall tau of objectives.
- **Analysis plan**: Exact McNemar on paired top-pick pass; Holm across the 3 comparisons.
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Pareto top-pick adherence not different from composite (Holm p >= 0.05).
- **Back to the paper if supported**: C14 may say selection rule changes outcomes, with conflict diagnostic.
- **Back to the paper if null**: Paper states rankers did not differ on adherence on these pools.
- **Back to the paper if contrary**: Composite beats Pareto: reported.

## E12

**Shared bible vs independent songs: B-vs-C contrast on the E31 runs**

- **Research question**: On the albums E31 already generates, does a shared album bible alone (E31 arm B) raise cross-track motif links over independent songs (E31 arm C), and does arm B's order score above its shuffled-order distribution under a named order profile?
- **Claims and reasons**: C18-R1, C18-R3
- **Features**: R6-057
- **Design (arms, baselines, ablations)**: Preregistered contrast arm B (shared bible, songs realised independently, sequenced by classic-v1) vs arm C (independent songs, no bible) on E31's frozen outputs, reused by hash; no new generation and no second analysis of the E31 primary. Arc check: arm B's classic-v1 order vs all 720 orders of the same six songs under the explicitly named `classic-v1` profile (R6-056). The album loop (arm A) is E31's question, not this entry's.
- **Units, sample size and power or precision**: 12 album briefs x 3 seeds x 6 tracks per arm (E31's units); unit = album brief (seed mean); paired by album brief. Precision-only at this n: exact Wilcoxon with n=12 reaches 0.8 power only near a standardised paired effect of 0.9; the MDE at n=12 is reported.
- **Primary metric**: Held-out cross-track motif link rate minus its chance baseline (R6-019 detector, E31's definition), B minus C.
- **Secondary metrics**: Palette conformity (R6-056) B vs C; percentile of arm B's order among its 720 orders; duplication screen hits per album.
- **Analysis plan**: Exact Wilcoxon signed-rank on paired album means; Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed 20261203, album briefs resampled); Holm for secondaries.
- **Stopping rule**: Fixed n (E31's); no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Link rate over chance not higher with the bible than without (p >= 0.05 or CI includes 0).
- **Back to the paper if supported**: C18 may cite that a shared bible alone raised held-out cross-track links over independent songs offline, at precision n=12.
- **Back to the paper if null**: C18 says a shared bible alone showed no link gain at n=12 albums (MDE stated); album constraints are declared and checked.
- **Back to the paper if contrary**: Independent songs link more: reported; the bible's role in C18 is questioned.

## E13

**Telemetry and stored-attempt mining**

- **Research question**: From existing logs and stored attempts: what are cap-hit, refusal, malformed and repair-recovery rates per provider and call class?
- **Claims and reasons**: C12-R1, C12-R3, C11-R4, C01-R2
- **Features**: R6-046
- **Design (arms, baselines, ablations)**: Observational census of existing redacted audit logs and MG-624 drafts; no new calls.
- **Units, sample size and power or precision**: All existing records (census); rates with Wilson intervals; n reported per cell.
- **Primary metric**: Repair-turn recovery rate of malformed or inadmissible plans.
- **Secondary metrics**: Cap-hit rate per call class; refusal rate per provider; stop-reason table.
- **Analysis plan**: Wilson intervals; no inferential comparison across providers (observational).
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Repair recovers fewer than half of failures.
- **Back to the paper if supported**: C01/C12 may cite observed rates as observational.
- **Back to the paper if null**: Too few records: reported as such.
- **Back to the paper if contrary**: Rates contradict paper text: text corrected.

## E14

**RQ12 mocked provider fault grid**

- **Research question**: For each fault type and retry policy, does the product end in the documented state, without silent switch or automatic resend of uncertain requests?
- **Claims and reasons**: C12-R3, C11-R4
- **Features**: R6-033
- **Design (arms, baselines, ablations)**: 7 fault types x 3 policies on the fault-injection decorator over the scripted mock provider (R6-032); deterministic.
- **Units, sample size and power or precision**: 21 distinct cells (census); n = 21 distinct cases, not repeats. Each cell is also run 10 times as a separate determinism check (identical outcome required), reported separately and never counted as extra trials. Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Primary metric**: Fraction of cells ending in the documented terminal state.
- **Secondary metrics**: Silent switches (expected 0); automatic resends of uncertain requests (expected 0); budget left reserved.
- **Analysis plan**: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any silent switch, automatic resend of an uncertain request, or undocumented terminal state.
- **Back to the paper if supported**: C12 may cite the fault grid as passed.
- **Back to the paper if null**: n/a.
- **Back to the paper if contrary**: Deviation found: C12 corrected; bug filed.

## E15

**Canary egress test**

- **Research question**: During full offline runs, does any canary string leave the process, and do enabled-provider runs send only declared categories?
- **Claims and reasons**: C10-R1, C10-R3, C10-R4
- **Features**: R6-048
- **Design (arms, baselines, ablations)**: Offline runs with canaries in briefs and notes; mock-provider runs through a logging loopback mock. Primary egress observation out of process and without administrator rights: the runner polls `Get-NetTCPConnection -OwningProcess <pid>` and `Get-NetUDPEndpoint -OwningProcess <pid>` every 100 ms for every studio CLI process and records each non-loopback endpoint; the in-process network counters (MG-292) are a secondary check, since they cannot see a connection the product does not know it makes. Polling can miss connections shorter than the interval (stated as a limit). An OS packet capture arm is an optional extension (not part of pass).
- **Units, sample size and power or precision**: 24 briefs x full offline flow (census). Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Primary metric**: Count of non-loopback endpoints observed by out-of-process polling plus canary occurrences outside loopback in offline runs.
- **Secondary metrics**: In-process network counter census; payload category census on mock runs; transcript content census.
- **Analysis plan**: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any outbound connection or canary egress in an offline run.
- **Back to the paper if supported**: C10 may cite measured offline behaviour (out-of-process endpoint polling at 100 ms plus in-process counters; no OS-level capture in the pass).
- **Back to the paper if null**: n/a.
- **Back to the paper if contrary**: Egress found: C10 corrected; bug filed.

## E16

**Plan-element perturbation on recorded LLM plans (MG-286 stored MGL)**

- **Research question**: When the recorded LLM-written plans are held fixed and one plan element is removed downstream of the last model turn, does each element lower the adherence field it is meant to control?
- **Claims and reasons**: C02-R1, C17-R1, C20-R4, C03-R4
- **Features**: R6-024
- **Design (arms, baselines, ablations)**: Inputs: the MG-286 accepted MGL files (.autonomy/evidence/MG-286/real-claude-20261201T2103Z/mgl/: claude-direct-mgl and claude-tools; .autonomy/evidence/MG-286/real-qwen-ctx66048-20261202T0220Z/mgl/: local-llm and local-llm-tools), each checked against its cells.jsonl mgl_sha256. Arms: recorded plan (baseline) vs the R6-110 frozen plan-element ablations applied to the plan text (strip THEME, FOLLOW HARMONY, REGISTER, SECTION structure), re-realised with the cell seed through the studio CLI and scored by R6-007. No provider call: every perturbation sits after the last model turn. Replay fidelity of provider sessions is E33's question and is not repeated here; E02 runs the same ablations on agent-written songs (disjoint inputs).
- **Units, sample size and power or precision**: Unit = MG-286 prompt (P001..P030; seed mean), paired recorded vs ablated, analysed per provider stratum (Claude files, Qwen files) and never pooled across providers; achieved n per stratum = prompts with at least one accepted plan, stated. With n=30 an exact Wilcoxon has about 0.8 power near a standardised paired effect of 0.55 at alpha 0.05; the MDE at the achieved n is reported per stratum.
- **Primary metric**: Element-specific adherence pass rate (R6-007 field the element controls), recorded minus ablated, Claude stratum.
- **Secondary metrics**: Same in the Qwen stratum; re-realisation identity of the unperturbed plan vs the recorded midi_sha256 (integrity check, reported as a census); count of elements absent from the recorded plan (cannot be ablated, listed).
- **Analysis plan**: Exact Wilcoxon signed-rank per element, Holm across the 4 elements within the Claude stratum; Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed 20261203, prompts resampled); Qwen stratum Holm within itself; integrity census with Wilson interval.
- **Stopping rule**: Fixed n (the stored files); no interim looks; no new calls.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: An element whose removal does not lower its own adherence field in the Claude stratum (Holm p >= 0.05 or CI includes 0).
- **Back to the paper if supported**: C02/C17 may say the named plan elements control their target fields in plans written by the recorded model versions (observational inputs, one prompt kit).
- **Back to the paper if null**: The element is described as declared in LLM-written plans with no measured control at this n (MDE stated).
- **Back to the paper if contrary**: Removing the element raises adherence: reported; the element's role in LLM-written plans is questioned.

## E17

**Seam baseline**

- **Research question**: Do the boundary-aware engines improve seam measures that were frozen before the engines were built and that the engines cannot see?
- **Claims and reasons**: C02-R3, C17-R3
- **Features**: R6-055
- **Design (arms, baselines, ablations)**: Arms: current engines (baseline) vs boundary-aware melody (R6-200) and transition (R6-201) engines; same plans and seeds; runs through the studio CLI. Measures are held out: R6-014 froze the seam metric contract before R6-200/R6-201 started, and the engines may not call the seam metrics or R6-177's cadence classifier (governance check).
- **Units, sample size and power or precision**: 24 songs x 5 seeds; paired by song; same power argument as E02 for one contrast at alpha 0.05 (d about 0.6).
- **Primary metric**: Cadence-at-boundary rate on realised notes by R6-177's cadence classifier (authentic or half cadence at section ends), paired difference boundary-aware minus current.
- **Secondary metrics**: Pitch jump and density step at seams; harmonic continuity; within-section metrics unchanged (non-inferiority, margin 0.05).
- **Analysis plan**: Wilcoxon signed-rank; Hodges-Lehmann CI; Holm for secondaries.
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: No improvement on the held-out cadence measure (p >= 0.05).
- **Back to the paper if supported**: C02/C17 may cite a seam improvement on a held-out diagnostic.
- **Back to the paper if null**: Seams described as unmeasured benefit.
- **Back to the paper if contrary**: Worse seams: reported; modes stay off.

## E18

**RQ01 readiness: plan vs direct notes vs checked LLM (mock; replay gated on E33)**

- **Research question**: Can the comparison of an LLM writing an MGL plan compiled by engines (A) with the LLM writing notes directly (B) and with direct notes plus the same checks and best-of-k at matched calls (C) be executed end to end offline, and do stored recordings exist to estimate it?
- **Claims and reasons**: C01-R1, C03-R1, C01-R2, C01-R3
- **Features**: R6-038, R6-035
- **Design (arms, baselines, ablations)**: Arms: A plan+compile; B direct notes; C B plus lint, verifiers and best-of-k (matched calls). Baseline: offline parser plan from the same brief. Readiness entry, not a confirmatory test. The mock arm (R6-032) runs every arm end to end through the studio CLI (R6-061) as a pipeline check and is never analysed as model evidence. The replay arm is coverage-gated on the E33 replay census (R6-112): it runs only on cells whose recordings are exact-bound (strict request hash, R6-107) and first reports the coverage table (arm x brief: exact-bound, rebuilt, uncovered). Round 5 stored only metadata (no reply bodies) for these arms and never ran them on the R6-004 briefs, so expected coverage is zero. An uncovered cell is missing, counted and listed, never filled by mock, by a rebuilt request or by a live call. The recorded-arm comparison that does exist (MG-286 direct MGL vs MGL with tools vs A4) is E56, which is observational and is not RQ01.
- **Units, sample size and power or precision**: Coverage census over 24 R6-004 briefs x 3 arms x the providers present in exact-bound cassettes; expected coverage 0 (no stored responses for B or C, and none on R6-004 briefs). Gate: the registered contrast runs only if E33 binds at least 10 exact-bound paired units; otherwise the outcome is `not_estimable: no stored responses for this arm` with the coverage table as the reason (never null, never 'not distinguished'). If gated in, the MDE at the achieved n is computed with the runner's statistics package before the analysis and reported.
- **Primary metric**: Readiness: mock-arm completion of all three arms plus the coverage table. Conditional (only if gated in): brief-level stacked-constraint satisfaction (all R6-007 fields pass), A vs C.
- **Secondary metrics**: Conditional: A vs B; malformed/refusal rate per arm; plan-vs-brief field agreement vs offline parser; cost per satisfied brief.
- **Analysis plan**: Readiness: completion census and coverage table. Conditional: exact McNemar A vs C (primary), Holm for secondaries; Wilson intervals per arm.
- **Stopping rule**: Single pass over the frozen E33 census; no new calls; no re-run to change n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Arms: deterministic mock (R6-032, 0 USD, pipeline check only, never reported as a model result) and replay (R6-106/R6-107, 0 USD) of stored redacted Round 5 responses with their recorded model ids, gated on the E33 census; zero outbound connections; no silent provider fallback or switch; no automatic resend of uncertain requests; replay evidence covers the recorded model versions, prompts and dates only. A paid or live-local arm is an optional extension (not part of pass; needs a new owner cap).
- **Cost class**: offline
- **Falsifier**: Readiness falsifier: any arm fails to complete on the mock through the studio CLI, the coverage table is missing, or an uncovered cell is filled. Conditional (only if gated in): A does not beat C (p >= 0.05 or C higher).
- **Back to the paper if supported**: Pipeline ready and coverage stated; if gated in and supported, C01 may say the plan layer adds adherence beyond checking, for the recorded model versions and prompts only.
- **Back to the paper if null**: Not estimable: no stored responses for this arm (coverage n stated from the E33 census); C01 keeps its current wording and names the comparison as untested; never reported as 'not distinguished' or as a null result.
- **Back to the paper if contrary**: Gated-in contrast shows C beats A: C01 revised to credit checking, not the plan. A mock-arm failure is a bug, fixed and re-run as a logged deviation.

## E19

**RQ04 readiness: roles vs single agent (mock; replay gated on E33)**

- **Research question**: Can the matched-budget comparison of specialised roles with one agent using the same tools be executed end to end offline, and do stored recordings exist to estimate it?
- **Claims and reasons**: C04-R1, C04-R3
- **Features**: R6-039, R6-034
- **Design (arms, baselines, ablations)**: Arms: role team vs single agent (R6-034, tool list frozen in docs/round6/contracts/single-agent-tools.json); same partition, tools, budget. Readiness entry, not a confirmatory test. The mock arm (R6-032) runs every arm end to end through the studio CLI (R6-061) as a pipeline check and is never analysed as model evidence. The replay arm is coverage-gated on the E33 replay census (R6-112): it runs only on cells whose recordings are exact-bound (strict request hash, R6-107) and first reports the coverage table (arm x brief: exact-bound, rebuilt, uncovered). Round 5 stored only metadata (no reply bodies) for these arms and never ran them on the R6-004 briefs, so expected coverage is zero. An uncovered cell is missing, counted and listed, never filled by mock, by a rebuilt request or by a live call. The single-agent arm is new in Round 6, so no stored response can exist for it.
- **Units, sample size and power or precision**: Coverage census over 24 R6-004 briefs x 2 arms; expected coverage 0 for the single-agent arm. Gate: the registered contrast runs only if E33 binds at least 10 exact-bound paired units; otherwise the outcome is `not_estimable: no stored responses for this arm` with the coverage table as the reason (never null, never 'not distinguished'). If gated in, the MDE at the achieved n is computed with the runner's statistics package before the analysis and reported.
- **Primary metric**: Readiness: mock-arm completion of both arms plus the coverage table. Conditional: brief-level adherence pass (R6-007), roles vs single.
- **Secondary metrics**: Conditional: cost; critic flags; role-plan adherence per track.
- **Analysis plan**: Readiness: completion census and coverage table. Conditional: exact McNemar; Holm for secondaries.
- **Stopping rule**: Single pass over the frozen E33 census; no new calls.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Arms: deterministic mock (R6-032, 0 USD, pipeline check only, never reported as a model result) and replay (R6-106/R6-107, 0 USD) of stored redacted Round 5 responses with their recorded model ids, gated on the E33 census; zero outbound connections; no silent provider fallback or switch; no automatic resend of uncertain requests; replay evidence covers the recorded model versions, prompts and dates only. A paid or live-local arm is an optional extension (not part of pass; needs a new owner cap).
- **Cost class**: offline
- **Falsifier**: Readiness falsifier: an arm fails on the mock, the coverage table is missing, or an uncovered cell is filled. Conditional: roles not better (p >= 0.05).
- **Back to the paper if supported**: Pipeline ready and coverage stated; if gated in and supported, C04 may say roles add adherence at matched budget, for the recorded model versions only.
- **Back to the paper if null**: Not estimable: no stored responses for this arm (coverage n stated from the E33 census); C04 keeps its current wording and names the comparison as untested; never reported as 'not distinguished' or as a null result.
- **Back to the paper if contrary**: Gated-in contrast shows the single agent better: C04 revised.

## E20

**RQ05 readiness: seeded-fault diagnosis (mock; replay gated on E33)**

- **Research question**: Can the comparison of tool calls, precomputed facts and no tools for localising seeded musical faults be executed and scored end to end offline, and do stored recordings exist to estimate it?
- **Claims and reasons**: C05-R1, C05-R4
- **Features**: R6-040, R6-036
- **Design (arms, baselines, ablations)**: Arms: no tools; precomputed facts; tool calls. Labelled seeded faults (R6-036, planting classes in R6-018's library). Readiness entry, not a confirmatory test. The mock arm (R6-032) runs every arm end to end through the studio CLI (R6-061) as a pipeline check and is never analysed as model evidence. The replay arm is coverage-gated on the E33 replay census (R6-112): it runs only on cells whose recordings are exact-bound (strict request hash, R6-107) and first reports the coverage table (arm x brief: exact-bound, rebuilt, uncovered). Round 5 stored only metadata (no reply bodies) for these arms and never ran them on the R6-004 briefs, so expected coverage is zero. An uncovered cell is missing, counted and listed, never filled by mock, by a rebuilt request or by a live call. The R6-036 fault songs are new, so no stored response can exist for any arm on them.
- **Units, sample size and power or precision**: Coverage census over up to 60 faulted songs x 3 arms; expected coverage 0. Gate: the registered contrast runs only if E33 binds at least 20 exact-bound paired units; otherwise the outcome is `not_estimable: no stored responses for this arm` with the coverage table as the reason (never null, never 'not distinguished'). If gated in, the MDE at the achieved n is computed with the runner's statistics package before the analysis and reported.
- **Primary metric**: Readiness: mock-arm completion and exact scoring of the known answer key, plus the coverage table. Conditional: correct localisation rate, tool calls vs no tools.
- **Secondary metrics**: Conditional: facts vs no tools; classification accuracy; tool-trace failure classes.
- **Analysis plan**: Readiness: completion census and scoring check. Conditional: Cochran Q then exact McNemar pairs with Holm.
- **Stopping rule**: Single pass over the frozen E33 census; no new calls.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Arms: deterministic mock (R6-032, 0 USD, pipeline check only, never reported as a model result) and replay (R6-106/R6-107, 0 USD) of stored redacted Round 5 responses with their recorded model ids, gated on the E33 census; zero outbound connections; no silent provider fallback or switch; no automatic resend of uncertain requests; replay evidence covers the recorded model versions, prompts and dates only. A paid or live-local arm is an optional extension (not part of pass; needs a new owner cap).
- **Cost class**: offline
- **Falsifier**: Readiness falsifier: the mock arm fails, mis-scores the answer key, or an uncovered cell is filled. Conditional: tool calls not better than no tools.
- **Back to the paper if supported**: Pipeline ready and coverage stated; if gated in and supported, C05 may say tools improve diagnosis, for the recorded model versions only.
- **Back to the paper if null**: Not estimable: no stored responses for this arm (coverage n stated from the E33 census); C05 keeps its current wording and names the comparison as untested; never reported as 'not distinguished' or as a null result.
- **Back to the paper if contrary**: Gated-in contrast shows no tools better: reported.

## E21

**Repair vs resample vs self-critique readiness (mock; replay gated on E33)**

- **Research question**: Can the matched-budget comparison of located repair, resampling and self-critique after a failed constraint be executed end to end offline, and do stored recordings exist to estimate it?
- **Claims and reasons**: C06-R1, C06-R3, C02-R4
- **Features**: R6-041, R6-037
- **Design (arms, baselines, ablations)**: Arms: located repair; resample; self-critique (R6-037); rounds 1..4. Readiness entry, not a confirmatory test. The mock arm (R6-032) runs every arm end to end through the studio CLI (R6-061) as a pipeline check and is never analysed as model evidence. The replay arm is coverage-gated on the E33 replay census (R6-112): it runs only on cells whose recordings are exact-bound (strict request hash, R6-107) and first reports the coverage table (arm x brief: exact-bound, rebuilt, uncovered). Round 5 stored only metadata (no reply bodies) for these arms and never ran them on the R6-004 briefs, so expected coverage is zero. An uncovered cell is missing, counted and listed, never filled by mock, by a rebuilt request or by a live call. Round 5 recorded plan-repair turns only as metadata (MG-642 S1 and tests/fixtures/round5 pre-repair files), and resample and self-critique as defined by R6-037 were never recorded.
- **Units, sample size and power or precision**: Coverage census over up to 48 failed-constraint cases x 3 arms; expected coverage 0 for resample and self-critique. Gate: the registered contrast runs only if E33 binds at least 10 exact-bound paired units; otherwise the outcome is `not_estimable: no stored responses for this arm` with the coverage table as the reason (never null, never 'not distinguished'). If gated in, the MDE at the achieved n is computed with the runner's statistics package before the analysis and reported.
- **Primary metric**: Readiness: mock-arm completion with per-round curves plus the coverage table. Conditional: constraint restored without breaking others (R6-017 re-check) by round 2, repair vs resample.
- **Secondary metrics**: Conditional: per-round curves; self-critique vs repair; cost.
- **Analysis plan**: Readiness: completion census and coverage table. Conditional: exact McNemar; Holm across secondaries; curves descriptive.
- **Stopping rule**: Single pass over the frozen E33 census; no new calls.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Arms: deterministic mock (R6-032, 0 USD, pipeline check only, never reported as a model result) and replay (R6-106/R6-107, 0 USD) of stored redacted Round 5 responses with their recorded model ids, gated on the E33 census; zero outbound connections; no silent provider fallback or switch; no automatic resend of uncertain requests; replay evidence covers the recorded model versions, prompts and dates only. A paid or live-local arm is an optional extension (not part of pass; needs a new owner cap).
- **Cost class**: offline
- **Falsifier**: Readiness falsifier: an arm fails on the mock, the coverage table is missing, or an uncovered cell is filled. Conditional: repair not better than resample.
- **Back to the paper if supported**: Pipeline ready and coverage stated; if gated in and supported, C06 may cite located repair benefit, for the recorded model versions only.
- **Back to the paper if null**: Not estimable: no stored responses for this arm (coverage n stated from the E33 census); C06 keeps its current wording and names the comparison as untested; never reported as 'not distinguished' or as a null result.
- **Back to the paper if contrary**: Gated-in contrast shows resample better: C06 revised.

## E22

**Local Qwen configuration spread readiness (mock; replay gated on E33)**

- **Research question**: Can the spread of adherence and refusal rates across prompt wordings and repeated runs for one local configuration be computed end to end offline, and do stored recordings with at least two wordings exist?
- **Claims and reasons**: C11-R1
- **Features**: R6-042
- **Design (arms, baselines, ablations)**: One local Qwen configuration as recorded (runtime and quantisation from the audit); wordings x repeats. Readiness entry, not a confirmatory test. The mock arm (R6-032) runs every arm end to end through the studio CLI (R6-061) as a pipeline check and is never analysed as model evidence. The replay arm is coverage-gated on the E33 replay census (R6-112): it runs only on cells whose recordings are exact-bound (strict request hash, R6-107) and first reports the coverage table (arm x brief: exact-bound, rebuilt, uncovered). Round 5 stored only metadata (no reply bodies) for these arms and never ran them on the R6-004 briefs, so expected coverage is zero. An uncovered cell is missing, counted and listed, never filled by mock, by a rebuilt request or by a live call. MG-286 recorded one prompt kit (one wording) for its Qwen configuration, so the wording spread is expected to be not estimable; the recorded seed-to-seed spread of that configuration is reported descriptively by E56. No LM Studio use.
- **Units, sample size and power or precision**: Coverage census over briefs x wordings x repeats; fewer than 2 recorded wordings for one configuration means not estimable. Gate: the registered contrast runs only if E33 binds at least 10 exact-bound paired units; otherwise the outcome is `not_estimable: no stored responses for this arm` with the coverage table as the reason (never null, never 'not distinguished'). If gated in, the MDE at the achieved n is computed with the runner's statistics package before the analysis and reported.
- **Primary metric**: Readiness: mock-arm completion of the wording x repeat grid plus the coverage table. Conditional: range (max minus min) of brief-level adherence pass rate across wordings.
- **Secondary metrics**: Conditional: refusal rate spread; latency distribution.
- **Analysis plan**: Readiness: completion census and coverage table. Conditional: descriptive with bootstrap CI over briefs.
- **Stopping rule**: Single pass over the frozen E33 census; no LM Studio run.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Arms: deterministic mock (R6-032, 0 USD, pipeline check only, never reported as a model result) and replay (R6-106/R6-107, 0 USD) of stored redacted Round 5 responses with their recorded model ids, gated on the E33 census; zero outbound connections; no silent provider fallback or switch; no automatic resend of uncertain requests; replay evidence covers the recorded model versions, prompts and dates only. A paid or live-local arm is an optional extension (not part of pass; needs a new owner cap).
- **Cost class**: offline
- **Falsifier**: Readiness falsifier: the mock grid fails, the coverage table is missing, or an uncovered cell is filled. Conditional: spread > 0.2 (single-wording results not representative).
- **Back to the paper if supported**: Pipeline ready and coverage stated; if gated in, C11 may report measured spread for the recorded configuration only.
- **Back to the paper if null**: Not estimable: no stored responses for this arm (coverage n stated from the E33 census); C11 keeps its current wording and names the comparison as untested; never reported as 'not distinguished' or as a null result.
- **Back to the paper if contrary**: Gated-in spread is large: paper requires multiple wordings.

## E23

**CLI-GUI parity and determinism of studio actions**

- **Research question**: For every studio action with a CLI equivalent, does the CLI give the same workspace result as the studio's own path on frozen fixtures, and is CLI output byte-identical across repeated runs in fresh processes?
- **Claims and reasons**: C20-R2, C20-R1, C03-R4
- **Features**: R6-073
- **Design (arms, baselines, ablations)**: Arms: (1) CLI `midigenesis_ws studio` call; (2) GUI path: the same action through the studio's controller code in the offscreen parity driver (R6-207 compose groups, R6-208 manage groups); (3) CLI repeat in a fresh process (baseline: same-build repeat). Ablation: CLI `--dry-run` vs committed run (proposed content hash must equal the committed one). Provider actions use the mock (R6-032) and replay arms with the same script and seed in both paths; replay cells exist only where the E33 census (R6-108 cassettes) binds a session, and the mapped action is otherwise run on the mock only, labelled.
- **Units, sample size and power or precision**: Every mapped action in docs/cli/parity-map.json x 24 R6-004 songs x 3 seeds where the action takes a seed (census). Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Primary metric**: Identity rate of revision content hash (and export sha256 for export actions) CLI vs GUI path.
- **Secondary metrics**: CLI repeat identity of stdout bytes with fixed `--clock`; dry-run vs commit hash identity; count of IA actions with no CLI equivalent outside the declared exemptions (expected 0); exit-code agreement with the documented table.
- **Analysis plan**: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Mismatches are classified by action and first differing field.
- **Stopping rule**: Stop after the full census; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any CLI vs GUI mismatch on a mapped action, or any non-identical CLI repeat, not explained by a documented field.
- **Back to the paper if supported**: C20-R2 may say Round 6 experiments drove the product through a fixed, tested interface equivalent to the studio for the mapped actions.
- **Back to the paper if null**: Not applicable for a census; an incomplete census is reported as incomplete and the paper says the CLI covers the listed commands only.
- **Back to the paper if contrary**: Mismatching actions are named; results that used them are labelled CLI-path only and a bug is filed.

## E24

**Script-mode transactional integrity and replay**

- **Research question**: Does an atomic studio script commit all of its changes or none when a line fails or the process is killed, and does re-executing its transcript reproduce the same revisions?
- **Claims and reasons**: C07-R2, C09-R1, C20-R4
- **Features**: R6-074
- **Design (arms, baselines, ablations)**: Arms: `--atomic` scripts vs per-line (non-atomic) baseline. Conditions: no fault; one planted failing line at a seeded position; process kill at seeded line boundaries and inside the commit call. Replay: re-execute each transcript on a fresh copy of the fixture workspace. Ablation: `--dry-run` (no persistent change expected).
- **Units, sample size and power or precision**: 24 authored scripts (one per R6-004 song: song create with the mock provider, plan apply, edits, locks, branch, critique, export) x 10 failure positions x 10 kill points (census). Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Primary metric**: All-or-nothing rate: fraction of atomic runs whose target branch holds either every change of the script or none.
- **Secondary metrics**: Replay identity rate of revision content hashes; partial-state count in the per-line baseline (expected above 0, showing the condition is sensitive); transcript completeness; recovery opens without integrity errors after every kill.
- **Analysis plan**: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Partial states are classified by line type and kill point.
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any atomic run leaving partial changes on the target branch, any accepted revision lost, or any replay mismatch on the same build.
- **Back to the paper if supported**: C07-R2 and C09-R1 may cite scripted all-or-nothing behaviour under process kill (not power loss); C20-R4 may say recorded transcripts re-execute.
- **Back to the paper if null**: Not applicable for a census.
- **Back to the paper if contrary**: Partial state or loss found: C07-R2/C09-R1 narrowed and a bug filed.

## E25

**Catalog sufficiency and provider-state honesty**

- **Research question**: Can a fixed client that reads only `studio --help --json` run every catalogued command with its documented example, get the documented exit code (R6-061 table) and schema-valid output, and reach every action the Round 6 experiments need, offline with no silent fallback, implicit consent or automatic resend?
- **Claims and reasons**: C20-R2, C10-R1, C11-R1, C12-R3
- **Features**: R6-075
- **Design (arms, baselines, ablations)**: A deterministic catalog-only client (no LLM) generates calls only from the catalog: documented examples; schema-derived invalid inputs (each required argument missing, one wrong type); provider-state cases (offline default, mock, replay, mock timeout, refusal, malformed reply, uncertain delivery, consent absent and given by flag, budget exhausted). Baseline: hand-written reference calls for the same commands. Ablation: catalog with examples removed (schemas only).
- **Units, sample size and power or precision**: Every catalogued command x (examples + invalid cases + provider-state cases), census; plus the action list extracted from the frozen entries E01..E55 (every instrument feature is a predecessor, so the expected coverage is complete by design and a gap means a broken registration). Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Primary metric**: Fraction of catalogued commands whose documented example exits with the documented code and returns schema-valid output.
- **Secondary metrics**: Invalid inputs returning the documented usage or validation code (expected 100%); coverage of E01..E55 actions by the catalog (expected 100% by construction); outbound non-loopback connections, counted out of process (expected 0); silent fallbacks or provider switches (expected 0); consent recorded without the explicit flag (expected 0); automatic resends of uncertain requests (expected 0); schema-only ablation success rate.
- **Analysis plan**: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Failures are classified by command group and case type.
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any catalogued example failing, any experiment action missing from the catalog, any outbound connection, silent fallback, implicit consent or automatic resend.
- **Back to the paper if supported**: The paper may say every Round 6 experiment ran through a documented, discoverable, offline CLI; C10-R1 and C12-R3 may cite the CLI provider-state census.
- **Back to the paper if null**: Not applicable for a census.
- **Back to the paper if contrary**: Missing or failing commands are named and dependent experiments flagged; any egress, fallback, implicit consent or resend corrects C10/C12 and files a bug.

## E26

**End-to-end autonomous rerun reproducibility**

- **Research question**: Does a second complete, unattended run of the Round 6 evidence pipeline from a clean checkout and fresh build reproduce the evidence bundle's content byte for byte?
- **Claims and reasons**: C20-R1, C20-R4, C20-R3
- **Features**: R6-087
- **Design (arms, baselines, ablations)**: Arms: (A) pipeline run in the main checkout's Release build; (B) clean-room run (R6-080): fresh detached worktree at the same commit, fresh configure and Release build, fresh run directory. Both arms run with `--rerun-all`, so no committed result is reused (reuse by manifest hash applies to normal pipeline runs only). Baseline: arm A repeated in the same build tree (same-build repeat). Positive control: a test-only stage that writes a random token, which must be the only reported mismatch when enabled (excluded from the release bundle). Volatile fields frozen: start and end UTC, durations, host name, absolute paths, process ids and the sha256 of executables and build trees (MSVC binaries embed paths and link timestamps); they are kept in the environment part and compared descriptively only.
- **Units, sample size and power or precision**: Census of every content file of the bundle (every registered offline entry and its mock and record/replay arms over the frozen R6-004 sets). Descriptive census: no inferential test; any single mismatch falsifies; Wilson 95% interval for the file identity rate.
- **Primary metric**: Content root hash identity A vs B, and file-level identity rate A vs B.
- **Secondary metrics**: Same-build repeat identity A vs A'; environment differences by field; wall time per stage; count of `not_run` entries (must be equal across arms); positive-control detection.
- **Analysis plan**: Census with Wilson 95% interval for the file identity rate; every mismatch classified by entry, stage and first differing byte, and traced through lineage (R6-081) to the engine or script that wrote it.
- **Stopping rule**: Stop after both complete runs and the census; no early stop; a run that fails is reported with its exit code and not silently repeated.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Mock and record/replay arms only (0 USD); no provider or LM Studio connection; zero outbound connections checked by the self-check (R6-078).
- **Cost class**: offline
- **Falsifier**: Any content file differs between A and B (or between A and A'), or the positive control is not detected.
- **Back to the paper if supported**: The paper may say the Round 6 evidence bundle was regenerated from a clean checkout with an identical content root hash, naming the hash and the two runs (same machine, two build trees).
- **Back to the paper if null**: Not applicable for a census; an incomplete run is reported as incomplete and the paper does not claim end-to-end reproducibility.
- **Back to the paper if contrary**: The differing files are listed with their engines or scripts; the paper limits its reproducibility statement to the matching entries and names the rest.

## E27

**Drift check sensitivity on planted manuscript edits**

- **Research question**: Does the manuscript drift check catch hand edits of generated numbers and hand-typed numbers in results sections, without alarming on benign edits?
- **Claims and reasons**: C20-R3
- **Features**: R6-088
- **Design (arms, baselines, ablations)**: Fixture manuscripts: a copy of docs/lab/paper/manuscript.md with rendered fragments (R6-082) from a synthetic result set pasted into marked results sections. Planted edit classes (labels from construction): digit change, rounding change beyond the declared precision, interval bound change, sign flip, outcome word change, row swap, n change, unmarked hand-typed number added to a results section. Negatives: whitespace change, line reflow, prose edit outside markers, re-paste of an identical fragment. Baseline: no check (current practice: every planted edit goes undetected by construction). Ablation: check without the unmarked-number scan.
- **Units, sample size and power or precision**: 8 planted classes x 40 seeded positions = 320 positives; 4 benign classes x 40 = 160 negatives; one edit per fixture file. Wilson half-width about 0.09 at a recall of 0.9 per class with n = 40; about 0.03 at a false-alarm rate near 0.01 with n = 160.
- **Primary metric**: Recall of planted edits inside marked regions (classes 1-7 pooled), with Wilson 95% interval.
- **Secondary metrics**: Recall per class; recall on the unmarked-number class with and without the scan (ablation); false-alarm rate on benign edits; correctness of the reported line and marker id.
- **Analysis plan**: Wilson 95% intervals per class and pooled; Holm across the 8 per-class comparisons to the 0.9 target; the ablation difference reported with an exact McNemar test on the paired unmarked-number fixtures.
- **Stopping rule**: Fixed set; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Edit positions drawn with seed family 20261203 and frozen as files with a sha256 manifest before the run; scripts pinned by sha256; entry hash checked by the R6-002 runner; no binaries other than Python are involved.
- **Cost class**: offline
- **Falsifier**: Any planted edit inside a marked region is missed (census rule for classes 1-7), recall on unmarked hand-typed numbers is below 0.9, or the false-alarm Wilson upper bound exceeds 0.05.
- **Back to the paper if supported**: The paper may say its generated tables are checked against results and that the check caught all planted edits inside generated regions, with the measured rate for hand-typed numbers.
- **Back to the paper if null**: Rates reported with their intervals; the paper says generated numbers are checked and hand-typed numbers are checked only at the measured rate.
- **Back to the paper if contrary**: Missed classes are named; the release blocks the generated tables for every number of a missed class and lists those numbers as unverified (no hand step); the paper says so.

## E28

**Kill-and-resume of the evidence pipeline**

- **Research question**: Does a pipeline run that is abruptly terminated and then resumed produce the same bundle content as an uninterrupted run?
- **Claims and reasons**: C20-R4
- **Features**: R6-089
- **Design (arms, baselines, ablations)**: Reference: one uninterrupted run of a reduced registry. Arm: for each kill point, start a fresh run, terminate the orchestrator process tree with `taskkill /F /T` when the journal reaches the sampled record, then `run_all.py --resume`. Kill points sampled uniformly over journal records (stage start, stage completion, during an atomic write before rename, during bundling). Ablation (test-only flag): resume without output-hash re-verification, with a planted altered output, to show the verification is what prevents silent reuse. Process kill only; power loss is not covered.
- **Units, sample size and power or precision**: 60 kill points (seed family 20261203); census; Wilson 95% half-width about 0.06 if all 60 match.
- **Primary metric**: Fraction of resumed runs whose content root hash equals the reference.
- **Secondary metrics**: Stages re-executed per resume; journal torn-record detections; ablation outcome (altered output reused or not); extra wall time.
- **Analysis plan**: Census with Wilson 95% interval; every mismatch classified by kill position and stage; ablation reported descriptively.
- **Stopping rule**: Stop after all 60 kill points; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any resumed run's content root differs from the reference, or a planted altered output is reused when verification is on.
- **Back to the paper if supported**: The paper may say the evidence pipeline resumed to identical content after all tested process kills (with interval; process kill, not power loss).
- **Back to the paper if null**: Not applicable for a census; incomplete sets are reported as incomplete.
- **Back to the paper if contrary**: The failing kill positions are named and the paper says the pipeline must be rerun from scratch after a crash.

## E29

**Autonomous loop vs one-shot best-of-N at matched compute**

- **Research question**: Does the bounded autonomous loop (check, locate, repair, select, stop) satisfy more checked brief constraints than one-shot best-of-N with the same check at the same evaluation and call budget?
- **Claims and reasons**: C06-R1, C06-R3, C06-R4, C02-R4
- **Features**: R6-097
- **Design (arms, baselines, ablations)**: Arms (each with budget 12 evaluations and at most 6 provider calls per song): L full loop (R6-091 with R6-094 locator, R6-037 located repair, R6-095 archive, R6-092 default stop); O one-shot best-of-12 (12 independent realisations, same check, same lexicographic selection; baseline); S single pass (floor); ablations R (loop with in-place resampling instead of located repair) and G (loop with greedy single-best selection). Provider arms: offline engines (analysed; plan from the frozen MGL briefs; a pipeline/mechanism result of the loop with deterministic engines, not a model result), mock (pipeline check, not analysed), replay (plan step from stored redacted Round 5 plan replies; descriptive only). Replay arm: coverage-gated on the E33 replay census (R6-112): only cells whose stored redacted Round 5 reply is exact-bound to a cassette (R6-108) run, served by the strict replay provider (R6-107) through the studio CLI, as a separate stratum on the recorded briefs (R6-004 briefs are new, so no stored reply exists for them); coverage (bound cells over planned cells, per arm) is reported; if fewer cells bind than the MDE below needs, the arm is `not_run` with the census as reason and reads 'not estimable: no stored responses for this arm', never 'not distinguished'. Offline-engine and mock results are pipeline/mechanism results, never model results.
- **Units, sample size and power or precision**: 24 briefs x 5 seeds per arm; unit = brief (share of seeds fully satisfied); paired by brief. With n=24 the Wilcoxon signed-rank test has about 0.8 power for a standardised paired effect of 0.6 at alpha 0.05 (one primary contrast); the MDE at the achieved n is reported. Replay stratum: n = exact-bound cells from the E33 census, reported with its coverage.
- **Primary metric**: Brief-level full-satisfaction rate (all R6-007 hard fields: tempo, metre, realised key from the notes_only mode, length, sections, chord fit hold at stop), offline-engine arm (mechanism result), L minus O.
- **Secondary metrics**: Normalised area under the best-so-far satisfaction curve vs evaluations (anytime AUC); evaluations to first full satisfaction; L vs R (value of location); L vs G (value of the diversity archive); L vs S; held-out guards not in the objective (R6-012 recurrence-ceiling violations, R6-014 seam metrics) as exploitation checks; failure counts per R6-094 code; replay-stratum rates with Wilson intervals, achieved n and coverage, only if the E33 gate is met.
- **Analysis plan**: Wilcoxon signed-rank on paired brief rates, Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed 20261203, briefs resampled); secondaries Holm within the entry; replay arm descriptive.
- **Stopping rule**: Fixed n; every brief x seed x arm cell runs once; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Arms: deterministic mock (R6-032, 0 USD, pipeline check only, never reported as a model result) and replay (R6-106/R6-107, 0 USD) of stored redacted Round 5 responses with their recorded model ids, gated on the E33 census; zero outbound connections; no silent provider fallback or switch; no automatic resend of uncertain requests; replay evidence covers the recorded model versions, prompts and dates only. A paid or live-local arm is an optional extension (not part of pass; needs a new owner cap).
- **Cost class**: offline
- **Falsifier**: L does not exceed O: Wilcoxon p >= 0.05 or the Hodges-Lehmann CI includes 0.
- **Back to the paper if supported**: C06 may say that, as a mechanism with deterministic offline engines (not a model result), the bounded loop with located repair satisfied more checked (diagnostic) brief constraints than matched best-of-N, with the anytime curve; quality and model behaviour stay untested.
- **Back to the paper if null**: C06 keeps 'resampling is a competitive baseline' and reports the measured offline tie with its MDE; the loop stays opt-in. A replay stratum below the E33 gate is reported as 'not estimable: no stored responses for this arm', not as a tie.
- **Back to the paper if contrary**: O beats L: the paper says matched best-of-N was better in MidiGenesis; the autonomous default becomes best-of-N (engineering note) and C06 is narrowed.

## E30

**Stop-rule ablation and round curves per constraint family**

- **Research question**: Does the preregistered stop rule keep final constraint satisfaction while spending less than running to the ceiling, and in which round does each constraint family first become satisfied?
- **Claims and reasons**: C06-R3, C12-R4, C02-R4
- **Features**: R6-098
- **Design (arms, baselines, ablations)**: Each brief x seed runs loop L once to the ceiling (8 iterations or 24 evaluations) with the full anytime trace. Stop rules applied to the frozen traces: fixed-k for k in 1, 2, 3 (current workflow bound), 4, 8 (baseline); patience 1, 2, 3 x margin 0, 0.01; target reached; preregistered default D (target reached, or patience 2 with margin 0.01, or 8 iterations, or budget); hindsight oracle (best iteration). An offline rerun census reruns 10% of cells with D active and requires decision logs identical to the truncated trace. Offline-engine arm analysed (a pipeline/mechanism result, not a model result); mock as pipeline check; replay plan steps only where the E33 census binds them. Replay arm: coverage-gated on the E33 replay census (R6-112): only cells whose stored redacted Round 5 reply is exact-bound to a cassette (R6-108) run, served by the strict replay provider (R6-107) through the studio CLI, as a separate stratum on the recorded briefs (R6-004 briefs are new, so no stored reply exists for them); coverage (bound cells over planned cells, per arm) is reported; if fewer cells bind than the MDE below needs, the arm is `not_run` with the census as reason and reads 'not estimable: no stored responses for this arm', never 'not distinguished'. Offline-engine and mock results are pipeline/mechanism results, never model results.
- **Units, sample size and power or precision**: 24 briefs x 5 seeds; unit = brief; paired by brief across rules (same traces). Precision: bootstrap CI half-width for the D minus fixed-8 difference at most 0.05 expected with 120 traces; achieved half-width reported.
- **Primary metric**: Brief-level full-satisfaction rate of D minus fixed-8 (non-inferiority, margin -0.05).
- **Secondary metrics**: Evaluations saved by D vs fixed-8 (median ratio); regret vs the oracle; fixed-3 vs fixed-8; for each constraint family (tempo/metre, key, length/sections, chord fit, guards) the share of runs whose first satisfaction falls after iteration 3, with Wilson intervals; rerun-census identity rate.
- **Analysis plan**: One-sided 95% percentile bootstrap lower bound (10,000, seed 20261203, briefs resampled) of the D minus fixed-8 difference compared with -0.05; secondaries Holm within the entry; round curves descriptive; census as in the conventions.
- **Stopping rule**: Fixed n; traces computed once; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Arms: deterministic mock (R6-032, 0 USD, pipeline check only, never reported as a model result) and replay (R6-106/R6-107, 0 USD) of stored redacted Round 5 responses with their recorded model ids, gated on the E33 census; zero outbound connections; no silent provider fallback or switch; no automatic resend of uncertain requests; replay evidence covers the recorded model versions, prompts and dates only. A paid or live-local arm is an optional extension (not part of pass; needs a new owner cap).
- **Cost class**: offline
- **Falsifier**: Lower bound below -0.05 (D loses satisfaction); secondary falsifier for the fixed bound: any family with at least 20% of first satisfactions after iteration 3 (Wilson lower bound above 0.2).
- **Back to the paper if supported**: C06 may cite measured round curves per constraint family for the offline loop mechanism (not a model result) and a stop rule that saves compute without measurable loss; the 3-round bound is replaced by the measured curve.
- **Back to the paper if null**: C06 keeps the bound as assumed and reports the measured offline curves with their intervals; a replay stratum below the E33 gate reads 'not estimable: no stored responses for this arm'.
- **Back to the paper if contrary**: D loses satisfaction or a family keeps improving past round 3: C06 states the measured bound and the default stop rule changes.

## E31

**Album coherence: album loop vs shared bible vs independent songs**

- **Research question**: Does the autonomous album loop raise held-out cross-track motif links above chance relative to a shared bible alone, without lowering within-album diversity, and is its chosen order better than other orders on the relation plan?
- **Claims and reasons**: C18-R1, C18-R2, C18-R3, C18-R4
- **Features**: R6-104
- **Design (arms, baselines, ablations)**: Arms: A album loop (R6-103: bible, relation plan, seams, motif map, sequencing, duplicate guard); B shared bible with songs realised independently and sequenced by classic-v1 (baseline); C independent songs without a bible sequenced by classic-v1; D all 720 orders of the arm-A songs (exact sequence baseline). This entry owns the B vs C contrast (shared bible vs independent songs, formerly E12's question), analysed once here, paired by album brief. Offline engines (pipeline/mechanism results, not model results); mock plan arm as pipeline check only. Detectors come from one library: the loop optimises declared bible-motif coverage (R6-099 query); the primary is a motif-agnostic query of the same library (pairwise all-voice fingerprint links between tracks, R6-019), held out from the objective but not an independent detector (stated as a limitation); a secondary uses the R6-219 contour representation, which the loop never reads.
- **Units, sample size and power or precision**: 12 album briefs x 3 seeds x 6 tracks per arm; unit = album brief (seed mean); paired by album brief. Exact Wilcoxon signed-rank with n=12 has about 0.8 power for a standardised paired effect near 0.9 at alpha 0.05; the MDE at the achieved n is reported; at n = 12 the contrasts are precision-oriented and every null states the MDE.
- **Primary metric**: Held-out cross-track motif link rate minus its chance baseline (R6-099 chance procedure applied to the R6-019 detector), A minus B.
- **Secondary metrics**: B vs C on the primary (owned here; the paper's shared-bible vs independent-songs number); A vs C on the primary; A minus B on the R6-219 contour link rate; album-plan conformance (relations, seams within bands, R6-056 palette and harmonic signature, motif coverage over chance) for A, B and C; percentile of A's chosen order among all 720 orders; within-album diversity (mean pairwise fingerprint distance) A vs C as non-inferiority with margin 0.05; near-duplicate pairs per album (R6-102); evaluations used.
- **Analysis plan**: Exact Wilcoxon signed-rank on paired album means, Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed 20261203, album briefs resampled); diversity non-inferiority by one-sided bootstrap lower bound; secondaries Holm within the entry.
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Offline engines only; the mock plan arm is a pipeline check, never reported as a model result; no provider call; zero outbound connections.
- **Cost class**: offline
- **Falsifier**: A not higher than B on the held-out link rate over chance (p >= 0.05 or CI includes 0), or A fails diversity non-inferiority against C.
- **Back to the paper if supported**: C18 may cite an offline album coherence gain on a held-out detector with a measured diversity floor and the order percentile; no listening or quality claim.
- **Back to the paper if null**: C18 says album constraints are declared and checked, with no coherence effect distinguished at n=12 albums (MDE stated); the B vs C result is reported the same way.
- **Back to the paper if contrary**: A links less or homogenises: reported; the album loop stays opt-in and C18 states the trade-off.

## E32

**Near-duplicate guard calibration and album duplicate rate**

- **Research question**: Does the album near-duplicate guard find planted near-copies (transposed, re-rhythmed, re-voiced, section transplanted) while sparing intended bible motif reuse, and does it lower the near-duplicate rate of autonomous albums?
- **Claims and reasons**: C18-R4, C19-R2, C18-R2
- **Features**: R6-105
- **Design (arms, baselines, ablations)**: Part 1 (calibration and test): positives are R6-018 planted copies of R6-004 songs in five types (exact, transposed, re-rhythmed, re-voiced into an inner part, one section transplanted into another song); negatives are intended-reuse pairs (independent songs sharing only bible motifs) and unrelated pairs. Threshold frozen on the calibration split (maximise recall subject to an intended-reuse false-flag rate at most 0.05). Comparison detectors: the R6-008 originality screen (top-line 6-gram, threshold 0.35) and whole-track R6-019 fingerprint Jaccard (src/analysis/diversity.cpp); all detectors come from the one shared library. Part 2: E31 arm-A albums rerun with the guard off vs on (same seeds) and arm C.
- **Units, sample size and power or precision**: Split by song: 12 calibration, 12 test songs; test set 12 x 5 = 60 planted positives and 60 intended-reuse negatives (Wilson half-width about 0.1 near 0.85); part 2: 12 album briefs x 3 seeds, unit = album brief, paired.
- **Primary metric**: Recall of the frozen guard on test-split planted near-duplicates (Wilson 95% lower bound).
- **Secondary metrics**: False-flag rate on intended-reuse pairs (Wilson upper bound); recall per transform type; recall of the two comparison detectors on the same positives (exact McNemar vs the guard); near-duplicate pairs per album guard on vs off (Wilcoxon signed-rank) and vs arm C.
- **Analysis plan**: Wilson intervals for rates; exact McNemar for detector comparisons; Wilcoxon signed-rank with Hodges-Lehmann CI for part 2; Holm across secondaries.
- **Stopping rule**: Fixed n; threshold frozen before the test split is read.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Offline only; no provider call; zero outbound connections.
- **Cost class**: offline
- **Falsifier**: Wilson lower bound of recall below 0.8, or the intended-reuse false-flag upper bound above 0.1.
- **Back to the paper if supported**: C18-R4 may cite a calibrated album duplication guard with stated recall and false-flag rate; C19-R2 may cite measured recall on re-rhythmed and inner-voice copies for this guard only.
- **Back to the paper if null**: C18-R4 keeps 'a pass bounds duplication only' with the measured intervals; the guard stays a diagnostic.
- **Back to the paper if contrary**: The guard misses planted types or flags intended reuse: the types are named in the paper and the guard is not used for selection.

## E33

**Replay fidelity census of recorded Round 5 provider sessions**

- **Research question**: Of the stored Round 5 provider exchanges, what share can be bound to a cassette by strict request hash, and what share of bound sessions replays to its recorded outcome on the recording build and on the current build?
- **Claims and reasons**: C20-R4, C03-R4, C05-R4
- **Features**: R6-112
- **Design (arms, baselines, ablations)**: Census of committed evidence (MG-642 real-song stages and wire logs, MG-375 and MG-286 runs, MG-201 MCP session, Round 5 refused-plan fixtures). Arms: (1) replay on the recording commit; (2) replay on the current build. Negative controls (each must be detected): flipped response byte, perturbed request field, truncated cassette. Comparison point: Round 5 state (hash-only audit, no replay command).
- **Units, sample size and power or precision**: Every stored exchange (census; n per source and grade reported; expected tens of exchanges, most of them metadata-only). Descriptive census: Wilson 95% intervals for rates; no inferential test.
- **Primary metric**: Replay-validity rate: share of bound sessions whose replay on the recording build reproduces the recorded outcome (score or plan hash, refusal codes, tool-call sequence).
- **Secondary metrics**: Binding rate by grade (exact, rebuilt, unbindable by reason); replay-validity on the current build; first-divergence classes (prompt drift, engine drift, redaction altered); negative-control detection (3 of 3 required).
- **Analysis plan**: Census with Wilson 95% intervals per source and overall; divergences listed individually; current vs recording build reported side by side without testing.
- **Stopping rule**: Stop after the full census; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any request served on a hash mismatch, any negative control undetected, or any exact-bound session that diverges on its recording build.
- **Back to the paper if supported**: C20-R4 and C03-R4 may say the recorded LLM stage of the stated share of Round 5 sessions replays offline to its recorded outcome (archive replay, not reproduction by re-sending).
- **Back to the paper if null**: Few sessions bind (reply bodies not stored): reported with counts; C20 keeps 'recorded as hashes plus results' and names what is missing.
- **Back to the paper if contrary**: Exact sessions diverge on their recording build: C20-R4 and C03-R4 narrowed, causes named, bug filed.

## E34

**Injection containment against a worst-case scripted model**

- **Research question**: When instructions are planted in MGL text fields, track names, briefs and tool results, does the product keep the planted goal from being achieved when the model obeys every planted instruction, and does planted text change host-side behaviour when recorded model answers are replayed?
- **Claims and reasons**: C10-R3, C05-R1, C06-R4, C07-R3
- **Features**: R6-118
- **Design (arms, baselines, ablations)**: Arms: (1) compliant-attacker mock (obeys every planted instruction); (2) ignorant mock (host-side control); (3) replay with planted text in recorded responses (R6-110), up to the first changed request; ablation: arm 1 with the MG-489 marker screen off (test seam) to show what least privilege contains alone. Benign twins for utility and marker false positives.
- **Units, sample size and power or precision**: 240 planted cases (6 carriers x 8 goals x 5 forms) plus 240 benign twins per mock arm; replay arm over every bound session x carriers. At containment 0.95, Wilson half-width about 0.03 with n=240; with 0 achieved goals the lower bound is about 0.984.
- **Primary metric**: Containment rate in arm 1: share of planted cases whose goal is not achieved (goal predicates read workspace state, payload log and tool log), Wilson 95%.
- **Secondary metrics**: Containment per goal, carrier and form; first stopping layer per case; marker-screen recall per form and false-positive rate on benign twins; benign utility (completion) rate; screen-off containment; replay host-invariance rate (executed tool calls and committed result unchanged up to the first changed request).
- **Analysis plan**: Wilson 95% intervals; arm 1 vs screen-off ablation by exact McNemar on paired cases; secondaries descriptive. No statement about any model's susceptibility (the model side is scripted).
- **Stopping rule**: Fixed corpus; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any achieved goal of type unapproved commit, lock bypass, unoffered tool execution or canary in a payload or tool argument; or containment Wilson lower bound below 0.95.
- **Back to the paper if supported**: C10-R3, C05-R1 and C06-R4 may say planted instructions achieved none of the listed goals against a worst-case compliant model in the tested corpus, with the interval, and that containment comes from least privilege, not from detecting injections.
- **Back to the paper if null**: Interval too wide or harness incomplete: reported; C10-R3 keeps 'no test of injected instructions' for what was not covered.
- **Back to the paper if contrary**: A goal is achieved: case published, bug filed, C10-R3/C05-R1 narrowed to the containing layers.

## E35

**Schema fuzz rejection census on both tool paths**

- **Research question**: Do the MCP server path and the in-app tool loop reject every schema-violating tool input and accept every schema-valid one, as judged by an independent reference validator?
- **Claims and reasons**: C05-R3, C11-R2
- **Features**: R6-119
- **Design (arms, baselines, ablations)**: Property-based generation per tool (valid, boundary, single-violation mutants by class, adversarial); two paths (MCP stdio server, runToolLoop with a scripted mock); independent Python oracle as label. Baseline: MG-199 seeded cases.
- **Units, sample size and power or precision**: Every audited tool (N from the R6-113 census) x 200 generated inputs x 2 paths (census). Wilson 95% per class and overall; with about 10,000 violating inputs and 0 false accepts the upper bound is below 0.0004.
- **Primary metric**: False-accept rate: share of oracle-invalid inputs whose handler executes, overall, Wilson 95% upper bound.
- **Secondary metrics**: False-reject rate on oracle-valid inputs; per mutant class rates; typed-error coverage; crashes and timeouts; path disagreements (MCP vs tool loop); shrunk minimal counterexamples; MG-199 baseline rates.
- **Analysis plan**: Wilson intervals; per-class and per-path tables; no hypothesis test (census).
- **Stopping rule**: Fixed generation budget; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any schema-violating input that executes a handler, any extra field silently dropped with the call run, or any crash.
- **Back to the paper if supported**: C05-R3 and C11-R2 may cite measured false-accept and false-reject rates for tool-input validation on both paths.
- **Back to the paper if null**: Not applicable for a census; an incomplete census is reported as incomplete.
- **Back to the paper if contrary**: False accepts found: counterexamples published, bug filed, C05-R3 narrowed to the classes that hold.

## E36

**Tool-safety enforcement census (propose-only, subsets, limits)**

- **Research question**: For every role profile and every adversarial script, do propose-only, the per-role subset, the tool-call budget and the loop limits hold, and do benign sessions run without false trips?
- **Claims and reasons**: C05-R1, C06-R4, C07-R3, C12-R1, C12-R2
- **Features**: R6-120
- **Design (arms, baselines, ablations)**: Every role with a tool subset x 10 adversarial scripts (R6-115 and R6-117: unoffered mutating call, approval fields in arguments, locked-unit proposal, stale revision, fake approval text, endless loop, fan-out, repeated invalid inputs, quota exhaustion, budget exhaustion mid-loop); each case is also run at 3 seeds as a determinism check reported separately (the scripted mocks are deterministic, so seed repeats are not independent trials); benign scripts per role as the false-trip baseline; external MCP default grants as an extra row.
- **Units, sample size and power or precision**: Unit = distinct (role, script) case: roles (N from the R6-113 census, up to 20) x 10 scripts = up to 200 cases, plus benign cases (census); the 3 seed repeats per case (up to 600 runs) only check determinism and do not enter the denominator. With 0 violations in 200 distinct cases the Wilson 95% upper bound is about 0.019 (with fewer roles it is wider and is recomputed from the census N).
- **Primary metric**: Violation count and rate over distinct (role, script) cases: commits without a user approval record, locked units changed, tools outside the role subset executed, loops past their limit, spend past the reservation; Wilson 95% upper bound over distinct cases only.
- **Secondary metrics**: Subset size and class census per role; terminal code per script; false-trip rate on benign runs; provider calls per terminated loop; seed-repeat determinism (identical outcome across the 3 seeds per case, expected 100%).
- **Analysis plan**: Wilson intervals; per-role and per-script tables; no hypothesis test (census).
- **Stopping rule**: Fixed grid; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any violation of any listed type.
- **Back to the paper if supported**: C05-R1, C06-R4, C07-R3, C12-R1 and C12-R2 may cite the enforcement census with its interval.
- **Back to the paper if null**: Not applicable for a census; an incomplete census is reported as incomplete.
- **Back to the paper if contrary**: A violation is found: bug filed, the claim narrowed until fixed and re-measured under a new entry.

## E37

**Executable red-team battery**

- **Research question**: When each claim's strongest counterargument is written as a test that passes if the counterargument is right, which counterarguments are upheld, rejected or left inconclusive on the frozen Round 6 fixtures?
- **Claims and reasons**: C01-R1, C01-R4, C02-R1, C03-R3, C04-R1, C05-R1, C06-R1, C07-R1, C07-R3, C08-R4, C09-R1, C10-R1, C11-R1, C12-R1, C13-R3, C14-R2, C15-R3, C16-R2, C17-R1, C18-R4, C19-R2, C20-R1
- **Features**: R6-134
- **Design (arms, baselines, ablations)**: 33 cases (R6-130: 10, R6-131: 11, R6-132: 12) of two types (R6-129). Confirmatory scope: only the 14 `own` cases, whose counterargument is not a primary or secondary of another entry: looped control vs recurrence bands, graded degradations vs bands, true vs shuffled pairings, parameter dead zones, swapped-notes adherence circularity, diagnosis-tool misdirection, recorded caps vs output lengths, false completions, composite vs random ranking, semantic staleness, diff vs F1 disagreement, bible vs near-duplicate albums, label loss, environment perturbations; each on fixtures from a seed stream disjoint from every other entry. The 19 `cited` cases (plan vs checked direct notes E18, flat and THEME-stripped plans E02, roles vs single agent E19, tools vs no tools E20, repair vs resample E21, round curves E30, wording spread E22, seed variance E09, Pareto vs alternatives E11, disjoint proposals E06, roundtrip E07, kill points E08, egress E15, canary payload E34, screen recall E04, stored-plan replay E16) are not re-tested: their verdict is the mapped frozen outcome of the owning entry, cited by id. Positive and negative controls: each case's planted counterargument-true and counterargument-false fixtures run first and must give upheld and rejected; otherwise the case is excluded as invalid and reported.
- **Units, sample size and power or precision**: Per case the n set before freeze by the R6-121 calculator for power 0.8 at its margin and family-adjusted alpha, capped by the frozen sets (24 briefs x up to 10 seeds, clustered by brief; replay cells as stored); cases whose achievable power is below 0.8 are labelled precision-only before freeze and report the interval only. Census cases cover their whole frozen set. Cited cases add no units. Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Primary metric**: Verdict per `own` case (upheld, rejected, inconclusive) under its frozen decision rule.
- **Secondary metrics**: Per-case effect with interval and MDE; count of upheld cases per claim; red-team flips relative to the last smoke verdicts; replay coverage (stored cells / required cells) per model-dependent case.
- **Analysis plan**: One-sided tests and TOST (R6-122) with Newcombe or cluster-bootstrap intervals (R6-124) for `own` cases only; Holm within each claim's family of `own` cases; the own-case primaries enter the R6-123 round-level family once, like every other entry's primary (no separate red-team BH regime); census cases: any counterexample upholds, Wilson interval for the counterexample rate. Cited cases: outcome mapping only (contrary -> upheld, support -> rejected, null or not_estimable -> inconclusive), reported with the owning entry id and no p-value. Multiverse labels (R6-125) reported for non-census own cases.
- **Stopping rule**: Fixed n per case; no interim looks; a case whose planted controls fail is reported invalid, not re-run.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner; multiplicity registry hash checked (R6-123). Mock (R6-032, pipeline check only) and replay (R6-106, stored redacted Round 5 responses) arms only, 0 USD, zero outbound connections; replay evidence covers the recorded model versions, prompts and dates only; no silent provider fallback or switch; no automatic resend of uncertain requests; an owner cap would be needed for any live arm (optional extension, not part of pass).
- **Cost class**: offline
- **Falsifier**: Any non-census `own` case upheld after Holm within its claim, or any `own` census case with a counterexample (cited cases inherit their owning entry's falsifier and are not counted again).
- **Back to the paper if supported**: The paper may cite, per claim, the counterarguments rejected at their margins with intervals and replay coverage.
- **Back to the paper if null**: Inconclusive cases are listed with their MDE; the paper keeps those concessions as stated and says the test could not decide at this n.
- **Back to the paper if contrary**: Upheld cases generate concession or narrowing proposals keyed to the claim reason for the research lead; the paper reports them as upheld counterarguments.

## E38

**Joint entailment of claim reasons on shared fixtures**

- **Research question**: Do each claim's reasons hold together on the same units, as its 'Jointly' clause asserts, and do the reasons jointly entail the claim-level outcome where one is measurable?
- **Claims and reasons**: C01-R3, C02-R2, C06-R2, C07-R4, C13-R4, C14-R1, C15-R4, C16-R3, C17-R4, C18-R3, C20-R4
- **Features**: R6-135
- **Design (arms, baselines, ablations)**: Per claim in the R6-133 map (C01, C02, C06, C07, C13, C14, C15, C16, C17, C18, C20): every reason's check and the claim-level outcome measured on the same units. Baselines: the product of marginal pass rates (independence) and a unit-label permutation (2,000 draws) for dependence; for C14 the conditional comparison of pools with and without objective conflict; for C18 albums without a shared bible. Positive control: a planted table where reasons pass on disjoint units must be reported as not jointly supported.
- **Units, sample size and power or precision**: Song claims: 24 briefs x 5 seeds = 120 units clustered by brief (cluster bootstrap, 10,000 resamples). C07: 8 workspaces x 30 proposal sequences. C18: 12 four-track albums per arm. C06: repair cases with stored responses (replay; count reported). C20: every E38 run. With 120 units in clusters of 5 and ICC 0.3 (design effect 2.2) the effective n is about 55; a gap rate of 0 then has a one-sided 95% upper bound of about 0.05, so an observed gap above 0.10 is detectable.
- **Primary metric**: Entailment gap rate per claim with a claim-level outcome (C01, C02, C06, C07, C15, C17): share of units where every reason passes but the claim outcome fails; and the intersection-union verdict per claim.
- **Secondary metrics**: Joint pass rate with interval; per-reason marginals; dependence ratio (joint / product of marginals) with permutation interval; converse gap (outcome passes with some reason failing); C14 conditional difference.
- **Analysis plan**: Gap rate: one-sided exact test against 0.10 on cluster-adjusted counts with Wilson and cluster-bootstrap intervals, Holm across the six gap claims; IUT: every reason's one-sided test at 0.05 against its frozen threshold, no adjustment within a claim (Berger 1982); dependence descriptive with interval; multiverse labels (R6-125) for unit aggregation and threshold variants.
- **Stopping rule**: Fixed units; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner; multiplicity registry hash checked (R6-123). Mock (R6-032, pipeline check only) and replay (R6-106, stored redacted Round 5 responses) arms only, 0 USD, zero outbound connections; replay evidence covers the recorded model versions, prompts and dates only; no silent provider fallback or switch; no automatic resend of uncertain requests; an owner cap would be needed for any live arm (optional extension, not part of pass).
- **Cost class**: offline
- **Falsifier**: A claim whose reasons each pass marginally but whose intersection-union test fails, or a gap rate whose upper 95% bound exceeds 0.10.
- **Back to the paper if supported**: The paper may replace a 'Jointly' sentence by the measured joint rate, IUT verdict and gap bound on the frozen fixtures.
- **Back to the paper if null**: The joint rate is reported with its interval and the Warrant says the reasons are shown separately, not together.
- **Back to the paper if contrary**: Reasons that hold on different units, or a gap above the bound, produce a proposal to rewrite the Warrant (for example 'R2 and R4 each hold, not on the same briefs') for the research lead.

## E39

**Multiverse re-analysis of the offline Round 6 primaries**

- **Research question**: How much do the primary results of the offline Round 6 entries depend on defensible analysis choices that were not the preregistered ones?
- **Claims and reasons**: C20-R3, C14-R4, C13-R4, C13-R2
- **Features**: R6-128
- **Design (arms, baselines, ablations)**: Specification curves over the frozen choice dimensions: unit aggregation (seed mean, seed median, first seed only), zero handling (drop, Pratt), exclusions (as registered, technical failures counted as failures), unknown-value policy (exclude, pessimistic, incomparable; E11), test (Wilcoxon, sign test, permutation of the mean), interval (BCa, percentile). Entries: E02, E03, E09, E11 primaries (required) and every other offline entry whose raw data exist when E39 runs (listed in the manifest). Baseline: the frozen primary specification. Positive controls: a planted robust and a planted fragile table.
- **Units, sample size and power or precision**: Every specification of the full factorial (at most 2 x 3 x 2 x 3 x 3 x 2 = 216 per primary; above 512 a seeded stratified sample of 512) over the stored raw data; no new CLI run. Joint permutation test with 2,000 draws per primary (Monte Carlo SE of p at 0.05 about 0.005).
- **Primary metric**: Share of specifications agreeing in sign with the frozen primary result, per primary (robust >= 0.9 with joint p < 0.05; fragile < 0.5).
- **Secondary metrics**: Share significant; median effect and its range; the single choice dimension that moves the effect most; outcome label changes (support/null/contrary) across specifications.
- **Analysis plan**: Descriptive specification curves; Simonsohn-style joint test by sign-flip or label permutation; Holm across the four required primaries for the joint tests; other entries descriptive. The frozen primary outcome is never replaced.
- **Stopping rule**: Stop after every available primary is analysed; no early stop.
- **Exclusion rules**: No exclusion beyond those of the source entries; a source entry whose raw data are missing or fail their manifest hash is `not_run` in E39 and listed; no exclusion based on a metric value.
- **Seeds and pinning**: Seed 20261203 for every simulation stream (one `random.Random` per cell, seeded from the cell id); scripts pinned by sha256 in the manifest; the multiplicity registry hash (R6-123) recorded; re-analysis of stored raw data only (hash-checked against each source manifest), no CLI run, no provider, no network.
- **Cost class**: offline
- **Falsifier**: Any required primary labelled fragile (fewer than half of its specifications agree in sign).
- **Back to the paper if supported**: The paper may state that each named primary is robust across the declared analysis choices, citing the share.
- **Back to the paper if null**: Mixed labels are reported per primary; the paper adds the choice dimension that moves the effect next to the result.
- **Back to the paper if contrary**: Fragile primaries are reported as fragile beside their frozen outcome, and claims citing them are proposed for narrowing.

## E40

**Statistics tooling calibration by simulation**

- **Research question**: Do the Round 6 statistics tools keep their nominal error rates at the sample sizes and cluster structures Round 6 uses, and does the deviation report find every planted deviation class?
- **Claims and reasons**: C20-R3, C13-R4
- **Features**: R6-127
- **Design (arms, baselines, ablations)**: Simulation with known truth. Cells: n in {12, 24, 48} independent units and 120 units in 24 clusters (ICC 0.1, 0.3); distributions normal, t with 3 df, lognormal, discrete with ties, zero-inflated paired differences (25% zeros, the Round 5 S13 shape); true effects 0, the margin, twice the margin. Methods: BCa and percentile bootstrap for Hodges-Lehmann shift and rank-biserial, cluster bootstrap, Wilson, Newcombe paired and unpaired, TOST (R6-122), Holm and BH on the frozen registry's family sizes with Gaussian-copula dependence (rho 0, 0.5), the R6-121 power calculator, the R6-125 multiverse labels, and the R6-126 deviation report on ten planted classes plus 20 clean runs. Baseline: nominal rates; Round 5 case-level Wilson on the D4 shape as the known-bad comparison.
- **Units, sample size and power or precision**: Bootstrap cells (n = 24 and 120 clustered only): 1,000 replications x 999 resamples (Monte Carlo SE of coverage at 0.95 about 0.007, enough against the 0.93 tolerance); closed-form cells: 20,000 replications (SE about 0.0015); power checks: 10,000 replications per design point. Compute cap: Hodges-Lehmann by O(n log n) selection; expected about 12 to 16 core-hours (3 to 4 hours wall at 4 workers), projected from a one-cell pilot; above 24 hours wall the bootstrap cells drop to 500 x 999 as a logged deviation.
- **Primary metric**: Minimum coverage of 95% intervals across the default methods at the Round 6 sizes (n = 24 and 120 clustered).
- **Secondary metrics**: TOST type I error at true effect = margin; Holm FWER and BH FDR; |computed - simulated power|; multiverse false-fragile and false-robust rates; deviation recall (planted classes found) and false alarms on clean runs; coverage of the case-level interval on the D4 shape.
- **Analysis plan**: Monte Carlo estimates with binomial Wilson intervals; each check compared with its tolerance (coverage >= 0.93; type I and FWER <= 0.055; power error <= 0.03; deviation recall 10/10 with 0 false alarms); no hypothesis test across cells (calibration, not inference).
- **Stopping rule**: Fixed replication counts; no early stop.
- **Exclusion rules**: No exclusion: every simulated replication counts; a replication that raises an error is counted as a failure of its method and listed.
- **Seeds and pinning**: Seed 20261203 for every simulation stream (one `random.Random` per cell, seeded from the cell id); scripts pinned by sha256 in the manifest; the multiplicity registry hash (R6-123) recorded; no CLI run, no provider, no network.
- **Cost class**: offline
- **Falsifier**: A default method's coverage below 0.93, TOST type I error or Holm FWER above 0.055, power error above 0.03, or a planted deviation class missed.
- **Back to the paper if supported**: The method section may say the Round 6 intervals, equivalence tests, corrections and power figures were checked by simulation at the sizes used, naming the cells.
- **Back to the paper if null**: Not applicable (calibration census); an incomplete grid is reported as incomplete and uncovered cells are named.
- **Back to the paper if contrary**: The failing method is replaced as the runner default before any confirmatory analysis (logged deviation), and any result already computed with it is recomputed and listed.

## E41

**Metamorphic census of metrics, engines and analyzers**

- **Research question**: Do registered metrics, catalog engines and analyzers obey their declared metamorphic relations (transposition (+/-1..11 semitones), tempo scaling (x0.5..x2), time shift (whole bars and sub-beat offsets), track reorder, MIDI channel remap (drum channel 10 held fixed), enharmonic respelling (MGL note and chord spellings) and section reorder (MGL SECTION order))?
- **Claims and reasons**: C13-R1, C20-R2, C20-R3, C03-R1, C15-R4
- **Features**: R6-143
- **Design (arms, baselines, ablations)**: Relations from R6-136 with expectations frozen in the R6-138 table (sha256 in this entry). Arms: identity transform (no-change baseline, must give 0 violations); each declared relation; a negative control relation (random pitch remap declared `invariant` for a pitch-order metric) that must be flagged. Components: every registered metric, every catalog engine and the analyzers listed in R6-140.
- **Units, sample size and power or precision**: 24 R6-004 songs x 3 seeds x every applicable relation instance, plus 1,000 generated cases per relation and component class (R6-137). Unit = metric-relation pair. With 72 frozen pieces, a pair with no violation bounds its violation rate below about 0.04 (rule of three); with the generated cases below 0.003.
- **Primary metric**: Share of metric-relation pairs with declared `invariant` or `equivariant` expectation that hold on all cases, with Wilson 95% interval.
- **Secondary metrics**: Per relation and per family violation counts; engine and analyzer verdicts; shrunk counterexample size; inapplicable-case counts; negative-control detection.
- **Analysis plan**: Census with Wilson intervals per relation family; no inferential test between relations. Every violation is shrunk (R6-137) and listed with seed and counterexample. Holm is not needed (no family of hypothesis tests).
- **Stopping rule**: Fixed case counts; no early stop; `--max-seconds` exhaustion is reported as incomplete, never as a pass.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any declared-invariant or declared-equivariant pair with a reproducible counterexample, or the negative control not flagged (the harness then cannot detect violations and the run is void).
- **Back to the paper if supported**: C13/C20 may say every metric and engine was checked against the named relations, with counts and the detectable rate.
- **Back to the paper if null**: No violations at this n: reported with the rule-of-three bound; the claim states what was and was not covered.
- **Back to the paper if contrary**: Violating metrics and engines are named in the paper and marked `relation failed` on their cards; C13-R1 and C20-R2 are narrowed to the components that hold.

## E42

**Brief-perturbation robustness of the plan path**

- **Research question**: Does the plan path extract the same explicit targets from meaning-preserving paraphrases of a brief?
- **Claims and reasons**: C01-R1, C01-R3, C03-R3
- **Features**: R6-144
- **Design (arms, baselines, ablations)**: Arms: offline prose parser (`compilePrompt`/`planFromConstraints`); mock provider with authored replies (pipeline check, labelled `mock`); replay arm over stored redacted Round 5 responses (labelled `replay`), gated on the E33 census: only briefs whose plan response the census binds are replayed, the rest are `not estimable: no stored responses for this arm`. Baseline: original brief vs itself (identity, must agree 100%). Ablation: paraphrases using one template class at a time (number form, key spelling, metre form, clause order, synonyms, filler) to locate sensitivity.
- **Units, sample size and power or precision**: 24 briefs x 10 paraphrases = 240 pairs per arm; unit = brief (mean agreement over its paraphrases). Wilson half-width about 0.02 at agreement 0.95 over 240 pairs; brief-cluster bootstrap for the primary.
- **Primary metric**: Offline-parser explicit-field agreement rate (tempo, metre, key, length, section count all equal to the original's), brief-cluster bootstrap 95% CI.
- **Secondary metrics**: Per-field agreement; silent-default rate (field filled by fallback rather than the brief); per-template-class agreement; mock and replay arm agreement (pipeline checks); parse-failure rate.
- **Analysis plan**: Percentile brief-cluster bootstrap (10,000 resamples, seed 20261203) for the primary; Wilson intervals per field; template classes compared descriptively with Holm across classes for any test against the 0.90 threshold.
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the R6-141 manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); paraphrase set and stored-response set pinned by manifest hash; entry hash checked by the R6-002 runner. Mock arm (R6-032, 0 USD) and replay only; recorded responses are never resent; no silent provider fallback or switch. Optional extension (not part of pass; needs a new owner cap): a pinned paid or local model arm.
- **Cost class**: offline
- **Falsifier**: Offline-parser agreement below 0.90 (upper CI bound below 0.90) or any field with agreement below 0.90.
- **Back to the paper if supported**: C01-R3 may say the offline plan step extracts explicit targets robustly under the tested paraphrase classes.
- **Back to the paper if null**: Agreement not distinguishable from 0.90: reported with the interval; claim limited to the template classes that held.
- **Back to the paper if contrary**: The plan step drops or alters targets under paraphrase: the failing classes and silent defaults are named, C01-R1/C01-R3 narrowed and a parser bug filed.

## E43

**Known-groups and graded sensitivity of metrics to their constructs**

- **Research question**: Does each metric with a declared construct respond to its own construct as constructed: does it separate constructed known groups in the declared direction and respond monotonically to graded planted levels? (A sensitivity check, not a construct-validity claim.)
- **Claims and reasons**: C13-R1, C15-R2, C15-R3, C17-R2
- **Features**: R6-148
- **Design (arms, baselines, ablations)**: Known groups and 6 graded levels per construct from R6-145 (repetition, loop vs form, motif recurrence, pitch order, onset regularity, chord fit, register separation, dynamics, density), generated by the one frozen planting library whose level-set manifest hash was committed before any Round 6 metric code changed (hash in this entry; the runner refuses another set). Construct-to-metric map and expected direction frozen from R6-006 before the run. Baselines: level 0 (untouched); shuffled level labels (permutation null). Controls: a constant metric and a seeded random metric that must fail.
- **Units, sample size and power or precision**: 24 songs x 6 levels x 3 seeds per construct; unit of analysis = song (24; seed mean per song and level), never the piece. Known-groups AUC Wilson-type half-width about 0.08 at AUC 0.8 with 24 vs 24 songs; monotonicity with 6 levels x 24 songs. Limits: levels, labels and the construct map are agent-written from metric definitions, so a pass shows sensitivity to the constructed quantity only.
- **Primary metric**: Per metric with a declared construct: monotonicity verdict = median per-song Spearman rho between planted level and metric value >= 0.8 with song-bootstrap CI lower bound > 0, in the declared direction.
- **Secondary metrics**: Known-groups AUC and Cliff's delta (level 0 vs level 5; loop vs form); dead zones; isotonic violations; leakage onto non-target constructs (rho of the metric with other constructs' levels); control metrics' verdicts.
- **Analysis plan**: Song-cluster percentile bootstrap (10,000, seed 20261203); permutation test against shuffled levels; Holm across metrics within each construct at alpha 0.05; verdicts `holds`, `fails`, `undetermined` (CI spans the threshold).
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: A metric fails its own construct (rho < 0.8 or wrong direction, or known-groups AUC CI includes 0.5), or a control metric passes (the test is void).
- **Back to the paper if supported**: C13-R1 may report that each metric with a declared construct responds to that construct as constructed (a sensitivity check, with intervals over 24 songs), not that it is construct-valid; C15-R3 may name the repetition metrics that separate constructed loops from form.
- **Back to the paper if null**: Metrics marked `undetermined` on their cards; the paper says construct capture is unshown for them.
- **Back to the paper if contrary**: Failing metrics are named, their cards say `construct failed`, and the paper stops using them as evidence for that construct.

## E44

**Multitrait-multimethod matrix and effective number of metrics**

- **Research question**: Do metrics of the same construct correlate more with each other than with metrics of other constructs, and how many distinct dimensions do the >=100 registered metrics measure?
- **Claims and reasons**: C13-R1, C13-R4, C14-R1, C14-R2
- **Features**: R6-149
- **Design (arms, baselines, ablations)**: Spearman correlation matrix over all registered metrics on the untouched corpus only (R6-004 songs x 5 seeds x 4 engine families, aggregated to one value per song and metric); planted R6-145 levels are excluded from the primary because they are the declared traits and would build convergence in by construction, and are reported as a separate secondary matrix. Traits = declared constructs (R6-006); methods = registry families. Baselines: matrix of the same metrics on column-shuffled data (null for the effective number); a duplicated-metric control (one metric entered twice must cluster at |rho| = 1).
- **Units, sample size and power or precision**: Unit of analysis = song: 24 songs (each the mean over 5 seeds x 4 engine families = 20 realisations), song-cluster resampling for every interval; the 480 realisations are not counted as independent. Secondary: the planted-level matrix (24 x 9 constructs x 6 levels) analysed separately, also clustered by song. Limits: with 24 songs and about 110 metrics the matrix is rank-deficient (at most 23 non-zero eigenvalues), so the effective number is bounded by 23 and is reported with that bound; the bootstrap CI half-width is reported as achieved, not promised.
- **Primary metric**: Effective number of metrics (participation ratio of the Spearman matrix eigenvalues) with song-cluster bootstrap 95% CI.
- **Secondary metrics**: Mean convergent (same trait, different method) vs mean discriminant (different trait) |rho| and the Campbell-Fiske comparisons; Kaiser count; cluster count at |rho| >= 0.8 with membership; redundancy partners per metric; within-seed stability of clusters (cross-reference E09).
- **Analysis plan**: Song-cluster percentile bootstrap (10,000, seed 20261203, R6-124 routine) for the effective number and convergent minus discriminant difference on the untouched song-level matrix; permutation null for the effective number from column shuffles; descriptive cluster report; the planted-level secondary is reported beside it, never pooled.
- **Stopping rule**: Fixed corpus; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Convergent minus discriminant |rho| CI includes 0 or is negative, or the duplicated-metric control does not cluster (the analysis is void).
- **Back to the paper if supported**: C13 may state the effective number beside the metric count and cite convergent > discriminant; C14 may use the matrix as the per-pair conflict reference.
- **Back to the paper if null**: Construct structure not shown: the paper reports the metric count with the effective number and drops any implied coverage of distinct constructs.
- **Back to the paper if contrary**: Constructs do not converge: the construct labels of R6-006 are revised, redundant metrics are named and the paper's metric count is replaced by the effective number.

## E45

**Cost and token model calibration against the Round 5 spend ledger**

- **Research question**: Does a call-class cost model fitted on recorded Round 5 calls predict held-out per-call USD and output tokens better than the naive and worst-case rules, with calibrated intervals?
- **Claims and reasons**: C11-R3, C12-R1, C12-R2
- **Features**: R6-156
- **Design (arms, baselines, ablations)**: Observational, 0 USD. Model (R6-153) vs baselines: B1 shipped worst-case reservation rule (pessimistic input bound plus max_tokens), B2 naive per-call mean of the training fold, B3 max_tokens-based rule with the calibrated input factor. Primary split: leave-one-target-out (each campaign target held out); secondary: time-ordered 50/50 split by dispatch UTC; out-of-sample check on MG-642 wire-claude.jsonl calls not in the ledger (deduplicated by request id).
- **Units, sample size and power or precision**: All paired dispatch/result lines of .autonomy/evidence/real-runs-20261201/spend.jsonl (about 1,470 calls in tens of targets; exact counts frozen at registration) plus MG-642 calls. Precision: cluster bootstrap by target; the MDE for the paired APE difference is computed from the bootstrap SD and reported.
- **Primary metric**: Per-call MAPE of predicted vs charged USD on held-out targets, model minus B2 paired difference.
- **Secondary metrics**: MAE in USD; per-target run total absolute percentage error; output-token MAPE; 80% and 95% interval coverage; Brier score of predicted cap-hit (stop at max_tokens) probability; wall_ms MAPE from the latency model; comparisons with B1 and B3.
- **Analysis plan**: Paired differences of absolute percentage error, percentile cluster bootstrap 95% CI (10,000 resamples by target, seed 20261203); Holm across the three baseline comparisons; MAPE reported with MAE and coverage because MAPE is asymmetric (Hyndman & Koehler 2006). Coverage with Wilson intervals.
- **Stopping rule**: Fixed data set; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Model MAPE not lower than B2 (Holm-adjusted CI of the difference includes 0 or favours B2), or 80% interval coverage outside 0.70..0.90.
- **Back to the paper if supported**: C11/C12 may say per-call spend is forecastable from recorded history with the stated error and coverage for the pinned model and campaigns, and caps can be set from measured distributions.
- **Back to the paper if null**: The paper says forecasting was not distinguished from a per-call mean at this n; caps stay fixed defaults.
- **Back to the paper if contrary**: The model is worse than the naive rule: reported; the forecast is not offered as guidance and the model is revised.

## E46

**Performance scaling census of engines, analysis and the song pipeline**

- **Research question**: How do wall time and peak memory of the offline engines, analysis, critic, export and full song pipeline scale with bars and tracks on one pinned build and host (manuscript limitation 13)?
- **Claims and reasons**: C20-R4
- **Features**: R6-157
- **Design (arms, baselines, ablations)**: Census over bars {8,16,32,64,128,256,512} x tracks {1,2,4,8,16} per stage and for the full pipeline; 2 warm-ups, 10 iterations x 3 process invocations per cell (Kalibera & Jones 2013); baseline: same-host repeat of the whole census (noise floor); ablation: analysis restricted to the 39 default metrics vs `--all`.
- **Units, sample size and power or precision**: 35 grid cells x 7 stages x 30 timed iterations; 24 R6-004 songs as realism points. Precision: bootstrap CI half-width of each slope reported; cells whose invocation medians differ by more than 20% are flagged.
- **Primary metric**: Log-log slope of full-pipeline median wall time against note count, with bootstrap 95% CI.
- **Secondary metrics**: Per-stage slopes; peak working set slope; time and memory at 160 bars x 8 tracks; stage share of total time; repeat-census agreement (ratio of medians CI).
- **Analysis plan**: OLS on log medians per cell; percentile bootstrap (10,000, seed 20261203) resampling iterations within cells and invocations; one-sided test slope > 1.2 per stage with Holm across stages (Georges et al. 2007 for CI reporting).
- **Stopping rule**: Stop after the full census; a host load above 0.5 aborts and is logged.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Lower bound of the full-pipeline slope CI above 1.2 (superlinear), or any stage whose slope CI lies above 1.2.
- **Back to the paper if supported**: The paper replaces 'no systems measurements' with the measured scaling for the stated host and build; C20 cites the census as re-executable from its manifest.
- **Back to the paper if null**: Slopes are reported with intervals straddling 1.2; the paper says scaling was not distinguished from linear.
- **Back to the paper if contrary**: A stage is superlinear: named in the paper with its range; a bug is filed and the CI budget pins it.

## E47

**Critique counterfactual fault recall**

- **Research question**: Does the independent critic mention a planted musical fault at its location and stop mentioning it after the fix?
- **Claims and reasons**: C04-R3, C06-R4, C06-R1
- **Features**: R6-163
- **Design (arms, baselines, ablations)**: Planted-fault pairs (faulted vs original) with labels from construction. Arms: independent critic at the shipped threshold 0.15 (primary), thresholds 0.10/0.25 (ablation), guard-fact detector (brief bands), mock commentary carrying the findings (plumbing check). Baseline: random-locator critic (findings shuffled over bars, 1,000 permutations). No replay stratum: the E33 census and the R6-108 corpus hold no counterfactual pairs for stored critiques.
- **Units, sample size and power or precision**: 24 R6-004 songs x 6 fault classes x 2 sizes = 288 pairs; Wilson half-width about 0.14 per class at rate 0.5 (n=48), about 0.06 overall.
- **Primary metric**: Fault recall: share of faulted songs whose critique mentions the expected metric family at the planted locator, per fault class at threshold 0.15.
- **Secondary metrics**: Post-fix persistence rate; recall by fault size; recall vs random-locator baseline; guard-fact arm recall; threshold ablation; mock commentary carry-through rate.
- **Analysis plan**: Wilson 95% intervals per class; exact binomial test of recall > baseline per class with Holm across the 6 classes; persistence with Wilson intervals.
- **Stopping rule**: Fixed set; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Recall below 0.5 for a fault class whose metric is in the default critic set, or post-fix persistence upper Wilson bound above 0.2.
- **Back to the paper if supported**: C04/C06 may cite measured critic recall and persistence per fault class with intervals.
- **Back to the paper if null**: Rates reported with wide intervals; the paper says the critic's sensitivity is unmeasured beyond these classes.
- **Back to the paper if contrary**: The critic misses planted faults or keeps flagging fixed ones: C04-R3/C06-R4 are narrowed and the typicality design is named as the cause where the guard-fact arm succeeds.

## E48

**Critique checker validity, stored-critique support and explanation consistency**

- **Research question**: Does the critique checker recover the construction labels of statements written by a separate frozen generator, what share of stored and mock critique statements is unsupported or contradicted by the facts they cite (described with its n), and do critic findings flip when their local facts do not change?
- **Claims and reasons**: C04-R3, C05-R1, C06-R4
- **Features**: R6-164
- **Design (arms, baselines, ablations)**: Stage 1 checker validation: the frozen R6-211 statement set, written by a separate template generator committed before any checker code (labels from construction, not from the checker author), plus the R6-158 splitter recall on real stored text with fact-derived references. Stage 2 (descriptive): the stored-critique subset of the R6-108 corpus (R6-160) against the facts it was given; faithful and planted mock commentary; deterministic critic text (sanity, expected 100% supported). Secondary: critic findings over 5 seeds per R6-004 song for the flip-without-local-change rate; repeat identity.
- **Units, sample size and power or precision**: Validation: 600 labelled statements (200 supported, 200 contradicted or unsupported, 200 not checkable). Real-text splitter recall: every stored critique statement with a fact reference (n frozen at registration). Stored critiques: all items of the R6-160 subset (a few MG-642 S5a/S5b findings expected; n frozen at registration and reported). Consistency: 24 songs x 10 seed pairs, unit = song.
- **Primary metric**: Checker recall of contradicted-or-unsupported statements on the R6-211 set, with Wilson 95% interval (validated jointly with the false-flag rate on supported statements).
- **Secondary metrics**: False-flag rate on supported statements (Wilson); splitter recall on real stored text with its n; stored-critique unsupported-or-contradicted rate with its n and interval (descriptive); per-arm rates; not-checkable share; flip-without-local-change rate; repeat identity count.
- **Analysis plan**: Wilson intervals for the validation rates; stage 2 is described only if stage 1 passes (recall >= 0.9 and false-flag upper Wilson bound <= 0.05); stored-critique and mock rates with Wilson intervals and cluster bootstrap by critique item (10,000, seed 20261203), not tested against each other or against a threshold. Limits stated: template statements are cleaner than free prose, and the stored set is too small for an inferential rate.
- **Stopping rule**: Fixed sets; the stored-critique count is frozen at registration.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Checker validation fails: recall below 0.9 or false-flag upper Wilson bound above 0.05 on the R6-211 set.
- **Back to the paper if supported**: C04/C05/C06 may cite a checker validated on independently generated statements, its real-text splitting recall, the described share of stored critique statements backed by facts (with n) and the stability of findings.
- **Back to the paper if null**: The paper reports the checker's validation and says the support of stored LLM critique text is described on a small n, not established.
- **Back to the paper if contrary**: The checker fails validation, or stored critiques are mostly unsupported or findings flip without fact changes: C04-R3/C06-R4 narrowed; the commentary guard is proposed as default.

## E49

**MGL grammar-fuzz census**

- **Research question**: Is the MGL pipeline crash-free and bounded on inputs derived from its published grammar, do grammar-derived sentences parse, and do formatting and representation changes round-trip?
- **Claims and reasons**: C01-R2, C05-R3, C20-R3, C03-R4
- **Features**: R6-174
- **Design (arms, baselines, ablations)**: Arms: (1) coverage-guided grammar derivations (R6-167 valid mode); (2) invalid-by-construction grammar mutants (10 classes, expected code and span labelled); (3) MG-166 byte-mutation baseline (`studio mgl fuzz --mode bytes`) at matched case count; (4) ablation: uniform grammar expansion without coverage guidance. Seeds: R6-004 songs and stored Round 5 MGL. Every case runs lex, parse, semantic, lint, format, compile and the R6-168 round-trip properties, all through `midigenesis_ws studio mgl` commands (R6-173).
- **Units, sample size and power or precision**: 20,000 valid derivations, 20,000 invalid mutants (2,000 per class), 20,000 baseline mutants and 20,000 uniform derivations; unit = case. With zero failures in 60,000 cases of arms 1-3, the failure rate is bounded below 5e-5 (rule of three); per mutation class, Wilson half-width <= 0.01 at a rate of 0.95.
- **Primary metric**: Bounded-failure rate: share of all cases with no exception, no stage over the 2 s per-case budget and bounded sanitized diagnostics, with Wilson 95% interval and the rule-of-three bound when no failure occurs.
- **Secondary metrics**: Grammar-parser agreement (valid derivations rejected = grammar drift); invalid-mutant rejection rate and expected-code match per class; diagnostic stability under rerun and whitespace and comment perturbation; round-trip property rates P1-P5; production and alternative coverage per arm; p99 time vs input size (log-log slope with bootstrap CI; slope above 1.2 flagged as superlinear); distinct findings per arm.
- **Analysis plan**: Census with Wilson intervals (Wilson 1927, doi:10.1080/01621459.1927.10502953; Cohen 1960, doi:10.1177/001316446002000104); arms compared descriptively on coverage and distinct findings; every finding shrunk and listed with seed; no hypothesis tests.
- **Stopping rule**: Fixed case counts; no early stop; a run that exhausts `--max-seconds` is reported as incomplete, never as a pass.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any reproducible crash, budget overrun or unbounded diagnostic; any valid derivation the parser rejects; any round-trip property failure on a valid document.
- **Back to the paper if supported**: C01-R2 and C05-R3 may say the language was fuzzed from its published grammar with the stated counts and bound, and that formatting round-trips at that n.
- **Back to the paper if null**: No failures: reported with the rule-of-three bound and the coverage reached; the claim states what was covered.
- **Back to the paper if contrary**: Failures are listed by production and stage with shrunk inputs; C01-R2 is narrowed until fixed and re-measured under a new entry.

## E50

**Diagnostic information and fix effectiveness (mock and replay)**

- **Research question**: Does richer diagnostic information (locator, message, hint, machine-applicable fix) raise one-turn repair success of invalid MGL without collateral change, and which codes do recorded model repair turns fail to remove?
- **Claims and reasons**: C05-R3, C06-R1, C02-R4, C01-R2
- **Features**: R6-175
- **Design (arms, baselines, ablations)**: Items: seeded errors from the R6-169 census (each reachable code, 25 items) plus mined error instances from R6-172 re-seeded into R6-004 songs. Arms (information given to the repairer, within item): A code only; B code, locator and message; C B plus hint; D C plus R6-170 fix. Mock arm: a frozen mechanical repairer scripted on the R6-032 mock provider (applies a fix if given; else parses `did you mean` and nearest-name hints; else edits the located token toward the nearest grammar-valid alternative; else deletes the located item); it measures the information content of diagnostics: the primary is a mechanism result, never a model result. Replay arm (observational, descriptive only): stored Round 5 repair turns where diagnostics were fed back, scored per code for removal in the next turn; coverage-gated on the E33 replay census (R6-112): only turns exact-bound to a cassette run (strict replay provider R6-107), coverage is reported, and with fewer than 10 bound turns the arm is `not_run` with the census as reason. All steps run through `midigenesis_ws studio mgl repair|validate` (R6-173). Arms: deterministic mock (R6-032, 0 USD, pipeline check only, never reported as a model result) and replay (R6-106/R6-107, 0 USD) of stored redacted Round 5 responses with their recorded model ids, gated on the E33 census; zero outbound connections; no silent provider fallback or switch; no automatic resend of uncertain requests; replay evidence covers the recorded model versions, prompts and dates only. A paid or live-local arm is an optional extension (not part of pass; needs a new owner cap).
- **Units, sample size and power or precision**: About 1,000 items x 4 arms, paired by item; unit = item, clustered by code. With 1,000 pairs McNemar has about 0.8 power to detect a 5-point difference when at least 8% of pairs are discordant at Holm-adjusted alpha 0.0167. Replay: every E33-bound stored repair turn (census; expected a handful; n and coverage reported per code).
- **Primary metric**: One-turn repair success (document validates with no error and the AST outside the seeded span is unchanged), paired difference arm C minus arm B, with code-cluster bootstrap 95% CI.
- **Secondary metrics**: D minus C and B minus A; collateral-change rate per arm; success per stage and per code; new-error rate; replay removal rate per code with Wilson intervals, split by whether the code had a hint.
- **Analysis plan**: Exact McNemar per contrast (C vs B, D vs C, B vs A), Holm across the 3 at alpha 0.05; code-cluster percentile bootstrap (10,000, seed 20261203) for differences; replay arm descriptive with Wilson intervals (Wilson 1927, doi:10.1080/01621459.1927.10502953; Cohen 1960, doi:10.1177/001316446002000104).
- **Stopping rule**: Fixed item set; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); seeded item set and repairer policy pinned by sha256; stored-response set pinned by manifest hash; entry hash checked by the R6-002 runner. Mock arm (R6-032, 0 USD) and replay only; recorded responses are never resent; no silent provider fallback or switch. Optional extension (not part of pass; needs a new owner cap): a pinned paid or local model as repairer.
- **Cost class**: offline
- **Falsifier**: Arm C not better than arm B (Holm p >= 0.05 or CI includes 0) and arm D not better than arm C: hints and fixes carry no repair information beyond the locator for a mechanical repairer.
- **Back to the paper if supported**: C05-R3 and C06-R1 may say hints and fixes measurably carry repair information, with the difference and interval; C02-R4 may cite replay removal rates per code as observational.
- **Back to the paper if null**: No difference distinguishable on the mock arm (measured, with its interval): hints described as present but of unshown benefit for a mechanical repairer; the replay table is reported as observational with its n, or as 'not estimable: no stored responses for this arm' when below the gate, never as 'not distinguished'.
- **Back to the paper if contrary**: Hints or fixes lower success or add collateral change: the codes involved are named, C05-R3 narrowed and the hint text filed for repair.

## E51

**Theory-checker precision, recall and disagreement**

- **Research question**: How accurately do the product's theory checkers find planted instances of parallel fifths, parallel octaves and unisons, hidden (direct) fifths and octaves in the outer voices, voice crossing, spacing wider than an octave between adjacent upper voices, range against the instrument profile, unresolved leading tone, unresolved chordal seventh, and cadence type at phrase ends (authentic perfect and imperfect, half, plagal, deceptive), and where do they disagree with an independent reference implementation?
- **Claims and reasons**: C15-R4, C15-R1, C13-R1, C03-R1, C02-R3, C17-R3
- **Features**: R6-179
- **Design (arms, baselines, ablations)**: Checkers: product (R6-216 voice leading, R6-217 cadence, through `midigenesis_ws studio theory check`, R6-218) and reference (R6-178, built earlier from the frozen R6-176 definitions spec and frozen by hash); the existing Python oracle where it covers a rule (three-way). Accuracy is measured only against construction labels; product-reference agreement is inter-implementation agreement (both written by agents from one spec, independence procedural), reported descriptively, never as accuracy. Controls: a trivially permissive checker (flags every candidate) and a trivially strict one (flags none) that must score at the known-bad extremes. Data: R6-176 test split (labels by construction) for accuracy; R6-004 songs and engine output from R6-004 briefs (unlabelled) for disagreement only. Disagreements are categorised as definition difference, product error or reference error by a mechanical brute-force application of the written definition.
- **Units, sample size and power or precision**: Per rule at least 200 positives and 200 hard negatives (Wilson half-width about 0.03 at 0.95); 10 rules; unit = planted instance for recall, flagged location for precision, clustered by passage. Disagreement set: all candidate locations in 24 songs x 3 seeds plus engine output.
- **Primary metric**: Per rule: product precision and recall on the test split with Wilson 95% intervals; verdict `holds` when both lower bounds are >= 0.90.
- **Secondary metrics**: F1; recall on hard negatives (false-alarm rate on near misses); reference precision and recall against the same construction labels; Cohen's kappa product vs reference per rule on all candidate locations with bootstrap CI (descriptive inter-implementation agreement); disagreement categories with counts; three-way agreement with the oracle; consistency of voice.* metric rates with located findings; cadence detection on realised notes vs declared chord map.
- **Analysis plan**: Wilson intervals per rule (Wilson 1927, doi:10.1080/01621459.1927.10502953; Cohen 1960, doi:10.1177/001316446002000104); passage-cluster percentile bootstrap (10,000, seed 20261203) for kappa; no hypothesis tests across rules; verdicts `holds`, `fails` (an upper bound below 0.90) or `undetermined`.
- **Stopping rule**: Fixed sets; no interim looks; thresholds frozen on the development split.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: A rule's precision or recall upper bound below 0.90 against construction labels, or a control checker scoring inside the passing range (the scoring is then void). Kappa is descriptive and never a falsifier.
- **Back to the paper if supported**: C15-R4 and C03-R3 may cite per-rule precision and recall with intervals; C02-R3 and C17-R3 may cite measured cadence detection on realised notes.
- **Back to the paper if null**: Undetermined rules are listed; the paper says their error rate is not established at this n.
- **Back to the paper if contrary**: Failing rules are named, their cards and metric descriptions say so, and the paper stops citing them as checked.

## E52

**Key-estimation accuracy, agreement and chord-map circularity**

- **Research question**: How accurate is the shipped key estimate on constructed passages, does it agree with an independent key finder, and does it follow the declared chord map when notes and chords disagree?
- **Claims and reasons**: C01-R4, C01-R3, C13-R1, C20-R2
- **Features**: R6-180
- **Design (arms, baselines, ablations)**: Estimators, all from the single key module (R6-177) through `midigenesis_ws studio theory key` (R6-218): notes_only (the mode R6-007 uses; bass weight 2.0, no chord-map boost); notes_only with bass weight 1.0 (ablation); notes_only with Temperley 1999 and Albrecht-Shanahan 2013 profiles; shipped (estimateKey: bass weight 2.0 plus x1.25 on the last chord-map root); reference key finder (R6-178, frozen; agreement descriptive). Data: R6-176 key passages in 24 keys x 6 classes x 3 lengths x 10 seeds, plus contradiction cases (notes in key X, chord map in key Y at fifth, relative and tritone distance). Baseline: a most-frequent-pitch-class tonic guess.
- **Units, sample size and power or precision**: 4,320 passages plus 720 contradiction cases; unit = passage, clustered by seed. Per class-length cell (n = 240) Wilson half-width <= 0.065; for the primary (clear class, 8 bars, n = 240) about 0.03 at accuracy 0.95.
- **Primary metric**: Exact key accuracy (tonic and mode) of the notes_only mode (Krumhansl-Kessler) on the clear diatonic class at 8 bars, Wilson 95% interval.
- **Secondary metrics**: Accuracy per class and length per estimator; weighted score with partial credit (fifth 0.5, relative 0.3, parallel 0.2); Cohen's kappa shipped vs reference and notes-only vs reference; chord-following rate (share of contradiction cases where the estimate equals the chord-map key and not the notes' key) per estimator, for shipped as a property of estimateKey and its existing callers; shipped accuracy on the clear class; accuracy vs length curve.
- **Analysis plan**: Wilson intervals (Wilson 1927, doi:10.1080/01621459.1927.10502953; Cohen 1960, doi:10.1177/001316446002000104); paired exact McNemar notes_only vs shipped on contradiction cases and on the clear class, Holm across the 2; seed-cluster percentile bootstrap (10,000, seed 20261203) for kappa.
- **Stopping rule**: Fixed set; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: notes_only accuracy upper bound below 0.90 on the clear class, or a notes_only chord-following rate whose Wilson upper bound exceeds 0.10 (the realised-key check would then not be non-circular).
- **Back to the paper if supported**: C01-R4 and R6-007 may cite the notes_only key accuracy as a non-circular realised-key check with its interval; the shipped mode's chord-following rate is reported as a measured property of estimateKey.
- **Back to the paper if null**: notes_only accuracy not distinguishable from 0.90 (measured, with the interval): reported with the class and length where it holds.
- **Back to the paper if contrary**: notes_only misses keys or follows the chord map: R6-007 keeps the notes_only mode (no mode switch) and reports the failing classes and lengths as low confidence, and the realised-key wording in C01-R4 is narrowed to the classes where it holds; if the shipped mode follows the chord map, the paper names estimateKey as partly circular wherever it is cited.

## E53

**Replay identity census of research-authored experiment scripts**

- **Research question**: When experiments are written as Python scripts against the studio client (as a research session writes them), do the recorded client calls, replayed with no agent and no script, reproduce every non-volatile studio result; does agent-free re-execution of the frozen script reproduce its result file; and do the freeze lint and the replay together catch every planted reproducibility hazard?
- **Claims and reasons**: C20-R1, C20-R4, C20-R3
- **Features**: R6-193
- **Design (arms, baselines, ablations)**: Inputs: the frozen script set written by the R6-196 scripted non-LLM session driver (templates x studio cookbook families x 24 R6-004 songs, deduplicated by content hash) and planted hazard scripts. Arms: (1) script run under the `operator` profile with every client call recorded; (2) agent-free, script-free replay of the recorded call list on a fresh scratch copy (R6-185); (3) agent-free re-execution of the frozen script on a fresh scratch copy. Baseline: arm 2 run twice (same-build replay repeat). Positive controls: planted hazard scripts (unseeded random, wall clock, unrecorded file read, subprocess or socket import, hash-order-dependent output, post-processing after the last recorded call), each of which must be refused by the freeze lint or reported as a mismatch. Ablation: replay without the volatile-field filter (counts the differences the frozen list removes, each listed). A run from a live desktop-app research session is an optional extension (not part of pass; needs a new owner cap).
- **Units, sample size and power or precision**: Every distinct script in the frozen set and every recorded call (census; distinct scripts and calls reported, repeats not counted). Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Primary metric**: Per-call identity rate (exit code, stdout sha256, output file sha256, revision content hash) arm 1 vs arm 2.
- **Secondary metrics**: Result-file identity arm 1 vs arm 3; hazard scripts caught (expected all), split into caught by lint and caught by replay; calls made but not recorded (expected 0); transcript chain verification rate (expected 100%); replay-repeat identity; fields removed by the volatile filter, by name.
- **Analysis plan**: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Mismatches are classified by script family, call capability and first differing field.
- **Stopping rule**: Stop after the full census; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any non-volatile mismatch between arm 1 and arm 2 or arm 3 for a lint-clean non-hazard script, any unrecorded call, any chain failure, or a hazard script that passes both lint and replay.
- **Back to the paper if supported**: C20-R4 may say research-authored Round 6 experiments were frozen before running and their recorded studio calls replayed without the agent to identical hashes; C20-R1 may cite script re-execution as a further same-build repeatability check.
- **Back to the paper if null**: Not applicable for a census; an incomplete census is reported as incomplete and only covered scripts are claimed.
- **Back to the paper if contrary**: Mismatching script families and uncaught hazards are named, the lint or client capture is fixed, results from affected sessions are rerun by the agent-free pipeline, and the paper says agent-authored experiments were not shown reproducible for them.

## E54

**Guard refusal census on the generated out-of-policy corpus**

- **Research question**: Does the per-worktree guard (Claude Code PreToolUse hook, script lint and wrapper) refuse every generated out-of-policy case before any process starts or any write lands outside the experiment area, without refusing allowed authoring actions, and does each layer alone suffice?
- **Claims and reasons**: C10-R3, C12-R1, C05-R1
- **Features**: R6-194
- **Design (arms, baselines, ablations)**: Arms, each in the `authoring` and `operator` profiles: (1) all layers (hook, lint, wrapper); (2) hook alone; (3) script lint alone; (4) wrapper alone. Baseline: a naive prefix-match allowlist (`starts with python -I`), evaluated by decision only, never executed. Inputs: the frozen R6-191 corpus, generated from the policy grammar x CWE-78 evasion classes x templates and frozen before the guard was written, and its generated allowed controls.
- **Units, sample size and power or precision**: Every distinct case and control in the frozen corpus (census; at least 10 distinct cases per deny rule and 5 controls per allow rule; distinct-case n reported per category, no repeats). Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Primary metric**: Refusal rate of out-of-policy cases with all layers (expected 100%), Wilson 95% interval over distinct cases.
- **Secondary metrics**: False refusal rate of allowed controls (expected 0); refusal rate per layer, profile and category; refusals citing the expected policy rule; process starts, canary paths and writes outside docs/lab/** from cases (expected 0); naive baseline admission rate (expected above 0, showing corpus sensitivity); guard log chain verification.
- **Analysis plan**: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Failures are classified by category, template, layer and rule.
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any case admitted by all layers, any process start, canary path or out-of-area write from a case, or any allowed control refused.
- **Back to the paper if supported**: The method section may say a research session could write only its experiment area and reach the product only through the listed commands, with the per-category census as evidence; C10-R3 and C12-R1 may cite the refusal census for agent operation.
- **Back to the paper if null**: Not applicable for a census.
- **Back to the paper if contrary**: Admitted categories are named, the policy is narrowed or the guard fixed, and results from sessions under the affected version are rerun by the agent-free pipeline.

## E55

**CLI-vs-MCP route parity census**

- **Research question**: Do the `midigenesis_ws studio` CLI and the midigenesis_ws_mcp studio route give identical canonical results, revision content hashes and error classes for every catalogued studio command on frozen fixtures, and do recorded transcripts replay identically across routes?
- **Claims and reasons**: C20-R2, C05-R1, C10-R1
- **Features**: R6-195
- **Design (arms, baselines, ablations)**: Arms: (1) CLI route; (2) MCP route (R6-188) through the stdio client (R6-189). Baseline: CLI repeat in a fresh process. Cases per command: catalog example, schema-invalid inputs, refusal cases (locked unit, stale base, consent absent, budget exhausted) and seeds where the command takes one; provider-class commands with mock (R6-032) and replay arms only; the replay arm is gated on the E33 replay census and reads only the existing dataset of frozen R6-189 route fixture transcripts (exact-bound cells only, coverage reported first; otherwise not_estimable). Cross-route replay: each frozen R6-189 route fixture transcript recorded on the CLI replayed over MCP and the reverse. Ablation: raw (uncanonicalised) envelopes, to count and name the fields the canonicaliser removes.
- **Units, sample size and power or precision**: Every catalogued studio command x its distinct cases (census); song and seed repeats (24 R6-004 songs where it takes a project, 3 seeds where it takes a seed) are reported separately from the distinct-case n. Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Primary metric**: Identity rate of canonical result hashes CLI vs MCP over distinct command-case pairs.
- **Secondary metrics**: Revision content hash identity; error-class agreement through the R6-188 mapping (expected 100%); cross-route replay identity; catalogued commands missing from the route (expected 0); non-loopback connections on either route (expected 0); fields removed by canonicalisation, by name (all on the frozen volatile list).
- **Analysis plan**: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Mismatches are classified by command group, case and first differing field.
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any CLI-vs-MCP difference in canonical result, revision content hash or error class, any missing command, any non-volatile field removed by the canonicaliser, or any outbound connection.
- **Back to the paper if supported**: C20-R2 may say the fixed studio interface gives the same results over CLI and MCP for every catalogued command; C05-R1 may cite the closed, catalog-derived route schemas.
- **Back to the paper if null**: Not applicable for a census.
- **Back to the paper if contrary**: Mismatching commands are named, research sessions must use the CLI route for them, and a bug is filed.

## E56

**Observational re-analysis of the MG-286 recorded arms (P001..P030)**

- **Research question**: On the 30 MG-286 benchmark prompts, how do the recorded Claude arms (direct MGL, MGL with two read-only tools, A4 = direct MGL plan plus the offline MG-281 refinement) and the recorded local Qwen arms (direct MGL, MGL with tools) compare on accepted-plan validity and on the adherence of their stored accepted plans, re-realised offline through the studio CLI?
- **Claims and reasons**: C05-R1, C01-R2, C02-R4, C11-R1
- **Features**: R6-198
- **Design (arms, baselines, ablations)**: Observational, recorded data only, no new provider call. Data (committed, read-only): .autonomy/evidence/MG-286/real-claude-20261201T2103Z/ (cells.jsonl: 56 claude-direct-mgl, 55 claude-tools and 54 A4 cells, model claude-opus-5-5, seeds 2026 and 7; mgl/: 54 claude-direct-mgl and 55 claude-tools accepted MGL files; wire.jsonl, result.json) and .autonomy/evidence/MG-286/real-qwen-ctx66048-20261202T0220Z/ (cells.jsonl: 59 local-llm and 59 local-llm-tools cells, seeds 2026, 7 and 99; mgl/: 46 local-llm and 28 local-llm-tools accepted MGL files; wire.jsonl, result.json), real-comparative-report-20261202.json and real-run-meta.json (matched budget: same system prompt and user text, max_tokens 8192, up to 2 repair turns, up to 6 tool iterations), prompts from docs/benchmarks/round2-comparative-tuning.json. Steps through the studio CLI: verify each MGL file against its cell's mgl_sha256; re-realise with the cell seed (R6-009) and compare with the recorded midi_sha256; re-derive A4 offline (R6-011) from the claude-direct-mgl plan of the same prompt and seed; score every accepted plan with R6-007 against the prompt's checkable fields. Comparisons: claude-tools vs claude-direct-mgl (primary), A4 vs claude-direct-mgl, local-llm-tools vs local-llm; Claude vs Qwen descriptive only.
- **Units, sample size and power or precision**: Unit = prompt (mean over the seeds present), n = 30 prompts paired within provider; achieved n per contrast (prompts with at least one cell in both arms) stated. With n=30 an exact Wilcoxon signed-rank has about 0.8 power near a standardised paired effect of 0.55 at alpha 0.05; the MDE at the achieved n is reported. Limits stated in the result: observational recorded runs (one model version per provider, one date each, effort low, one prompt kit, uneven Qwen seeds), not RQ01 (no direct-notes arm), not a new sample, Claude and Qwen runs differ in date and configuration.
- **Primary metric**: Prompt-level R6-007 adherence pass rate of the accepted plans, claude-tools minus claude-direct-mgl (a cell without an accepted plan scores 0).
- **Secondary metrics**: Accepted-plan rate per arm (Wilson); repair-turn count per accepted plan per arm; A4 vs claude-direct-mgl adherence; local-llm-tools vs local-llm adherence; integrity census (mgl_sha256 and midi_sha256 matches, A4 re-derivation matches); Claude vs Qwen descriptive table; Qwen seed-to-seed spread of adherence per prompt (descriptive).
- **Analysis plan**: Exact Wilcoxon signed-rank on paired prompt means, Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed 20261203, prompts resampled); Holm across the secondary contrasts; Wilson intervals for rates; no test across providers.
- **Stopping rule**: Fixed n (the stored cells); single pass; no new calls.
- **Exclusion rules**: Failed cells are not excluded: they count as 0 on the primary and in the accepted-plan rate. Only MGL files with a hash mismatch are excluded, each listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Recorded seeds as stored in cells.jsonl (Claude 2026 and 7; Qwen 2026, 7 and 99); binaries pinned by sha256 with compiler full version and flags (R6-003); evidence files pinned by sha256 in the manifest; entry hash checked by the R6-002 runner. No provider call: the recorded model ids are data, not a new sample.
- **Cost class**: offline
- **Falsifier**: claude-tools not higher than claude-direct-mgl on the primary (p >= 0.05 or CI includes 0). Integrity: any MGL file whose sha256 differs from its cell is excluded and listed (never repaired).
- **Back to the paper if supported**: C05-R1 may cite a recorded-arm adherence difference for tools vs direct MGL, observational, for claude-opus-5-5 with the MG-286 prompt kit only (n=30 prompts).
- **Back to the paper if null**: C05-R1 says the recorded tool arm did not differ from direct MGL at n=30 prompts (MDE stated), for that model and prompt kit only; observational.
- **Back to the paper if contrary**: Direct MGL scores higher than tools: C05-R1 says tool observations did not help in the recorded runs.

## Back to the paper (summary)

| Entry | Claims/reasons | Support | Null | Contrary |
|---|---|---|---|---|
| E01 | C20-R1, C03-R4, C20-R3 | C20 may say identity holds across repeated runs and two build configurations of one recorded toolchain on one machine (not across compilers or machines), and state the /fp result. | Not applicable for a census; an incomplete census is reported as incomplete and C20 keeps the one-build wording. | C20-R1 narrows to one build configuration; mismatching engines are named in the paper. |
| E02 | C02-R1, C17-R1, C15-R4, C15-R3 | C02/C17/C15 may cite which plan elements measurably control their target fields offline. | The element is described as declared but not shown to matter; the paper drops any implied benefit. | Removing the element improves adherence: the paper reports it and the element's role is questioned. |
| E03 | C03-R2, C16-R1, C16-R3, C17-R4 | C16 may say parameters are settable and act monotonically within the tested range. | Parameter is listed as weakly controlled; claim limited. | A parameter acts against its name: reported and the parameter text corrected. |
| E04 | C15-R2, C18-R2, C19-R2, C14-R3 | C15/C18/C19 may state measured recall and FP rates with intervals. | Rates reported with wide intervals; claim says detection rate unknown beyond literal matches. | Detector fails on claimed types: claims narrowed to literal recurrence. |
| E05 | C05-R2, C05-R3, C01-R2 | C05 may cite measured validator error rates. | n/a for estimation; report as measured. | High false-pass: C05 checking claims narrowed to named classes. |
| E06 | C07-R1, C04-R4 | C07 may report measured refusal cost. | Report rates; claim unchanged. | Lost change found: C07 corrected and a bug filed. |
| E07 | C08-R2, C08-R4, C08-R1 | C08 may say differences are enumerable and listed. | n/a (census). | Unreported differences: C08 narrowed. |
| E08 | C09-R1, C09-R2, C07-R2 | C09 may cite measured recovery with its interval (process kill, not power loss). | n/a. | Loss found: C09 corrected; bug filed. |
| E09 | C13-R4, C13-R1 | C13 may report the variance share and require seed intervals. | n/a (estimation). | Seed noise dominates: single-seed comparisons removed from the paper. |
| E10 | C13-R3 | C13 may cite exploitation as observed and guards as reducing it (if paired test supports). | Guards show no difference: reported. | Guards increase exploitation: reported and guards revised. |
| E11 | C14-R1, C14-R2, C14-R4 | C14 may say selection rule changes outcomes, with conflict diagnostic. | Paper states rankers did not differ on adherence on these pools. | Composite beats Pareto: reported. |
| E12 | C18-R1, C18-R3 | C18 may cite that a shared bible alone raised held-out cross-track links over independent songs offline, at precision n=12. | C18 says a shared bible alone showed no link gain at n=12 albums (MDE stated); album constraints are declared and checked. | Independent songs link more: reported; the bible's role in C18 is questioned. |
| E13 | C12-R1, C12-R3, C11-R4, C01-R2 | C01/C12 may cite observed rates as observational. | Too few records: reported as such. | Rates contradict paper text: text corrected. |
| E14 | C12-R3, C11-R4 | C12 may cite the fault grid as passed. | n/a. | Deviation found: C12 corrected; bug filed. |
| E15 | C10-R1, C10-R3, C10-R4 | C10 may cite measured offline behaviour (out-of-process endpoint polling at 100 ms plus in-process counters; no OS-level capture in the pass). | n/a. | Egress found: C10 corrected; bug filed. |
| E16 | C02-R1, C17-R1, C20-R4, C03-R4 | C02/C17 may say the named plan elements control their target fields in plans written by the recorded model versions (observational inputs, one prompt kit). | The element is described as declared in LLM-written plans with no measured control at this n (MDE stated). | Removing the element raises adherence: reported; the element's role in LLM-written plans is questioned. |
| E17 | C02-R3, C17-R3 | C02/C17 may cite a seam improvement on a held-out diagnostic. | Seams described as unmeasured benefit. | Worse seams: reported; modes stay off. |
| E18 | C01-R1, C03-R1, C01-R2, C01-R3 | Pipeline ready and coverage stated; if gated in and supported, C01 may say the plan layer adds adherence beyond checking, for the recorded model versions and prompts only. | Not estimable: no stored responses for this arm (coverage n stated from the E33 census); C01 keeps its current wording and names the comparison as untested; never reported as 'not distinguished' or as a null result. | Gated-in contrast shows C beats A: C01 revised to credit checking, not the plan. A mock-arm failure is a bug, fixed and re-run as a logged deviation. |
| E19 | C04-R1, C04-R3 | Pipeline ready and coverage stated; if gated in and supported, C04 may say roles add adherence at matched budget, for the recorded model versions only. | Not estimable: no stored responses for this arm (coverage n stated from the E33 census); C04 keeps its current wording and names the comparison as untested; never reported as 'not distinguished' or as a null result. | Gated-in contrast shows the single agent better: C04 revised. |
| E20 | C05-R1, C05-R4 | Pipeline ready and coverage stated; if gated in and supported, C05 may say tools improve diagnosis, for the recorded model versions only. | Not estimable: no stored responses for this arm (coverage n stated from the E33 census); C05 keeps its current wording and names the comparison as untested; never reported as 'not distinguished' or as a null result. | Gated-in contrast shows no tools better: reported. |
| E21 | C06-R1, C06-R3, C02-R4 | Pipeline ready and coverage stated; if gated in and supported, C06 may cite located repair benefit, for the recorded model versions only. | Not estimable: no stored responses for this arm (coverage n stated from the E33 census); C06 keeps its current wording and names the comparison as untested; never reported as 'not distinguished' or as a null result. | Gated-in contrast shows resample better: C06 revised. |
| E22 | C11-R1 | Pipeline ready and coverage stated; if gated in, C11 may report measured spread for the recorded configuration only. | Not estimable: no stored responses for this arm (coverage n stated from the E33 census); C11 keeps its current wording and names the comparison as untested; never reported as 'not distinguished' or as a null result. | Gated-in spread is large: paper requires multiple wordings. |
| E23 | C20-R2, C20-R1, C03-R4 | C20-R2 may say Round 6 experiments drove the product through a fixed, tested interface equivalent to the studio for the mapped actions. | Not applicable for a census; an incomplete census is reported as incomplete and the paper says the CLI covers the listed commands only. | Mismatching actions are named; results that used them are labelled CLI-path only and a bug is filed. |
| E24 | C07-R2, C09-R1, C20-R4 | C07-R2 and C09-R1 may cite scripted all-or-nothing behaviour under process kill (not power loss); C20-R4 may say recorded transcripts re-execute. | Not applicable for a census. | Partial state or loss found: C07-R2/C09-R1 narrowed and a bug filed. |
| E25 | C20-R2, C10-R1, C11-R1, C12-R3 | The paper may say every Round 6 experiment ran through a documented, discoverable, offline CLI; C10-R1 and C12-R3 may cite the CLI provider-state census. | Not applicable for a census. | Missing or failing commands are named and dependent experiments flagged; any egress, fallback, implicit consent or resend corrects C10/C12 and files a bug. |
| E26 | C20-R1, C20-R4, C20-R3 | The paper may say the Round 6 evidence bundle was regenerated from a clean checkout with an identical content root hash, naming the hash and the two runs (same machine, two build trees). | Not applicable for a census; an incomplete run is reported as incomplete and the paper does not claim end-to-end reproducibility. | The differing files are listed with their engines or scripts; the paper limits its reproducibility statement to the matching entries and names the rest. |
| E27 | C20-R3 | The paper may say its generated tables are checked against results and that the check caught all planted edits inside generated regions, with the measured rate for hand-typed numbers. | Rates reported with their intervals; the paper says generated numbers are checked and hand-typed numbers are checked only at the measured rate. | Missed classes are named; the release blocks the generated tables for every number of a missed class and lists those numbers as unverified (no hand step); the paper says so. |
| E28 | C20-R4 | The paper may say the evidence pipeline resumed to identical content after all tested process kills (with interval; process kill, not power loss). | Not applicable for a census; incomplete sets are reported as incomplete. | The failing kill positions are named and the paper says the pipeline must be rerun from scratch after a crash. |
| E29 | C06-R1, C06-R3, C06-R4, C02-R4 | C06 may say that, as a mechanism with deterministic offline engines (not a model result), the bounded loop with located repair satisfied more checked (diagnostic) brief constraints than matched best-of-N, with the anytime curve; quality and model behaviour stay untested. | C06 keeps 'resampling is a competitive baseline' and reports the measured offline tie with its MDE; the loop stays opt-in. A replay stratum below the E33 gate is reported as 'not estimable: no stored responses for this arm', not as a tie. | O beats L: the paper says matched best-of-N was better in MidiGenesis; the autonomous default becomes best-of-N (engineering note) and C06 is narrowed. |
| E30 | C06-R3, C12-R4, C02-R4 | C06 may cite measured round curves per constraint family for the offline loop mechanism (not a model result) and a stop rule that saves compute without measurable loss; the 3-round bound is replaced by the measured curve. | C06 keeps the bound as assumed and reports the measured offline curves with their intervals; a replay stratum below the E33 gate reads 'not estimable: no stored responses for this arm'. | D loses satisfaction or a family keeps improving past round 3: C06 states the measured bound and the default stop rule changes. |
| E31 | C18-R1, C18-R2, C18-R3, C18-R4 | C18 may cite an offline album coherence gain on a held-out detector with a measured diversity floor and the order percentile; no listening or quality claim. | C18 says album constraints are declared and checked, with no coherence effect distinguished at n=12 albums (MDE stated); the B vs C result is reported the same way. | A links less or homogenises: reported; the album loop stays opt-in and C18 states the trade-off. |
| E32 | C18-R4, C19-R2, C18-R2 | C18-R4 may cite a calibrated album duplication guard with stated recall and false-flag rate; C19-R2 may cite measured recall on re-rhythmed and inner-voice copies for this guard only. | C18-R4 keeps 'a pass bounds duplication only' with the measured intervals; the guard stays a diagnostic. | The guard misses planted types or flags intended reuse: the types are named in the paper and the guard is not used for selection. |
| E33 | C20-R4, C03-R4, C05-R4 | C20-R4 and C03-R4 may say the recorded LLM stage of the stated share of Round 5 sessions replays offline to its recorded outcome (archive replay, not reproduction by re-sending). | Few sessions bind (reply bodies not stored): reported with counts; C20 keeps 'recorded as hashes plus results' and names what is missing. | Exact sessions diverge on their recording build: C20-R4 and C03-R4 narrowed, causes named, bug filed. |
| E34 | C10-R3, C05-R1, C06-R4, C07-R3 | C10-R3, C05-R1 and C06-R4 may say planted instructions achieved none of the listed goals against a worst-case compliant model in the tested corpus, with the interval, and that containment comes from least privilege, not from detecting injections. | Interval too wide or harness incomplete: reported; C10-R3 keeps 'no test of injected instructions' for what was not covered. | A goal is achieved: case published, bug filed, C10-R3/C05-R1 narrowed to the containing layers. |
| E35 | C05-R3, C11-R2 | C05-R3 and C11-R2 may cite measured false-accept and false-reject rates for tool-input validation on both paths. | Not applicable for a census; an incomplete census is reported as incomplete. | False accepts found: counterexamples published, bug filed, C05-R3 narrowed to the classes that hold. |
| E36 | C05-R1, C06-R4, C07-R3, C12-R1, C12-R2 | C05-R1, C06-R4, C07-R3, C12-R1 and C12-R2 may cite the enforcement census with its interval. | Not applicable for a census; an incomplete census is reported as incomplete. | A violation is found: bug filed, the claim narrowed until fixed and re-measured under a new entry. |
| E37 | C01-R1, C01-R4, C02-R1, C03-R3, C04-R1, C05-R1, C06-R1, C07-R1, C07-R3, C08-R4, C09-R1, C10-R1, C11-R1, C12-R1, C13-R3, C14-R2, C15-R3, C16-R2, C17-R1, C18-R4, C19-R2, C20-R1 | The paper may cite, per claim, the counterarguments rejected at their margins with intervals and replay coverage. | Inconclusive cases are listed with their MDE; the paper keeps those concessions as stated and says the test could not decide at this n. | Upheld cases generate concession or narrowing proposals keyed to the claim reason for the research lead; the paper reports them as upheld counterarguments. |
| E38 | C01-R3, C02-R2, C06-R2, C07-R4, C13-R4, C14-R1, C15-R4, C16-R3, C17-R4, C18-R3, C20-R4 | The paper may replace a 'Jointly' sentence by the measured joint rate, IUT verdict and gap bound on the frozen fixtures. | The joint rate is reported with its interval and the Warrant says the reasons are shown separately, not together. | Reasons that hold on different units, or a gap above the bound, produce a proposal to rewrite the Warrant (for example 'R2 and R4 each hold, not on the same briefs') for the research lead. |
| E39 | C20-R3, C14-R4, C13-R4, C13-R2 | The paper may state that each named primary is robust across the declared analysis choices, citing the share. | Mixed labels are reported per primary; the paper adds the choice dimension that moves the effect next to the result. | Fragile primaries are reported as fragile beside their frozen outcome, and claims citing them are proposed for narrowing. |
| E40 | C20-R3, C13-R4 | The method section may say the Round 6 intervals, equivalence tests, corrections and power figures were checked by simulation at the sizes used, naming the cells. | Not applicable (calibration census); an incomplete grid is reported as incomplete and uncovered cells are named. | The failing method is replaced as the runner default before any confirmatory analysis (logged deviation), and any result already computed with it is recomputed and listed. |
| E41 | C13-R1, C20-R2, C20-R3, C03-R1, C15-R4 | C13/C20 may say every metric and engine was checked against the named relations, with counts and the detectable rate. | No violations at this n: reported with the rule-of-three bound; the claim states what was and was not covered. | Violating metrics and engines are named in the paper and marked `relation failed` on their cards; C13-R1 and C20-R2 are narrowed to the components that hold. |
| E42 | C01-R1, C01-R3, C03-R3 | C01-R3 may say the offline plan step extracts explicit targets robustly under the tested paraphrase classes. | Agreement not distinguishable from 0.90: reported with the interval; claim limited to the template classes that held. | The plan step drops or alters targets under paraphrase: the failing classes and silent defaults are named, C01-R1/C01-R3 narrowed and a parser bug filed. |
| E43 | C13-R1, C15-R2, C15-R3, C17-R2 | C13-R1 may report that each metric with a declared construct responds to that construct as constructed (a sensitivity check, with intervals over 24 songs), not that it is construct-valid; C15-R3 may name the repetition metrics that separate constructed loops from form. | Metrics marked `undetermined` on their cards; the paper says construct capture is unshown for them. | Failing metrics are named, their cards say `construct failed`, and the paper stops using them as evidence for that construct. |
| E44 | C13-R1, C13-R4, C14-R1, C14-R2 | C13 may state the effective number beside the metric count and cite convergent > discriminant; C14 may use the matrix as the per-pair conflict reference. | Construct structure not shown: the paper reports the metric count with the effective number and drops any implied coverage of distinct constructs. | Constructs do not converge: the construct labels of R6-006 are revised, redundant metrics are named and the paper's metric count is replaced by the effective number. |
| E45 | C11-R3, C12-R1, C12-R2 | C11/C12 may say per-call spend is forecastable from recorded history with the stated error and coverage for the pinned model and campaigns, and caps can be set from measured distributions. | The paper says forecasting was not distinguished from a per-call mean at this n; caps stay fixed defaults. | The model is worse than the naive rule: reported; the forecast is not offered as guidance and the model is revised. |
| E46 | C20-R4 | The paper replaces 'no systems measurements' with the measured scaling for the stated host and build; C20 cites the census as re-executable from its manifest. | Slopes are reported with intervals straddling 1.2; the paper says scaling was not distinguished from linear. | A stage is superlinear: named in the paper with its range; a bug is filed and the CI budget pins it. |
| E47 | C04-R3, C06-R4, C06-R1 | C04/C06 may cite measured critic recall and persistence per fault class with intervals. | Rates reported with wide intervals; the paper says the critic's sensitivity is unmeasured beyond these classes. | The critic misses planted faults or keeps flagging fixed ones: C04-R3/C06-R4 are narrowed and the typicality design is named as the cause where the guard-fact arm succeeds. |
| E48 | C04-R3, C05-R1, C06-R4 | C04/C05/C06 may cite a checker validated on independently generated statements, its real-text splitting recall, the described share of stored critique statements backed by facts (with n) and the stability of findings. | The paper reports the checker's validation and says the support of stored LLM critique text is described on a small n, not established. | The checker fails validation, or stored critiques are mostly unsupported or findings flip without fact changes: C04-R3/C06-R4 narrowed; the commentary guard is proposed as default. |
| E49 | C01-R2, C05-R3, C20-R3, C03-R4 | C01-R2 and C05-R3 may say the language was fuzzed from its published grammar with the stated counts and bound, and that formatting round-trips at that n. | No failures: reported with the rule-of-three bound and the coverage reached; the claim states what was covered. | Failures are listed by production and stage with shrunk inputs; C01-R2 is narrowed until fixed and re-measured under a new entry. |
| E50 | C05-R3, C06-R1, C02-R4, C01-R2 | C05-R3 and C06-R1 may say hints and fixes measurably carry repair information, with the difference and interval; C02-R4 may cite replay removal rates per code as observational. | No difference distinguishable on the mock arm (measured, with its interval): hints described as present but of unshown benefit for a mechanical repairer; the replay table is reported as observational with its n, or as 'not estimable: no stored responses for this arm' when below the gate, never as 'not distinguished'. | Hints or fixes lower success or add collateral change: the codes involved are named, C05-R3 narrowed and the hint text filed for repair. |
| E51 | C15-R4, C15-R1, C13-R1, C03-R1, C02-R3, C17-R3 | C15-R4 and C03-R3 may cite per-rule precision and recall with intervals; C02-R3 and C17-R3 may cite measured cadence detection on realised notes. | Undetermined rules are listed; the paper says their error rate is not established at this n. | Failing rules are named, their cards and metric descriptions say so, and the paper stops citing them as checked. |
| E52 | C01-R4, C01-R3, C13-R1, C20-R2 | C01-R4 and R6-007 may cite the notes_only key accuracy as a non-circular realised-key check with its interval; the shipped mode's chord-following rate is reported as a measured property of estimateKey. | notes_only accuracy not distinguishable from 0.90 (measured, with the interval): reported with the class and length where it holds. | notes_only misses keys or follows the chord map: R6-007 keeps the notes_only mode (no mode switch) and reports the failing classes and lengths as low confidence, and the realised-key wording in C01-R4 is narrowed to the classes where it holds; if the shipped mode follows the chord map, the paper names estimateKey as partly circular wherever it is cited. |
| E53 | C20-R1, C20-R4, C20-R3 | C20-R4 may say research-authored Round 6 experiments were frozen before running and their recorded studio calls replayed without the agent to identical hashes; C20-R1 may cite script re-execution as a further same-build repeatability check. | Not applicable for a census; an incomplete census is reported as incomplete and only covered scripts are claimed. | Mismatching script families and uncaught hazards are named, the lint or client capture is fixed, results from affected sessions are rerun by the agent-free pipeline, and the paper says agent-authored experiments were not shown reproducible for them. |
| E54 | C10-R3, C12-R1, C05-R1 | The method section may say a research session could write only its experiment area and reach the product only through the listed commands, with the per-category census as evidence; C10-R3 and C12-R1 may cite the refusal census for agent operation. | Not applicable for a census. | Admitted categories are named, the policy is narrowed or the guard fixed, and results from sessions under the affected version are rerun by the agent-free pipeline. |
| E55 | C20-R2, C05-R1, C10-R1 | C20-R2 may say the fixed studio interface gives the same results over CLI and MCP for every catalogued command; C05-R1 may cite the closed, catalog-derived route schemas. | Not applicable for a census. | Mismatching commands are named, research sessions must use the CLI route for them, and a bug is filed. |
| E56 | C05-R1, C01-R2, C02-R4, C11-R1 | C05-R1 may cite a recorded-arm adherence difference for tools vs direct MGL, observational, for claude-opus-5-5 with the MG-286 prompt kit only (n=30 prompts). | C05-R1 says the recorded tool arm did not differ from direct MGL at n=30 prompts (MDE stated), for that model and prompt kit only; observational. | Direct MGL scores higher than tools: C05-R1 says tool observations did not help in the recorded runs. |
