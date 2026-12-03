# Round 6 experiment preregistration (RP-162)

Research proposal. Engineering runs each entry as the Round 6 feature named in it; the research lead alone changes the paper. Rendered from `docs/lab/round6/tools/r6_experiments.py` by `build_proposal.py`.

## Conventions (binding for every entry)

- Freeze rule: the entry text is committed and its sha256 recorded in the run manifest before the first run; the R6-002 runner refuses a run whose registered hash differs; every later change is a logged deviation in `deviations.md`, reported with the result.
- Alpha 0.05 two-sided. One primary metric per experiment; secondaries are Holm-corrected within the entry; where an entry has several primary contrasts it says so and Holm-corrects across them.
- Proportions: Wilson 95% intervals. Medians and differences: percentile bootstrap, 10,000 resamples, seed 20261203. Units are fixed before the run and resampled as clusters where items share a song or brief.
- Deterministic experiments are censuses of frozen sets: any single mismatch falsifies; count and Wilson interval of the identity rate are reported.
- Metrics are diagnostics, not quality judgements. No listening judgements, no human participants, no fabricated listening. Independent fixtures only; no copied music; no artist imitation.
- Every result states the outcome (support, null or contrary), the estimate with interval and the minimum detectable effect at the achieved n; null and contrary results are reported like supporting ones.
- Provider arms: offline mock arm first; paid arms only under a new owner cap (a stopping condition); recorded consent; pinned model id; no silent provider fallback; no automatic resend of uncertain requests.
- Offline default: zero outbound connections in offline entries; mg_core stays Qt-free.

## Index

| Entry | Title | Features | Cost |
|---|---|---|---|
| [E01](#e01) | X1b cross-compiler and cross-machine determinism | R6-022 | offline |
| [E02](#e02) | Plan ablation suite (offline) | R6-053 | offline |
| [E03](#e03) | X3b compiled-song parameter adherence | R6-054 | offline |
| [E04](#e04) | Detector calibration against planted labels | R6-020 | offline |
| [E05](#e05) | Validator error rates | R6-021 | offline |
| [E06](#e06) | X4b edit contracts under several principals | R6-031 | offline |
| [E07](#e07) | X5b MIDI export roundtrip | R6-028 | offline |
| [E08](#e08) | X8 kill-and-recover over real histories | R6-026 | offline |
| [E09](#e09) | Seed variance of metrics and composite | R6-050 | offline |
| [E10](#e10) | Composite exploitation probe | R6-051 | offline |
| [E11](#e11) | X7b selection comparison and missingness audit | R6-052 | offline |
| [E12](#e12) | RQ18 offline album structure | R6-057 | offline |
| [E13](#e13) | Telemetry and stored-attempt mining | R6-046 | offline |
| [E14](#e14) | RQ12 mocked provider fault grid | R6-033 | offline |
| [E15](#e15) | Canary egress test | R6-048 | offline |
| [E16](#e16) | Re-realisation of recorded LLM plans | R6-024 | offline |
| [E17](#e17) | Seam baseline | R6-055 | offline |
| [E18](#e18) | RQ01 plan vs direct notes vs checked LLM (capped) | R6-038, R6-035 | capped |
| [E19](#e19) | RQ04 roles vs single agent (capped) | R6-039, R6-034 | capped |
| [E20](#e20) | RQ05 seeded-fault diagnosis (capped) | R6-040, R6-036 | capped |
| [E21](#e21) | Repair vs resample vs self-critique (capped) | R6-041, R6-037 | capped |
| [E22](#e22) | Local Qwen configuration spread | R6-042 | local-model |

## E01

**X1b cross-compiler and cross-machine determinism**

- **Research question**: Is offline realisation byte-identical across MSVC VS 2022 (CI) and VS 2026 (local) builds and two machines, and does /fp mode matter?
- **Claims and reasons**: C20-R1, C03-R4, C20-R3
- **Features**: R6-022
- **Design (arms, baselines, ablations)**: Arms: (1) local VS 2026 Release; (2) CI VS 2022 Release; (3) local with /fp:fast probe build (ablation). Baseline: arm 1 run twice (same-build repeat).
- **Units, sample size and power or precision**: All engine fixtures plus 24 R6-004 MGL songs x 3 seeds (census). Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Primary metric**: SMF sha256 identity rate arm 1 vs arm 2.
- **Secondary metrics**: Identity rate arm 1 vs /fp:fast; metric-value identity (all registry metrics) arm 1 vs 2; per-engine mismatch list.
- **Analysis plan**: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Mismatches are classified by engine and first differing event.
- **Stopping rule**: Stop after the full census; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any arm 1 vs arm 2 SMF mismatch not attributable to a recorded flag difference.
- **Back to the paper if supported**: C20 may say identity holds across the two recorded toolchains and machines (not across all compilers).
- **Back to the paper if null**: Not applicable for a census; an incomplete census is reported as incomplete and C20 keeps the one-build wording.
- **Back to the paper if contrary**: C20-R1 narrows to one build; mismatching engines are named in the paper.

## E02

**Plan ablation suite (offline)**

- **Research question**: Does each plan element (form, THEME reuse, FOLLOW HARMONY, REGISTER, role context) improve the plan-adherence it is meant to control?
- **Claims and reasons**: C02-R1, C17-R1, C15-R4, C15-R3
- **Features**: R6-053
- **Design (arms, baselines, ablations)**: Arms: full plan (baseline) vs five ablations, one element removed each: flat single SECTION; THEME stripped; FOLLOW HARMONY stripped; REGISTER off; independent role context. Plus a looped-control arm (one section repeated) for the loop-vs-form check.
- **Units, sample size and power or precision**: 24 R6-004 songs/briefs x 5 seeds; unit = brief (seed mean). Paired design; with n=24 Wilcoxon signed-rank has about 0.8 power for a standardised paired effect of 0.75 at Holm-adjusted alpha 0.01 (5 contrasts).
- **Primary metric**: Element-specific adherence pass rate from R6-007 (per ablation the field the element controls: section structure, motif recurrence, chord fit, register collisions, role-plan adherence), paired difference full minus ablated.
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

**Detector calibration against planted labels**

- **Research question**: What are the recall and false-positive rates of the motif finder, development detector, originality screen and near-duplicate threshold on planted transforms?
- **Claims and reasons**: C15-R2, C18-R2, C19-R2, C14-R3
- **Features**: R6-020
- **Design (arms, baselines, ablations)**: Planted transforms (R6-018) with labels from construction; negatives = unrelated independent songs. Calibration split (thresholds may be tuned) and test split (frozen) 50/50 by song.
- **Units, sample size and power or precision**: Test split of 12 songs x 7 transforms x 4 sizes = 336 positives plus 336 negatives; Wilson half-width about 0.05 at rate 0.8.
- **Primary metric**: Recall at the shipped threshold on the test split, per detector (one primary per detector; detectors reported separately, Holm across detectors for comparisons to 0.8).
- **Secondary metrics**: False-positive rate; recall by transform type; ROC AUC; calibrated threshold from the calibration split.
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
- **Design (arms, baselines, ablations)**: Export SMF and MusicXML, re-import with MidiGenesis; methods: exact event diff and onset/pitch F1. Optional third-party reader arm (owner download approval).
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
- **Design (arms, baselines, ablations)**: Kill points sampled uniformly in time during commit, autosave, promote, merge; recover and verify hashes. Owner-run power-cut arm optional.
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

**RQ18 offline album structure**

- **Research question**: Does a shared album bible raise cross-track coherence measures over independent tracks, and is the arc check better than a shuffled-order baseline?
- **Claims and reasons**: C18-R1, C18-R2, C18-R3, C18-R4
- **Features**: R6-057
- **Design (arms, baselines, ablations)**: Arms: shared bible vs independent tracks vs shared bible with shuffled order (baseline for arc).
- **Units, sample size and power or precision**: 12 albums x 6 tracks per arm; unit = album.
- **Primary metric**: Cross-track motif link rate (R6-019), shared vs independent.
- **Secondary metrics**: Palette conformity; arc percentile vs shuffle; duplication screen hits.
- **Analysis plan**: Mann-Whitney U across albums; Hodges-Lehmann shift with bootstrap CI; Holm for secondaries.
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Link rate not higher with the bible (p >= 0.05).
- **Back to the paper if supported**: C18 may cite offline album coherence effects.
- **Back to the paper if null**: Album layer described as declared constraints without a measured effect.
- **Back to the paper if contrary**: Independent tracks link more: reported.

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
- **Design (arms, baselines, ablations)**: 7 fault types x 3 policies on the mock provider; deterministic.
- **Units, sample size and power or precision**: 21 cells x 10 repeats (census). Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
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
- **Design (arms, baselines, ablations)**: Offline runs with canaries in briefs and notes; mock-provider runs through a logging loopback mock; optional owner-run pktmon capture.
- **Units, sample size and power or precision**: 24 briefs x full offline flow (census). Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Primary metric**: Count of outbound connections and canary occurrences outside loopback in offline runs.
- **Secondary metrics**: Payload category census on mock runs; transcript content census.
- **Analysis plan**: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any outbound connection or canary egress in an offline run.
- **Back to the paper if supported**: C10 may cite measured offline behaviour (process scope, plus OS capture if run).
- **Back to the paper if null**: n/a.
- **Back to the paper if contrary**: Egress found: C10 corrected; bug filed.

## E16

**Re-realisation of recorded LLM plans**

- **Research question**: Do stored LLM-written plans re-realise to their recorded outputs on the recording build?
- **Claims and reasons**: C20-R4, C03-R4
- **Features**: R6-024
- **Design (arms, baselines, ablations)**: All stored plans; same build vs current build.
- **Units, sample size and power or precision**: All stored plans (census). Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Primary metric**: SMF identity rate on the recording build.
- **Secondary metrics**: Identity rate on the current build; mismatch classes.
- **Analysis plan**: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate.
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any mismatch on the recording build.
- **Back to the paper if supported**: C20 may say recorded LLM plans are re-executable offline.
- **Back to the paper if null**: n/a.
- **Back to the paper if contrary**: Mismatch: C20 narrowed.

## E17

**Seam baseline**

- **Research question**: Do boundary-aware engines improve seam metrics over current engines?
- **Claims and reasons**: C02-R3, C17-R3
- **Features**: R6-055
- **Design (arms, baselines, ablations)**: Arms: current engines (baseline) vs boundary-aware (R6-014); same plans and seeds.
- **Units, sample size and power or precision**: 24 songs x 5 seeds; paired by song; same power argument as E02 for one contrast at alpha 0.05 (d about 0.6).
- **Primary metric**: Cadence-at-boundary rate (R6-014 seam metric), paired difference.
- **Secondary metrics**: Pitch jump and density step at seams; within-section metrics unchanged (non-inferiority, margin 0.05).
- **Analysis plan**: Wilcoxon signed-rank; Hodges-Lehmann CI; Holm for secondaries.
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: No improvement (p >= 0.05).
- **Back to the paper if supported**: C02/C17 may cite a seam improvement as diagnostic.
- **Back to the paper if null**: Seams described as unmeasured benefit.
- **Back to the paper if contrary**: Worse seams: reported; mode stays off.

## E18

**RQ01 plan vs direct notes vs checked LLM (capped)**

- **Research question**: On the same briefs, does an LLM writing an MGL plan compiled by engines meet stacked explicit constraints more often than the LLM writing notes directly, and than direct notes plus the same checks and best-of-k at matched calls?
- **Claims and reasons**: C01-R1, C03-R1, C01-R2, C01-R3
- **Features**: R6-038, R6-035
- **Design (arms, baselines, ablations)**: Arms: A plan+compile; B direct notes; C B plus lint, verifiers and best-of-k (matched calls). Baseline: offline parser plan from the same brief.
- **Units, sample size and power or precision**: 24 briefs x 2 providers (Claude pinned; Qwen local if approved) x 3 replicates; unit = brief. McNemar on brief-level all-constraints-met: with discordance 30% and true effect 20 points, n=24 x 3 gives about 0.7 power; precision stated as Wilson intervals; this is reported as a pilot-scale confirmatory test.
- **Primary metric**: Brief-level stacked-constraint satisfaction (all R6-007 fields pass), A vs C.
- **Secondary metrics**: A vs B; malformed/refusal rate per arm; plan-vs-brief field agreement vs offline parser; cost per satisfied brief.
- **Analysis plan**: Exact McNemar A vs C (primary), Holm for secondaries; Wilson intervals per arm.
- **Stopping rule**: Fixed n, or the owner cap reached: partial results reported with n achieved.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Mock arm (R6-032, 0 USD) first; paid arm only under a new owner cap, which is a stopping condition; recorded consent; pinned model id (R6-044); no silent provider fallback or switch; no automatic resend of uncertain requests; partial runs are reported, never silently re-run.
- **Cost class**: capped
- **Falsifier**: A does not beat C (p >= 0.05 or C higher).
- **Back to the paper if supported**: C01 may say the plan layer adds adherence beyond checking, for these providers.
- **Back to the paper if null**: C01 states plan vs checked direct generation is not distinguished at this n.
- **Back to the paper if contrary**: C beats A: C01 revised to credit checking, not the plan.

## E19

**RQ04 roles vs single agent (capped)**

- **Research question**: At matched token budget, do specialised roles produce higher plan adherence than one agent with the same tools?
- **Claims and reasons**: C04-R1, C04-R3
- **Features**: R6-039, R6-034
- **Design (arms, baselines, ablations)**: Arms: role team vs single agent (R6-034); same partition, tools, budget.
- **Units, sample size and power or precision**: 24 briefs x 1 provider x 2 replicates; paired by brief; power about 0.6 for 20-point difference (pilot scale, stated).
- **Primary metric**: Brief-level adherence pass (R6-007), roles vs single.
- **Secondary metrics**: Cost; critic flags; role-plan adherence per track.
- **Analysis plan**: Exact McNemar; Holm for secondaries.
- **Stopping rule**: Fixed n or cap reached.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Mock arm (R6-032, 0 USD) first; paid arm only under a new owner cap, which is a stopping condition; recorded consent; pinned model id (R6-044); no silent provider fallback or switch; no automatic resend of uncertain requests; partial runs are reported, never silently re-run.
- **Cost class**: capped
- **Falsifier**: Roles not better (p >= 0.05).
- **Back to the paper if supported**: C04 may say roles add adherence at matched budget.
- **Back to the paper if null**: C04 says no difference detected at this n.
- **Back to the paper if contrary**: Single agent better: C04 revised.

## E20

**RQ05 seeded-fault diagnosis (capped)**

- **Research question**: Do tool calls or precomputed facts improve an LLM's localisation of seeded musical faults over no tools?
- **Claims and reasons**: C05-R1, C05-R4
- **Features**: R6-040, R6-036
- **Design (arms, baselines, ablations)**: Arms: no tools; precomputed facts; tool calls. Labelled seeded faults (R6-036).
- **Units, sample size and power or precision**: 60 faulted songs x 3 arms; paired by song; precision Wilson half-width about 0.12.
- **Primary metric**: Correct localisation rate, tool calls vs no tools.
- **Secondary metrics**: Facts vs no tools; classification accuracy; tool-trace failure classes.
- **Analysis plan**: Cochran Q then exact McNemar pairs with Holm.
- **Stopping rule**: Fixed n or cap reached.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Mock arm (R6-032, 0 USD) first; paid arm only under a new owner cap, which is a stopping condition; recorded consent; pinned model id (R6-044); no silent provider fallback or switch; no automatic resend of uncertain requests; partial runs are reported, never silently re-run.
- **Cost class**: capped
- **Falsifier**: Tool calls not better than no tools.
- **Back to the paper if supported**: C05 may say tools improve diagnosis.
- **Back to the paper if null**: C05 says not shown.
- **Back to the paper if contrary**: No tools better: reported.

## E21

**Repair vs resample vs self-critique (capped)**

- **Research question**: When a constraint fails, does located repair restore it more often than resampling or self-critique at matched budget, and how does it change with rounds?
- **Claims and reasons**: C06-R1, C06-R3, C02-R4
- **Features**: R6-041, R6-037
- **Design (arms, baselines, ablations)**: Arms: located repair; resample; self-critique; rounds 1..4 recorded.
- **Units, sample size and power or precision**: 48 failed-constraint cases x 3 arms; paired by case.
- **Primary metric**: Constraint restored without breaking others (R6-017 re-check) by round 2, repair vs resample.
- **Secondary metrics**: Per-round curves; self-critique vs repair; cost.
- **Analysis plan**: Exact McNemar; Holm across secondaries; curves descriptive.
- **Stopping rule**: Fixed n or cap reached.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Mock arm (R6-032, 0 USD) first; paid arm only under a new owner cap, which is a stopping condition; recorded consent; pinned model id (R6-044); no silent provider fallback or switch; no automatic resend of uncertain requests; partial runs are reported, never silently re-run.
- **Cost class**: capped
- **Falsifier**: Repair not better than resample.
- **Back to the paper if supported**: C06 may cite located repair benefit.
- **Back to the paper if null**: C06 says not shown.
- **Back to the paper if contrary**: Resample better: C06 revised.

## E22

**Local Qwen configuration spread**

- **Research question**: How much do adherence and refusal rates vary across prompt wordings and repeated runs for one local configuration?
- **Claims and reasons**: C11-R1
- **Features**: R6-042
- **Design (arms, baselines, ablations)**: One local Qwen configuration; 3 prompt wordings; 5 repeats; recorded runtime and quantisation.
- **Units, sample size and power or precision**: 24 briefs x 3 wordings x 5 repeats; descriptive spread.
- **Primary metric**: Range (max minus min) of brief-level adherence pass rate across wordings.
- **Secondary metrics**: Refusal rate spread; latency distribution.
- **Analysis plan**: Descriptive with bootstrap CI over briefs.
- **Stopping rule**: Fixed n or owner stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Local model only with owner LM Studio approval per run; loopback only; no remote fallback.
- **Cost class**: local-model
- **Falsifier**: Spread > 0.2 (single-wording results not representative).
- **Back to the paper if supported**: C11 may report measured spread.
- **Back to the paper if null**: Spread small: single-wording comparisons allowed with caveat.
- **Back to the paper if contrary**: Large spread: paper requires multiple wordings.

## Back to the paper (summary)

| Entry | Claims/reasons | Support | Null | Contrary |
|---|---|---|---|---|
| E01 | C20-R1, C03-R4, C20-R3 | C20 may say identity holds across the two recorded toolchains and machines (not across all compilers). | Not applicable for a census; an incomplete census is reported as incomplete and C20 keeps the one-build wording. | C20-R1 narrows to one build; mismatching engines are named in the paper. |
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
| E12 | C18-R1, C18-R2, C18-R3, C18-R4 | C18 may cite offline album coherence effects. | Album layer described as declared constraints without a measured effect. | Independent tracks link more: reported. |
| E13 | C12-R1, C12-R3, C11-R4, C01-R2 | C01/C12 may cite observed rates as observational. | Too few records: reported as such. | Rates contradict paper text: text corrected. |
| E14 | C12-R3, C11-R4 | C12 may cite the fault grid as passed. | n/a. | Deviation found: C12 corrected; bug filed. |
| E15 | C10-R1, C10-R3, C10-R4 | C10 may cite measured offline behaviour (process scope, plus OS capture if run). | n/a. | Egress found: C10 corrected; bug filed. |
| E16 | C20-R4, C03-R4 | C20 may say recorded LLM plans are re-executable offline. | n/a. | Mismatch: C20 narrowed. |
| E17 | C02-R3, C17-R3 | C02/C17 may cite a seam improvement as diagnostic. | Seams described as unmeasured benefit. | Worse seams: reported; mode stays off. |
| E18 | C01-R1, C03-R1, C01-R2, C01-R3 | C01 may say the plan layer adds adherence beyond checking, for these providers. | C01 states plan vs checked direct generation is not distinguished at this n. | C beats A: C01 revised to credit checking, not the plan. |
| E19 | C04-R1, C04-R3 | C04 may say roles add adherence at matched budget. | C04 says no difference detected at this n. | Single agent better: C04 revised. |
| E20 | C05-R1, C05-R4 | C05 may say tools improve diagnosis. | C05 says not shown. | No tools better: reported. |
| E21 | C06-R1, C06-R3, C02-R4 | C06 may cite located repair benefit. | C06 says not shown. | Resample better: C06 revised. |
| E22 | C11-R1 | C11 may report measured spread. | Spread small: single-wording comparisons allowed with caveat. | Large spread: paper requires multiple wordings. |
