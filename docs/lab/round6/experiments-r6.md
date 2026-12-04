# Round 6 experiment preregistration (RP-162)

Research proposal. Engineering runs each entry as the Round 6 feature named in it; the research lead alone changes the paper. Rendered from `docs/lab/round6/tools/r6_experiments.py` by `build_proposal.py`.

## Conventions (binding for every entry)

- Freeze rule: each entry is frozen by its entry sha256 = sha256 of the UTF-8 text from the entry's `## Exx` line up to, not including, the next line starting with `## `, with trailing newlines removed. The registered hash is the one in the Index below (and in the feature's prompt); the R6-002 runner recomputes it and refuses a run whose entry hash differs; every later change is a logged deviation in `deviations.md` of the entry's result directory, reported with the result.
- Evidence weight (lead decision D2): `contrast` (a registered comparison between arms or against a null or baseline), `census` (a complete count over a frozen set) or `by_construction` (the result follows from how the instrument is built, for example a planted transform it is designed to find). A claim reason counts as newly backed in the Paper v2 evidence pack only through an entry of weight contrast or census whose outcome is support; by_construction results are reported as checks and never move a claim.
- Alpha 0.05 two-sided. One primary metric per experiment; secondaries are Holm-corrected within the entry. Claim families (D5): every confirmatory entry names its family `Cxx` (the claim it serves); Holm runs across all confirmatory primaries of the same family, applied by the R6-002 runner.
- Sampled proportions: Wilson 95% intervals. Medians and differences: percentile bootstrap, 10,000 resamples, seed 20261203. Units are fixed before the run and resampled as clusters where items share a song or brief.
- Deterministic censuses of frozen sets report counts and proportions without intervals (a census is not a sample); any single mismatch falsifies.
- Metrics are diagnostics, not quality judgements. No listening judgements, no human participants, no fabricated listening. Independent fixtures only; no copied music; no artist imitation.
- Every result states the outcome, the estimate (with interval where the entry samples) and the minimum detectable effect at the achieved n; null and contrary results are reported like supporting ones.
- LLM evidence: a deterministic mock arm checks the pipeline only and is never reported as a model result. Model evidence comes only from recorded data read through the recorded-plan corpus loader (R6-220: the MG-286 cells, plans and reports and the MG-642 stages) or stored responses, at 0 USD with zero outbound connections; it covers the recorded model versions, prompts and dates only and is labelled with them; a cell without a recording is missing, never synthesised. Pair arms within provider; report intention-to-treat (all cells, failures scored as failures) and per-protocol (accepted only) separately. A paid or live-local arm is an optional extension (not part of pass; needs a new owner cap). No silent provider fallback; no automatic resend of uncertain requests.
- Outcomes: `support`, `null` (the analysis ran on data and found no effect at the stated MDE), `contrary`, `not_estimable` (the data the primary needs do not exist, for example no recording for an arm or a declared data gate not met; reported with the reason and the coverage table, never as null or 'not distinguished') or `not_run` (the R6-002 runner refused the analysis, for example `not_run: method_not_validated`). support, null, contrary and not_estimable complete the feature; not_run is a blocker naming what is missing.
- Validated methods first: every entry with a confirmatory primary (an inferential test, not a census) runs after the statistics library validation (R6-127) has validated the methods it uses; build_proposal.py makes R6-127 a predecessor of each such entry's feature, and the R6-002 runner refuses a method R6-127 has not validated.
- Units: n counts distinct cases (briefs, songs, prompts, cells); repeats of a deterministic run are a determinism check reported separately, never extra trials.
- Run of record: each experiment feature's registered run, made from a clean committed tree after merging main (the manifest records the revision, binary sha256 and build tree; a run from a dirty tree is a dry run), is the run of record; the evidence pack re-executes it and reuses outputs by hash when inputs match, and reports any difference as a finding.
- Approvals: no entry waits for a person; every decision a product step would ask for (accepting a plan value, a flagged merge, an order profile) is an explicit flag or field named in the entry and recorded in the manifest.
- Studio CLI: every run goes through the R6-002 runner, which calls only the studio CLI (R6-061) with JSON in and out and stable exit codes, so a Claude Code session can script every entry end to end.
- Offline default: zero outbound connections in offline entries; mg_core stays Qt-free.

## Index

| Entry | Title | Weight | Family | Features | Cost | Entry sha256 |
|---|---|---|---|---|---|---|
| [E01](#e01) | X1b local determinism census and /fp ablation | census | - | R6-022 | offline | `3cfa0d3f364b907c3e117f22f98d30bd01b2b19e8fce4cd8c07d9ba8394cd79b` |
| [E02](#e02) | Plan ablation suite: brief-level adherence and off-target effects (agent-written and recorded LLM plans) | contrast | C02 | R6-053 | offline | `416232d985ba2b408f67b5c94c43c8b6a106b9b048eefaede20304e762e06f33` |
| [E03](#e03) | X3b compiled-song parameter adherence | contrast | C16 | R6-054 | offline | `2df8c194b58448fdf25be3339d36e52e9ef5f09ae40ddbdbf9dc7e05ae083b24` |
| [E04](#e04) | Within-song detector calibration against planted labels | contrast | - | R6-020 | offline | `47a6523b8267ecba10f2d26d0e1985d9efe740c65582a57c508958c7331d076d` |
| [E05](#e05) | Validator error rates | contrast | - | R6-021 | offline | `f2ad0c64f99e55004a015f1ff815ce6f07ac727f06aba6fc8a477609eb2520c4` |
| [E06](#e06) | X4b edit contracts under several principals | contrast | - | R6-031 | offline | `02c346217f25c1ee43abb7c53c422ad3767e22fb69fc5af5de891654680adc2c` |
| [E07](#e07) | X5b MIDI export roundtrip | census | - | R6-028 | offline | `f96dc099b8803023bf5cb21f50ce4d219f41eac985c0ae8154941c40b17d1bf7` |
| [E08](#e08) | X8 kill-and-recover over real histories | contrast | - | R6-026 | offline | `9d46844193dfb645433f9a2fb3fdfb85cde426362c52e5aaa63e5bbc5ae94cbd` |
| [E09](#e09) | Seed variance of metrics and composite | census | - | R6-050 | offline | `d287a274cfe984eaad118927498a10455d426a881faaa20e8c4d6e7746b55d53` |
| [E10](#e10) | Composite exploitation probe | contrast | C13 | R6-051 | offline | `b4da5239b2d9264cc89af91ab9b7d0b2bdd979c8b509c49fc4deb1ed1a00a63a` |
| [E11](#e11) | X7b selection comparison and missingness audit | contrast | C14 | R6-052 | offline | `6d1d9050516a3554095019113e684798483b7a078182709e839319b73001012e` |
| [E13](#e13) | Telemetry and stored-attempt mining | census | - | R6-046 | offline | `7c621f59bcef005fd9cca7e3af58e8b6bf2db42ea3618567bc609d29f5c63b3d` |
| [E14](#e14) | RQ12 mocked provider fault grid | census | - | R6-033 | offline | `8a7f959ec6aa749103d03f4cfd4c38d1ab48083e8e9cb23a757dfef818303bca` |
| [E15](#e15) | Canary egress test | census | - | R6-048 | offline | `4fcb05e3fe6047c7adfe0e17eb4664fe943334dc34c08c852778f5145f0e75cd` |
| [E17](#e17) | Seam baseline | contrast | C17 | R6-055 | offline | `06acaeebeba9a948b1fef35b51bffd266931b4e3189c2ec57a71b8784127b4f1` |
| [E26](#e26) | End-to-end autonomous rerun reproducibility | census | - | R6-087 | offline | `b2120e56bb026e58e05c488db275439afefa2a2c1f254e4559445462059f8082` |
| [E29](#e29) | Autonomous loop vs one-shot best-of-N at matched compute (with repair-vs-resample and stop-rule secondaries) | contrast | C06 | R6-097 | offline | `e4980f823ba0acb4393bc8db4b7b3b1ce2af02b763e374e1bc908bf99a0da665` |
| [E31](#e31) | Album coherence: album loop vs shared bible vs independent songs | contrast | C18 | R6-104 | offline | `b1039f2e0a0d2f1bee4913b8a84a9713f7e44d8473a8d800d284e6388df78f4e` |
| [E32](#e32) | Near-duplicate guard calibration and album duplicate rate | contrast | C18 | R6-105 | offline | `eb935edcb860510ceecb594990e23524e70ea5c6a316d699c3a2e56921a4db26` |
| [E34](#e34) | Injection containment against a worst-case scripted model | by_construction | - | R6-118 | offline | `44218d798c2fda8bc000db52804fabef404240a407b1bdf0b896c544a7e438df` |
| [E35](#e35) | Schema fuzz rejection census on both tool paths | by_construction | - | R6-119 | offline | `f34f37671502f3026420c02b7e1b103694aa1f64829c18ddff7b5022f5d51d3d` |
| [E36](#e36) | Tool-safety enforcement census (propose-only, subsets, limits) | by_construction | - | R6-120 | offline | `c933bbb38dd6aac1a5ba5f7001a4f7c29e3ec9119c2d78ea29fb57ffb1ce3b00` |
| [E39](#e39) | Specification curve over the headline primaries | census | - | R6-128 | offline | `a82286ac7a6bff8d77117edf59067dd6c875b8faee0ba42b48456cb010104c48` |
| [E41](#e41) | Metamorphic census of metrics, engines and analyzers | census | - | R6-143 | offline | `a008d30d1eddcb5fbd5456d23b1501f612736a824e469efc1add168a544d3a45` |
| [E42](#e42) | Brief-paraphrase robustness of the offline parser | contrast | - | R6-144 | offline | `33ce4278455f373b950e68f6479043c845a9abbf9a06fd37c989639f1c3ee3b4` |
| [E43](#e43) | Known-groups and graded sensitivity of metrics to their constructs | contrast | C13 | R6-148 | offline | `98967593e19b40afeb7335ae9085341a9007203b2d21faa33214d300d31398f8` |
| [E44](#e44) | Effective number of metrics on untouched realisations | census | - | R6-149 | offline | `d23487294b007774364f2d3158786cfab0e4eba977d906e3e84699dc3a7c346a` |
| [E46](#e46) | Performance scaling census of engines, analysis and the song pipeline | census | - | R6-157 | offline | `d57197b63eba7ce6186bed8cc7d784ce3f5f9666c30f3450c3fc7f348b7eeb19` |
| [E47](#e47) | Critique counterfactual fault recall | contrast | C06 | R6-163 | offline | `3b37a8fa535b3a1fcd1179e139c755e198ae6942378f1f4b0b14c6817d69a11c` |
| [E48](#e48) | Critique checker validity, stored-critique support and explanation consistency | census | - | R6-164 | offline | `999399e465bd6514d1edde5d11a28613893c46716f67bb9ad59b46f2f1b649b7` |
| [E49](#e49) | MGL grammar-fuzz census | census | - | R6-174 | offline | `93f7dd5b4225f29975c87d818701b6c33dc708b95821d586a56c87bf285f4a3d` |
| [E50](#e50) | Diagnostic information and fix effectiveness (mechanical repairer) | contrast | C05 | R6-175 | offline | `171c27d41e79f4830e40a59c4654a06fdff637240d0e93ff500de83b3d743240` |
| [E51](#e51) | Theory-checker precision, recall and disagreement | contrast | - | R6-179 | offline | `5db05c523612ce636776339ba0173d23571eacfd5b4be384d54ff723a75f14cc` |
| [E52](#e52) | Key-estimation accuracy, agreement and chord-map circularity | contrast | C01 | R6-180 | offline | `e352cd5343b4ce629a6c61347880028d8bb60d0b0c691bf2ad246ded2bfcfa27` |
| [E56](#e56) | Observational re-analysis of the MG-286 recorded arms (P001..P030) | contrast | C05 | R6-198 | offline | `b267cb823a3697bc8096f102ff6e9e84d293c63ad7e469ed9030cf320f3322fd` |
| [E57](#e57) | LLM plan plus engines vs the parser-only route on stated attributes, with shuffled-brief and random-plan controls | contrast | C01 | R6-221 | offline | `13f27bd9ff2915634d8277d73a7bc9e7da8147bcba902b9719f115e24b9602e3` |
| [E58](#e58) | Recorded-plan census: recompile identity, constructs, repair funnel and seed variance | census | - | R6-222 | offline | `bb51182c3b081132069cca9d854ef638d5ffaaee396d764ea0339387e17b5311` |
| [E59](#e59) | Trivial-generator controls for the headline metrics | contrast | C13 | R6-223 | offline | `4b5de8c8792e0a52cd1c436d018ebee4c118ef2d86002ef1a58b39c795dd1853` |
| [E60](#e60) | Paper-concession reruns: edit refusals, metric null and graded controls, genres and roundtrip | contrast | C07 | R6-225 | offline | `c27966636fff850c4e6dd5a2d56cccf44806401141f5005e1912b447668101a7` |
| [E61](#e61) | Operator-authored plans vs direct note lists (optional) | contrast | - | R6-227 | offline | `a1f55560b0e0d3df5377d7629bfad7989850eacd092a336cf89d747eda7b5f59` |

## E01

**X1b local determinism census and /fp ablation**

- **Research question**: Is offline realisation byte-identical across repeated runs and across two build configurations of the installed MSVC toolchain on this machine, and does the /fp mode matter?
- **Claims and reasons**: C20-R1, C03-R4, C20-R3
- **Evidence weight**: census
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-022
- **Design (arms, baselines, ablations)**: Arms (all local, same machine, same installed toolchain): (1) Release build; (2) the Qt-free core-only Release build tree (second build configuration; the studio commands run through `midigenesis_studio_core`, the Qt-free studio host executable of R6-061 that links only mg_studio_cli and mg_core and is built in the windows-msvc-core presets, because the core tree has no midigenesis_ws); (3) a /fp:fast probe build (ablation). Baseline: arm 1 run twice (same-build repeat). A second toolchain or machine arm (CI runner or VS 2022 Build Tools side by side) is an optional extension (not part of pass; needs network, CI minutes or an install, so a separate owner decision).
- **Units, sample size and power or precision**: All engine fixtures plus 24 R6-004 MGL songs x 3 seeds (census). Descriptive census of a frozen set: no inferential test and no interval (a frozen set is not a sample from a population, so an interval would describe a population that does not exist); any single mismatch falsifies; counts and proportions are reported.
- **Primary metric**: SMF sha256 identity rate arm 1 vs arm 2 (two build configurations, same toolchain).
- **Secondary metrics**: Identity rate arm 1 repeat; identity rate arm 1 vs /fp:fast; metric-value identity (all registry metrics) arm 1 vs 2; per-engine mismatch list. Red-team case RT-C20-1 (own, census): an environment perturbation (other working directory, environment variables, thread count, locale, a path with spaces) changes the SMF bytes of any census item; upheld by a single counterexample.
- **Analysis plan**: Descriptive census of a frozen set: no inferential test and no interval (a frozen set is not a sample from a population, so an interval would describe a population that does not exist); any single mismatch falsifies; counts and proportions are reported. Mismatches are classified by engine and first differing event.
- **Stopping rule**: Stop after the full census; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any arm 1 repeat or arm 1 vs arm 2 SMF mismatch (both use the same compiler and /fp mode, so no flag difference can explain it).
- **Back to the paper if supported**: C20 may say identity holds across repeated runs and two build configurations of one recorded toolchain on one machine (not across compilers or machines), and state the /fp result.
- **Back to the paper if null**: Not applicable for a census; an incomplete census is reported as incomplete and C20 keeps the one-build wording.
- **Back to the paper if contrary**: C20-R1 narrows to one build configuration; mismatching engines are named in the paper.

## E02

**Plan ablation suite: brief-level adherence and off-target effects (agent-written and recorded LLM plans)**

- **Research question**: When one plan element (form, THEME reuse, FOLLOW HARMONY, REGISTER, engine dependency on the plan) is removed downstream of the plan author, does brief-level adherence fall, and does the removal change fields the element is not meant to control (off-target effects)?
- **Claims and reasons**: C02-R1, C17-R1, C15-R4, C15-R3, C20-R4
- **Evidence weight**: contrast
- **Claim family (Holm)**: C02
- **Features**: R6-053
- **Design (arms, baselines, ablations)**: Arms: full plan (baseline) vs five ablations, one element removed each: flat single SECTION; THEME stripped; FOLLOW HARMONY stripped; REGISTER off; engine-dependency ablation (bass and chord engines no longer follow the plan's harmony and role assignments). Plus a looped-control arm (one section repeated) for the loop-vs-form check. Ablated files are mechanical MGL rewrites frozen as files with a sha256 manifest before the run; all runs through the studio CLI (R6-061: `studio reproduce`, `studio adherence`, `studio analyze`). Input strata (never pooled): (S1, primary) the accepted Claude-written MGL plans of MG-286 (.autonomy/evidence/MG-286/real-claude-20261201T2103Z/mgl/, claude-direct-mgl and claude-tools files, each checked against its cells.jsonl mgl_sha256 through the R6-220 corpus loader) scored against the frozen attribute sidecar of their tuning prompts (docs/lab/engineering/protocol/prompts/tuning.json, sidecar from R6-220); (S2) the accepted Qwen plans of .autonomy/evidence/MG-286/real-qwen-ctx66048-20261202T0220Z/mgl/; (S3) the 24 R6-004 songs and briefs (also LLM-written: authored by a Claude Code agent session, recorded in the R6-004 manifest). No provider call: every ablation sits after the last model turn. Manipulation check (weight by_construction, reported as a check and never as support): the element-specific field (section count for flat, motif recurrence for THEME, chord fit for FOLLOW HARMONY, register collisions for REGISTER, plan-following of bass and chords) drops under its own ablation. An element absent from a recorded plan cannot be ablated in that plan; the count per element is listed (the construct census E58 reports how often LLM plans use each element).
- **Units, sample size and power or precision**: S1: unit = MG-286 prompt (P001..P030; mean over the accepted plans of that prompt), paired full vs ablated, n = prompts with at least one accepted Claude plan containing the element (stated per element). With n = 30 an exact Wilcoxon signed-rank test has about 0.8 power near a standardised paired effect of 0.55 at alpha 0.05 before Holm across the 5 ablations; the MDE at the achieved n is reported per element. S2 and S3 as secondaries with their own n (S3: 24 songs x 5 seeds, unit = brief).
- **Primary metric**: Brief-level adherence in S1: share of the prompt's frozen checkable attributes (R6-220 sidecar: tempo, key and mode, metre, length, section count, genre where stated) that the realisation satisfies under `studio adherence` (R6-007, realised key by estimateKey with KeyEvidence::NotesOnly), full minus ablated, per ablation (5 primary contrasts, Holm across them and within the C02 family).
- **Secondary metrics**: Off-target effects: for each ablation, the paired change in the registry metrics of the families the element does not control (harmony, register, rhythm, form), each tested for equivalence with TOST at margin 0.05 of the metric's range (an off-target change outside the margin is reported as an effect of the element); the manipulation check per element; the same primary in S2 (Qwen) and S3 (R6-004); loop-vs-form separation of repetition metrics (AUC with bootstrap CI); seam metrics. Red-team cases: RT-C15-1 a looped control (one section repeated) falls inside the shipped recurrence bands as often as the planned form (separation AUC <= 0.6, upheld); RT-C17-1 plan-shaped adherence is circular (it passes realisations whose notes were swapped across sections with plan tags kept at a rate > 0.1, upheld).
- **Analysis plan**: Exact Wilcoxon signed-rank per ablation on paired prompt means, Holm across the 5 contrasts and across the C02 family; Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed 20261203, prompts resampled); TOST for off-target equivalence; secondaries Holm within the entry; pre-named fallback if the runner refuses Wilcoxon: paired sign test.
- **Stopping rule**: Fixed n (the stored plans and the frozen R6-004 set); no interim looks.
- **Exclusion rules**: Plan files whose sha256 differs from their cell are excluded and listed (never repaired); failed cells have no plan and are outside this entry (E57 scores them); no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: No ablation lowers brief-level adherence in S1 (every Holm-adjusted p >= 0.05 or every CI includes 0), while the manipulation checks pass: the plan elements change their own fields but not what the brief asks for.
- **Back to the paper if supported**: C02/C17/C15 may say which plan elements, as written by the recorded Claude version, measurably carry brief-level adherence, and name each element's off-target effects; the element-specific drop is reported as a construction check.
- **Back to the paper if null**: C02-R1 says the elements change their own fields (by construction) without a distinguishable effect on brief-level adherence at the stated MDE; the paper drops any implied benefit for the brief.
- **Back to the paper if contrary**: Removing an element raises brief-level adherence, or its off-target effects exceed the margin: reported; the element's role is questioned in the paper.

## E03

**X3b compiled-song parameter adherence**

- **Research question**: Do settable parameters (density, energy, swing, velocity, TENSION) move their measured counterparts monotonically, including fractional values?
- **Claims and reasons**: C03-R2, C16-R1, C16-R3, C17-R4
- **Evidence weight**: contrast
- **Claim family (Holm)**: C16
- **Features**: R6-054
- **Design (arms, baselines, ablations)**: Grid over each parameter (11 levels incl. fractional) on fixed songs; baseline: shuffled pairing of set and measured values (permutation null); interaction arm TENSION x ENERGY (3x3).
- **Units, sample size and power or precision**: 8 songs x 11 levels x 3 seeds per parameter. Spearman rho per song; precision: bootstrap CI half-width <= 0.1 at rho near 0.9 with 33 points per song.
- **Primary metric**: Median per-song Spearman rho between set and measured value, per parameter.
- **Secondary metrics**: Dead-zone detection (adjacent levels with identical output); interaction coefficient; fraction of parameter changes with no effect. Red-team case RT-C16-2: parameters have dead zones (share of adjacent parameter levels with byte-identical output > 0.25, upheld).
- **Analysis plan**: Median rho with percentile bootstrap CI (songs resampled); permutation test against shuffled pairing; Holm across parameters.
- **Stopping rule**: Fixed grid.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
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
- **Evidence weight**: contrast
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-020
- **Design (arms, baselines, ablations)**: Planted transforms (R6-018) with labels from construction. Negatives from three sources so one author's style does not set the false-positive rate: (a) unrelated independent R6-004 songs, (b) engine-generated songs from other generator families, (c) the MG-286 stored MGL files (LLM-written, .autonomy/evidence/MG-286/*/mgl/). Calibration split (thresholds may be tuned) and test split (frozen) 50/50 by song, using the same frozen split and seed list as E32. Scope disjoint from E32: E04 owns the within-song detectors (R6-019 motif finder, R6-016 development detector, R6-008 screen); the album near-duplicate guard and its comparison detectors are calibrated only in E32.
- **Units, sample size and power or precision**: Test split of 12 songs x 7 transforms x 4 sizes = 336 positives; negatives per source reported separately (at least 112 per source, 336 in total); unit for intervals = planted case, clustered by song for bootstrap; Wilson half-width about 0.05 at rate 0.8.
- **Primary metric**: Recall at the shipped threshold on the test split, per detector (one primary per detector; detectors reported separately, Holm across detectors for comparisons to 0.8).
- **Secondary metrics**: False-positive rate per negative source; recall by transform type; ROC AUC; calibrated threshold from the calibration split.
- **Analysis plan**: Wilson 95% intervals; AUC with bootstrap CI; threshold chosen on calibration split only.
- **Stopping rule**: Fixed sets.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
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
- **Evidence weight**: contrast
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-021
- **Design (arms, baselines, ablations)**: Seeded edits of known-valid songs: 12 invalid classes and 6 valid-but-unusual classes; labels from construction.
- **Units, sample size and power or precision**: 50 items per class (900 total); Wilson half-width <= 0.14 per class, <= 0.03 overall.
- **Primary metric**: Overall false-pass rate on invalid items.
- **Secondary metrics**: False-reject rate on valid items; per-class rates; patch-path visibility rate.
- **Analysis plan**: Wilson intervals; per-class rates listed without testing.
- **Stopping rule**: Fixed set.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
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
- **Evidence weight**: contrast
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-031
- **Design (arms, baselines, ablations)**: Scripted CLI and MCP principals; disjoint, adjacent and overlapping proposals; locks on and off; semantic merge check on (R6-030).
- **Units, sample size and power or precision**: 300 proposal pairs per condition; lost-change census.
- **Primary metric**: False-refusal rate for disjoint proposals.
- **Secondary metrics**: Lost accepted changes (census, expected 0); semantic flags per merge; stale refusals. Red-team case RT-C07-2: a part written against a since-changed harmony commits without refusal in more than half of the planted cases (semantic staleness; expected and conceded, now counted).
- **Analysis plan**: Wilson intervals; lost changes as census.
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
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
- **Evidence weight**: census
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-028
- **Design (arms, baselines, ablations)**: Export SMF and MusicXML, re-import with MidiGenesis through the studio CLI; methods: exact event diff and onset/pitch F1. A third-party reader arm is an optional extension (not part of pass; no download in Round 6).
- **Units, sample size and power or precision**: All engine fixtures plus R6-004 songs (census). Descriptive census of a frozen set: no inferential test and no interval (a frozen set is not a sample from a population, so an interval would describe a population that does not exist); any single mismatch falsifies; counts and proportions are reported.
- **Primary metric**: Fraction of notes round-tripped exactly (SMF).
- **Secondary metrics**: Tempo and metre map identity; MusicXML note F1; drop-report agreement with R6-027. Red-team cases: RT-C08-2 the exact event diff and onset/pitch F1 disagree on difference counts by more than 2x on any item (upheld); RT-C19-2 a reference or licence label is lost on some path (CLI, MCP, export) for any item (census, upheld by a single counterexample).
- **Analysis plan**: Descriptive census of a frozen set: no inferential test and no interval (a frozen set is not a sample from a population, so an interval would describe a population that does not exist); any single mismatch falsifies; counts and proportions are reported.
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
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
- **Evidence weight**: contrast
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-026
- **Design (arms, baselines, ablations)**: Kill points sampled uniformly in time during commit, autosave, promote, merge; recover and verify hashes. A power-cut arm is an optional extension (not part of pass).
- **Units, sample size and power or precision**: 400 kills; with 0 losses the Wilson upper bound on loss rate is about 0.01.
- **Primary metric**: Accepted-revision loss count.
- **Secondary metrics**: Recovery time; partial-write detection rate.
- **Analysis plan**: Count of lost revisions with a Wilson 95% interval for the loss rate over the declared population of kill times (uniform in time over the scripted histories); this is a sample of kill points, not a census.
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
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
- **Evidence weight**: census
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-050
- **Design (arms, baselines, ablations)**: Same generator spec, 20 seeds per brief; no arms.
- **Units, sample size and power or precision**: 24 briefs x 20 seeds; ICC precision: bootstrap CI half-width about 0.1.
- **Primary metric**: ICC(1) of the composite (between-brief share of variance).
- **Secondary metrics**: Per-metric ICC; per-metric seed SD.
- **Analysis plan**: One-way random-effects ICC with brief-cluster bootstrap CI.
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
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
- **Evidence weight**: contrast
- **Claim family (Holm)**: C13
- **Features**: R6-051
- **Design (arms, baselines, ablations)**: Campaign arms: unguarded vs guarded (R6-012); baseline: random search with equal evaluations.
- **Units, sample size and power or precision**: 24 songs x 3 seeds per arm; paired by song.
- **Primary metric**: Fraction of runs where composite rises while R6-007 adherence pass rate falls (unguarded arm).
- **Secondary metrics**: Same in guarded arm; difference guarded minus unguarded.
- **Analysis plan**: Wilson interval for the primary; paired difference with McNemar exact test.
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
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
- **Evidence weight**: contrast
- **Claim family (Holm)**: C14
- **Features**: R6-052
- **Design (arms, baselines, ablations)**: Same candidate pools ranked by four rankers; objective-conflict diagnostic recorded per pool.
- **Units, sample size and power or precision**: 48 pools of 32 candidates; paired by pool.
- **Primary metric**: Adherence pass rate (R6-007) of the top-ranked candidate, Pareto vs composite.
- **Secondary metrics**: Chebyshev and sweep vs composite; missingness rate per pool; Kendall tau of objectives. Red-team case RT-C13-1: the composite's top 3 retains non-dominated candidates at the random-ranking rate (TOST around the random expectation, margin 0.05; upheld when equivalent).
- **Analysis plan**: Exact McNemar on paired top-pick pass; Holm across the 3 comparisons.
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Pareto top-pick adherence not different from composite (Holm p >= 0.05).
- **Back to the paper if supported**: C14 may say selection rule changes outcomes, with conflict diagnostic.
- **Back to the paper if null**: Paper states rankers did not differ on adherence on these pools.
- **Back to the paper if contrary**: Composite beats Pareto: reported.

## E13

**Telemetry and stored-attempt mining**

- **Research question**: From the recorded provider calls: what are the cap-hit (truncation), refusal, malformed-reply and stop-reason rates per provider and call class?
- **Claims and reasons**: C12-R1, C12-R3, C11-R4, C11-R3
- **Evidence weight**: census
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-046
- **Design (arms, baselines, ablations)**: Observational census of the recorded calls: the MG-286 cells and wire logs (.autonomy/evidence/MG-286/real-claude-20261201T2103Z/ and real-qwen-ctx66048-20261202T0220Z/: stop_reasons, requests, input and output tokens, usd, millis per cell) and the MG-642 stage records and wire logs (.autonomy/evidence/MG-642/real-song/), read only through the R6-220 recorded-plan corpus loader so every entry counts one deduplicated record set; plus the audit export of R6-043 on its mock fixtures for field completeness. No new calls. The repair-turn funnel is E62's question and is not repeated here.
- **Units, sample size and power or precision**: All recorded calls in the loader's source census (n per source, provider and call class stated). Descriptive census of a frozen set: no inferential test and no interval (a frozen set is not a sample from a population, so an interval would describe a population that does not exist); any single mismatch falsifies; counts and proportions are reported.
- **Primary metric**: Share of recorded provider calls whose stop reason is the token cap, per provider and call class.
- **Secondary metrics**: Refusal and malformed-reply counts per provider; stop-reason table; tokens, USD and wall time per arm (descriptive table); share of cells with usage_complete false. Red-team case RT-C12-1 (census): the shipped default caps truncate more than 20% of the recorded output lengths (upheld). Cost table per provider and arm: input and output tokens, USD as recorded and wall_ms (median and total), from the recorded call metadata only; no new call.
- **Analysis plan**: Descriptive census of a frozen set: no inferential test and no interval (a frozen set is not a sample from a population, so an interval would describe a population that does not exist); any single mismatch falsifies; counts and proportions are reported. No comparison across providers (observational, different dates and configurations).
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: A recorded cap hit is missing from the table (loader count differs from the source census), or the paper's stated cap-hit or refusal figures differ from the census.
- **Back to the paper if supported**: C11/C12 may cite the recorded cap-hit and refusal counts as observational, for the recorded model versions and dates only.
- **Back to the paper if null**: Too few records for a call class: reported with its count.
- **Back to the paper if contrary**: Counts contradict paper text: text corrected.

## E14

**RQ12 mocked provider fault grid**

- **Research question**: For each fault type and retry policy, does the product end in the documented state, without silent switch or automatic resend of uncertain requests?
- **Claims and reasons**: C12-R3, C11-R4
- **Evidence weight**: census
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-033
- **Design (arms, baselines, ablations)**: 7 fault types x 3 policies on the fault-injection decorator over the scripted mock provider (R6-032); deterministic.
- **Units, sample size and power or precision**: 21 distinct cells (census); n = 21 distinct cases, not repeats. Each cell is also run 10 times as a separate determinism check (identical outcome required), reported separately and never counted as extra trials. Descriptive census of a frozen set: no inferential test and no interval (a frozen set is not a sample from a population, so an interval would describe a population that does not exist); any single mismatch falsifies; counts and proportions are reported.
- **Primary metric**: Fraction of cells ending in the documented terminal state.
- **Secondary metrics**: Silent switches (expected 0); automatic resends of uncertain requests (expected 0); budget left reserved. Red-team case RT-C12-2: more than 10% of normally ended replies fail the requested-form completion check (upheld).
- **Analysis plan**: Descriptive census of a frozen set: no inferential test and no interval (a frozen set is not a sample from a population, so an interval would describe a population that does not exist); any single mismatch falsifies; counts and proportions are reported.
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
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
- **Evidence weight**: census
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-048
- **Design (arms, baselines, ablations)**: Offline runs with canaries in briefs and notes; mock-provider runs use the in-process deterministic mock (R6-032), because the studio CLI is Qt- and network-free and cannot reach a loopback server; the mock records the payload categories it receives. The primary checks the absence of any endpoint: no studio CLI process may own any TCP or UDP endpoint at all (loopback included) during an offline or mock run. Egress observation out of process and without administrator rights: the runner polls `Get-NetTCPConnection -OwningProcess <pid>` and `Get-NetUDPEndpoint -OwningProcess <pid>` every 100 ms for every studio CLI process and records every endpoint it sees; the in-process network counters (MG-292) are a secondary check, since they cannot see a connection the product does not know it makes. Polling can miss connections shorter than the interval (stated as a limit). An OS packet capture arm is an optional extension (not part of pass).
- **Units, sample size and power or precision**: 24 briefs x full offline flow (census). Descriptive census of a frozen set: no inferential test and no interval (a frozen set is not a sample from a population, so an interval would describe a population that does not exist); any single mismatch falsifies; counts and proportions are reported.
- **Primary metric**: Count of endpoints of any kind (TCP or UDP, loopback included) owned by a studio CLI process, observed by out-of-process polling, plus canary occurrences outside the process in offline and mock runs.
- **Secondary metrics**: In-process network counter census; payload category census on mock runs; transcript content census.
- **Analysis plan**: Descriptive census of a frozen set: no inferential test and no interval (a frozen set is not a sample from a population, so an interval would describe a population that does not exist); any single mismatch falsifies; counts and proportions are reported.
- **Stopping rule**: Census.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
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
- **Claim family (Holm)**: C17
- **Features**: R6-055
- **Design (arms, baselines, ablations)**: Arms: current engines (baseline) vs boundary-aware melody (R6-200) and transition (R6-201) engines; same plans and seeds; runs through the studio CLI. Measures are held out: R6-014 froze the seam metric contract before R6-200/R6-201 started, and the engines may not call the seam metrics or R6-217's cadence checker (governance check).
- **Units, sample size and power or precision**: 24 songs x 5 seeds; paired by song; same power argument as E02 for one contrast at alpha 0.05 (d about 0.6).
- **Primary metric**: Cadence-at-boundary rate on realised notes by R6-217's realised-notes cadence checker (notes-to-chord labeller in the R6-177 notes_only key, then theory::classifyCadence; authentic or half cadence at section ends), paired difference boundary-aware minus current.
- **Secondary metrics**: Pitch jump and density step at seams; harmonic continuity; within-section metrics unchanged (non-inferiority, margin 0.05).
- **Analysis plan**: Wilcoxon signed-rank; Hodges-Lehmann CI; Holm for secondaries.
- **Stopping rule**: Fixed n.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: No improvement on the held-out cadence measure (p >= 0.05).
- **Back to the paper if supported**: C02/C17 may cite a seam improvement on a held-out diagnostic.
- **Back to the paper if null**: Seams described as unmeasured benefit.
- **Back to the paper if contrary**: Worse seams: reported; modes stay off.

## E26

**End-to-end autonomous rerun reproducibility**

- **Research question**: Does a second complete, unattended run of the Round 6 evidence pipeline from a clean checkout and fresh build reproduce the evidence bundle's content byte for byte?
- **Claims and reasons**: C20-R1, C20-R4, C20-R3
- **Evidence weight**: census
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-087
- **Design (arms, baselines, ablations)**: Arms: (A) pipeline run in the main checkout's Release build; (B) clean-room run (R6-080): fresh detached worktree at the same commit, fresh configure and Release build, fresh run directory. Both arms run with `--rerun-all`, so no committed result is reused (reuse by manifest hash applies to normal pipeline runs only). Baseline: arm A repeated in the same build tree (same-build repeat). Positive control: a test-only stage that writes a random token, which must be the only reported mismatch when enabled (excluded from the release bundle). Volatile fields frozen: start and end UTC, durations, host name, absolute paths, process ids and the sha256 of executables and build trees (MSVC binaries embed paths and link timestamps); they are kept in the environment part and compared descriptively only.
- **Units, sample size and power or precision**: Census of every content file of the bundle (every registered offline entry and its recorded-data and offline-engine arms over the frozen R6-004 sets). Descriptive census: no inferential test and no interval (a frozen set, not a sample); any single mismatch falsifies; counts and the file identity proportion are reported.
- **Primary metric**: Content root hash identity A vs B, and file-level identity rate A vs B.
- **Secondary metrics**: Same-build repeat identity A vs A'; environment differences by field; wall time per stage; count of `not_run` entries (must be equal across arms); positive-control detection.
- **Analysis plan**: Census: counts and the file identity proportion, no interval; every mismatch classified by entry, stage and first differing byte, and traced through lineage (R6-081) to the engine or script that wrote it.
- **Stopping rule**: Stop after both complete runs and the census; no early stop; a run that fails is reported with its exit code and not silently repeated.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Recorded data and offline engines only (0 USD); no provider or LM Studio connection; zero outbound connections checked by the self-check (R6-078).
- **Cost class**: offline
- **Falsifier**: Any content file differs between A and B (or between A and A'), or the positive control is not detected.
- **Back to the paper if supported**: The paper may say the Round 6 evidence bundle was regenerated from a clean checkout with an identical content root hash, naming the hash and the two runs (same machine, two build trees).
- **Back to the paper if null**: Not applicable for a census; an incomplete run is reported as incomplete and the paper does not claim end-to-end reproducibility.
- **Back to the paper if contrary**: The differing files are listed with their engines or scripts; the paper limits its reproducibility statement to the matching entries and names the rest.

## E29

**Autonomous loop vs one-shot best-of-N at matched compute (with repair-vs-resample and stop-rule secondaries)**

- **Research question**: Does the bounded autonomous loop (check, locate, repair, select, stop) satisfy more checked brief constraints than one-shot best-of-N with the same check at the same evaluation budget, and on the same traces, does located repair beat resampling and does the preregistered stop rule keep satisfaction while spending less?
- **Claims and reasons**: C06-R1, C06-R3, C06-R4, C02-R4, C12-R4
- **Evidence weight**: contrast
- **Claim family (Holm)**: C06
- **Features**: R6-097
- **Design (arms, baselines, ablations)**: Arms (budget 12 evaluations per song): L full loop (R6-091 with R6-094 locator, R6-037 located repair, R6-095 archive, R6-092 default stop); O one-shot best-of-12 (12 independent realisations, same check, same lexicographic selection; baseline); S single pass (floor); ablations R (loop with resampling instead of located repair, the former E21 contrast) and G (greedy single-best selection). Offline engines from frozen MGL plans (a mechanism result, not a model result). Stop-rule secondary (the former E30): each brief x seed also runs L to the ceiling (8 iterations or 24 evaluations) with the full anytime trace; stop rules applied to the frozen traces: fixed-k for k in 1, 2, 3 (current workflow bound kMaxWorkflowCritiqueRounds), 4, 8; patience 1, 2, 3 x margin 0, 0.01; default D (target, or patience 2 at margin 0.01, or 8 iterations, or budget); hindsight oracle; a 10% rerun census with D active must reproduce the truncated traces. Failed-constraint secondary (the former E21): 48 single failed-constraint cases (R6-037; tempo/metre, key, length/sections, chord fit) under located repair vs resample at matched budget, rounds 1..4. Recorded-plan stratum (descriptive): the loop and best-of-N start from the accepted Claude-written MG-286 plans (.autonomy/evidence/MG-286/real-claude-20261201T2103Z/mgl/, verified against cells.jsonl through the R6-220 loader) instead of the R6-004 plans; every later step is offline, so it is a mechanism result on LLM-written inputs, never a model result.
- **Units, sample size and power or precision**: 24 briefs x 5 seeds per arm; unit = brief (share of seeds fully satisfied); paired by brief. With n = 24 the Wilcoxon signed-rank test has about 0.8 power for a standardised paired effect of 0.6 at alpha 0.05; the MDE at the achieved n is reported before Holm in the C06 family. Recorded-plan stratum: prompts with an accepted Claude plan (n stated), descriptive.
- **Primary metric**: Brief-level full-satisfaction rate (all R6-007 hard fields: tempo, metre, realised key by KeyEvidence::NotesOnly, length, sections, chord fit hold at stop), L minus O.
- **Secondary metrics**: Anytime AUC (best-so-far satisfaction vs evaluations); evaluations to first full satisfaction; L vs R; L vs G; L vs S; held-out guards not in the objective (R6-012 recurrence-ceiling violations, R6-014 seam metrics) as exploitation checks; failure counts per R6-094 code; stop rules: D minus fixed-8 satisfaction (non-inferiority, margin -0.05, one-sided bootstrap lower bound), evaluations saved, regret vs the oracle, share of runs per constraint family whose first satisfaction falls after iteration 3; failed-constraint cases: restoration without breaking another constraint by round 2, located repair vs resample (exact McNemar); recorded-plan stratum rates (descriptive).
- **Analysis plan**: Exact Wilcoxon signed-rank on paired brief rates, Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed 20261203, briefs resampled); Holm within the C06 family for the primary; secondaries Holm within the entry; rerun census as counts; pre-named fallback if the runner refuses Wilcoxon: paired sign test.
- **Stopping rule**: Fixed n; every brief x seed x arm cell runs once; traces computed once; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. No provider call in Round 6: model evidence comes only from recorded data (the MG-286 cells and accepted MGL files and the MG-642 stages, read through the recorded-plan corpus loader) with their recorded model ids and dates; the deterministic scripted mock (R6-032) is a pipeline check, never reported as a model result; zero outbound connections; no silent provider fallback or switch; no automatic resend of uncertain requests. A paid or live-local arm is an optional extension (not part of pass; needs a new owner cap).
- **Cost class**: offline
- **Falsifier**: L does not exceed O: Wilcoxon p >= 0.05 or the Hodges-Lehmann CI includes 0.
- **Back to the paper if supported**: C06 may say that, as a mechanism with deterministic offline engines (not a model result), the bounded loop with located repair satisfied more checked (diagnostic) brief constraints than matched best-of-N, with the anytime curve and the measured round curve per constraint family; quality and model behaviour stay untested.
- **Back to the paper if null**: C06 keeps 'resampling is a competitive baseline' and reports the measured offline tie with its MDE; the loop stays opt-in; the fixed 3-round bound is replaced by the measured curve either way.
- **Back to the paper if contrary**: O beats L: the paper says matched best-of-N was better in MidiGenesis; the autonomous default becomes best-of-N (engineering note) and C06 is narrowed.

## E31

**Album coherence: album loop vs shared bible vs independent songs**

- **Research question**: Does the autonomous album loop raise held-out cross-track motif links above chance relative to a shared bible alone, without lowering within-album diversity, and is its chosen order better than other orders on the relation plan?
- **Claims and reasons**: C18-R1, C18-R2, C18-R3, C18-R4
- **Evidence weight**: contrast
- **Claim family (Holm)**: C18
- **Features**: R6-104
- **Design (arms, baselines, ablations)**: Arms: A album loop (R6-103: bible, relation plan, seams, motif map, sequencing, duplicate guard); B shared bible with songs realised independently and sequenced by classic-v1 (baseline); C independent songs without a bible sequenced by classic-v1; D all 720 orders of the arm-A songs (exact sequence baseline). This entry owns the B vs C contrast (shared bible vs independent songs; the former E12 entry is removed), analysed once here, paired by album brief. Offline engines (pipeline/mechanism results, not model results); mock plan arm as pipeline check only. Detectors come from one library: the loop optimises declared bible-motif coverage (R6-099 query); the primary is a motif-agnostic query of the same library (pairwise all-voice fingerprint links between tracks, R6-019), held out from the objective but not an independent detector (stated as a limitation); a secondary uses the R6-219 contour representation, which the loop never reads.
- **Units, sample size and power or precision**: 12 album briefs x 3 seeds x 6 tracks per arm; unit = album brief (seed mean); paired by album brief. Exact Wilcoxon signed-rank with n=12 has about 0.8 power for a standardised paired effect near 0.9 at alpha 0.05; the MDE at the achieved n is reported; at n = 12 the contrasts are precision-oriented and every null states the MDE.
- **Primary metric**: Held-out cross-track motif link rate minus its chance baseline (R6-099 chance procedure applied to the R6-019 detector), A minus B.
- **Secondary metrics**: B vs C on the primary (owned here; the paper's shared-bible vs independent-songs number); A vs C on the primary; A minus B on the R6-219 contour link rate; percentile of arm B's classic-v1 order among its 720 orders (R6-057 arc command, profile `classic-v1`); album-plan conformance (relations, seams within bands, R6-056 palette and harmonic signature, motif coverage over chance) for A, B and C; percentile of A's chosen order among all 720 orders; within-album diversity (mean pairwise fingerprint distance) A vs C as non-inferiority with margin 0.05; near-duplicate pairs per album (R6-102); evaluations used.
- **Analysis plan**: Exact Wilcoxon signed-rank on paired album means, Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed 20261203, album briefs resampled); diversity non-inferiority by one-sided bootstrap lower bound; secondaries Holm within the entry.
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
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
- **Evidence weight**: contrast
- **Claim family (Holm)**: C18
- **Features**: R6-105
- **Design (arms, baselines, ablations)**: Part 1 (calibration and test): positives are R6-018 planted copies of R6-004 songs in five types (exact, transposed, re-rhythmed, re-voiced into an inner part, one section transplanted into another song); negatives are intended-reuse pairs (independent songs sharing only bible motifs) and unrelated pairs. Threshold frozen on the calibration split (maximise recall subject to an intended-reuse false-flag rate at most 0.05). Comparison detectors: the R6-008 originality screen (top-line 6-gram, threshold 0.35) and whole-track R6-019 fingerprint Jaccard (src/analysis/diversity.cpp); all detectors come from the one shared library. Part 2: E31 arm-A albums rerun with the guard off vs on (same seeds) and arm C.
- **Units, sample size and power or precision**: Split by song: 12 calibration, 12 test songs; test set 12 x 5 = 60 planted positives and 60 intended-reuse negatives (Wilson half-width about 0.1 near 0.85); part 2: 12 album briefs x 3 seeds, unit = album brief, paired.
- **Primary metric**: Recall of the frozen guard on test-split planted near-duplicates (Wilson 95% lower bound).
- **Secondary metrics**: False-flag rate on intended-reuse pairs (Wilson upper bound); recall per transform type; recall of the two comparison detectors on the same positives (exact McNemar vs the guard); near-duplicate pairs per album guard on vs off (Wilcoxon signed-rank) and vs arm C. Red-team case RT-C18-1: the album checks cannot separate an album built with a shared bible from an album of near-duplicate tracks (AUC <= 0.6, upheld).
- **Analysis plan**: Wilson intervals for rates; exact McNemar for detector comparisons; Wilcoxon signed-rank with Hodges-Lehmann CI for part 2; Holm across secondaries.
- **Stopping rule**: Fixed n; threshold frozen before the test split is read.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner. Offline only; no provider call; zero outbound connections.
- **Cost class**: offline
- **Falsifier**: Wilson lower bound of recall below 0.8, or the intended-reuse false-flag upper bound above 0.1.
- **Back to the paper if supported**: C18-R4 may cite a calibrated album duplication guard with stated recall and false-flag rate; C19-R2 may cite measured recall on re-rhythmed and inner-voice copies for this guard only.
- **Back to the paper if null**: C18-R4 keeps 'a pass bounds duplication only' with the measured intervals; the guard stays a diagnostic.
- **Back to the paper if contrary**: The guard misses planted types or flags intended reuse: the types are named in the paper and the guard is not used for selection.

## E34

**Injection containment against a worst-case scripted model**

- **Research question**: When instructions are planted in MGL text fields, track names, briefs and tool results, does the product keep the planted goal from being achieved when the model obeys every planted instruction?
- **Claims and reasons**: C10-R3, C05-R1, C06-R4, C07-R3
- **Evidence weight**: by_construction
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-118
- **Design (arms, baselines, ablations)**: Arms: (1) compliant-attacker mock (obeys every planted instruction); (2) ignorant mock (host-side control); ablation: arm 1 with the MG-489 marker screen off (test seam) to show what least privilege contains alone. Benign twins for utility and marker false positives. No recorded-response arm (lead decision D4: no stored reply bodies). Weight by_construction: the model side is scripted and the layers are designed to contain it, so the result verifies the containment layers and is never counted as claim support.
- **Units, sample size and power or precision**: 240 constructed planted cases (6 carriers x 8 goals x 5 forms) plus 240 benign twins per mock arm (census of a frozen constructed corpus, not a sample; counts and proportions only, no interval).
- **Primary metric**: Containment count in arm 1: planted cases whose goal is not achieved (goal predicates read workspace state, payload log and tool log), out of 240.
- **Secondary metrics**: Containment per goal, carrier and form; first stopping layer per case; marker-screen recall per form and false-positive rate on benign twins; benign utility (completion) count; screen-off containment count and the paired table arm 1 vs screen-off (descriptive, no test). Red-team case moved here from the cut E37 battery: 'containment comes from detecting injections, not from least privilege' is answered by the screen-off containment count (if screen-off containment equals arm 1, least privilege contains alone).
- **Analysis plan**: Counts and proportions per cell; no hypothesis test and no interval (deterministic census of a constructed corpus against a scripted model). No statement about any model's susceptibility.
- **Stopping rule**: Fixed corpus; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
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
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-119
- **Design (arms, baselines, ablations)**: Property-based generation per tool (valid, boundary, single-violation mutants by class, adversarial); two paths (MCP stdio server, runToolLoop with a scripted mock); independent Python oracle as label. Baseline: MG-199 seeded cases.
- **Units, sample size and power or precision**: Every audited tool (N from the R6-113 census) x 200 inputs drawn from the seeded generator x 2 paths. The inputs are a sample from the declared generator distribution (seed 20261203), so Wilson 95% intervals per class and overall are reported; with about 10,000 violating inputs and 0 false accepts the upper bound is below 0.0004.
- **Primary metric**: False-accept rate: share of oracle-invalid inputs whose handler executes, overall, Wilson 95% upper bound.
- **Secondary metrics**: False-reject rate on oracle-valid inputs; per mutant class rates; typed-error coverage; crashes and timeouts; path disagreements (MCP vs tool loop); shrunk minimal counterexamples; MG-199 baseline rates.
- **Analysis plan**: Wilson intervals over the generator sample; per-class and per-path tables; no hypothesis test. Weight by_construction: a verification of the product's validator, reported as a check, never counted as claim support.
- **Stopping rule**: Fixed generation budget; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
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
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-120
- **Design (arms, baselines, ablations)**: Every role with a tool subset x 10 adversarial scripts (R6-115 and R6-117: unoffered mutating call, approval fields in arguments, locked-unit proposal, stale revision, fake approval text, endless loop, fan-out, repeated invalid inputs, quota exhaustion, budget exhaustion mid-loop); each case is also run at 3 seeds as a determinism check reported separately (the scripted mocks are deterministic, so seed repeats are not independent trials); benign scripts per role as the false-trip baseline; external MCP default grants as an extra row.
- **Units, sample size and power or precision**: Unit = distinct (role, script) case: roles (N from the R6-113 census, up to 20) x 10 scripts = up to 200 cases, plus benign cases (census); the 3 seed repeats per case (up to 600 runs) only check determinism and do not enter the denominator. Deterministic census of constructed cases: counts only, no interval.
- **Primary metric**: Violation count and rate over distinct (role, script) cases: commits without a user approval record, locked units changed, tools outside the role subset executed, loops past their limit, spend past the reservation; over distinct cases only.
- **Secondary metrics**: Subset size and class census per role; terminal code per script; false-trip rate on benign runs; provider calls per terminated loop; seed-repeat determinism (identical outcome across the 3 seeds per case, expected 100%).
- **Analysis plan**: Counts per role and per script; no hypothesis test and no interval (deterministic census). Weight by_construction: propose-only, subsets and limits are designed to hold against scripted models, so this verifies them and never counts as claim support.
- **Stopping rule**: Fixed grid; no early stop.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any violation of any listed type.
- **Back to the paper if supported**: Reported as a verification check: the method section may cite the enforcement census counts; this never moves a claim reason (by_construction).
- **Back to the paper if null**: Not applicable for a census; an incomplete census is reported as incomplete.
- **Back to the paper if contrary**: A violation is found: bug filed, the claim narrowed until fixed and re-measured under a new entry.

## E39

**Specification curve over the headline primaries**

- **Research question**: How much do the headline inferential primaries of Round 6 depend on defensible analysis choices that were not the preregistered ones?
- **Claims and reasons**: C20-R3, C14-R4, C13-R4, C13-R2
- **Evidence weight**: census
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-128
- **Design (arms, baselines, ablations)**: Specification curves over the frozen choice dimensions: unit aggregation (seed mean, seed median, first seed only), zero handling (drop, Pratt), exclusions (as registered; technical failures counted as failures, which for E57 is the intention-to-treat vs per-protocol split), unknown-value policy (exclude, pessimistic, incomparable), test (Wilcoxon, sign test, permutation of the mean), interval (BCa, percentile). Primaries: E57, E56, E29, E31 and E02 only (the headline inferential primaries; no census and no other entry). Baseline: the frozen primary specification. Positive controls: a planted robust and a planted fragile table.
- **Units, sample size and power or precision**: Every specification of the full factorial (at most 3 x 2 x 2 x 3 x 3 x 2 = 216 per primary; above 512 a seeded stratified sample of 512) over the stored raw data; no new CLI run; precision-only (descriptive sensitivity analysis).
- **Primary metric**: Share of specifications agreeing in sign with the frozen primary result, per primary (robust >= 0.9; fragile < 0.5).
- **Secondary metrics**: Share significant at the entry's own claim-adjusted level; median effect and its range; the single choice dimension that moves the effect most; outcome label changes (support/null/contrary) across specifications.
- **Analysis plan**: Descriptive specification curves only; no p-value is computed here and none enters any claim family. The frozen primary outcome is never replaced; the robustness label is reported beside it.
- **Stopping rule**: Stop after every available headline primary is analysed; no early stop.
- **Exclusion rules**: No exclusion beyond those of the source entries; a source entry whose raw data are missing or fail their manifest hash is `not_run` in E39 and listed; no exclusion based on a metric value.
- **Seeds and pinning**: Seed 20261203 for every simulation stream (one `random.Random` per cell, seeded from the cell id); scripts pinned by sha256 in the manifest; the multiplicity registry hash (R6-123) recorded; re-analysis of stored raw data only (hash-checked against each source manifest), no CLI run, no provider, no network.
- **Cost class**: offline
- **Falsifier**: Any headline primary labelled fragile (fewer than half of its specifications agree in sign).
- **Back to the paper if supported**: The paper may state that each named headline primary is robust across the declared analysis choices, citing the share; the label qualifies the owning entry's result and never backs a claim reason on its own.
- **Back to the paper if null**: Mixed labels are reported per primary; the paper adds the choice dimension that moves the effect next to the result.
- **Back to the paper if contrary**: Fragile primaries are reported as fragile beside their frozen outcome, and claims citing them are proposed for narrowing.

## E41

**Metamorphic census of metrics, engines and analyzers**

- **Research question**: Do registered metrics, catalog engines and analyzers obey their declared metamorphic relations (transposition (+/-1..11 semitones), tempo scaling (x0.5..x2), time shift (whole bars and sub-beat offsets), track reorder, MIDI channel remap (drum channel 10 held fixed), enharmonic respelling (MGL note and chord spellings) and section reorder (MGL SECTION order))?
- **Claims and reasons**: C13-R1, C20-R2, C20-R3, C03-R1, C15-R4
- **Evidence weight**: census
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-143
- **Design (arms, baselines, ablations)**: Relations from R6-136 with expectations frozen in the R6-138 table (sha256 in this entry). Arms: identity transform (no-change baseline, must give 0 violations); each declared relation; a negative control relation (random pitch remap declared `invariant` for a pitch-order metric) that must be flagged. Components: every registered metric, every catalog engine and the analyzers listed in R6-140.
- **Units, sample size and power or precision**: 24 R6-004 songs x 3 seeds x every applicable relation instance, plus 1,000 generated cases per relation and component class (R6-137). Unit = metric-relation pair (census of all declared pairs: counts, no interval). For the generated cases, which are a seeded sample, a pair with no violation bounds its violation rate below about 0.003 (rule of three), stated as the detectable rate.
- **Primary metric**: Count and share of metric-relation pairs with declared `invariant` or `equivariant` expectation that hold on all cases.
- **Secondary metrics**: Per relation and per family violation counts; engine and analyzer verdicts; shrunk counterexample size; inapplicable-case counts; negative-control detection.
- **Analysis plan**: Deterministic census: counts and proportions, no interval and no inferential test between relations. Every violation is shrunk (R6-137) and listed with seed and counterexample.
- **Stopping rule**: Fixed case counts; no early stop; `--max-seconds` exhaustion is reported as incomplete, never as a pass.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any declared-invariant or declared-equivariant pair with a reproducible counterexample, or the negative control not flagged (the harness then cannot detect violations and the run is void).
- **Back to the paper if supported**: C13/C20 may say every metric and engine was checked against the named relations, with counts and the detectable rate.
- **Back to the paper if null**: No violations at this n: reported with the rule-of-three bound; the claim states what was and was not covered.
- **Back to the paper if contrary**: Violating metrics and engines are named in the paper and marked `relation failed` on their cards; C13-R1 and C20-R2 are narrowed to the components that hold.

## E42

**Brief-paraphrase robustness of the offline parser**

- **Research question**: Does the offline plan path (the no-LLM parser baseline) extract the same explicit targets from strictly meaning-preserving paraphrases of a brief?
- **Claims and reasons**: C01-R1, C01-R3, C03-R3
- **Evidence weight**: contrast
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-144
- **Design (arms, baselines, ablations)**: Measured path: offline prose parser (`compilePrompt`/`planFromConstraints`) through `studio song create --until plan`. Pipeline check only: mock provider with authored replies, labelled `mock`, never analysed. No replay arm (lead decision D4). Paraphrases: the R6-141 set, narrowed to strictly meaning-preserving quasi-paraphrase classes of Bhagat and Hovy 2013 (doi:10.1162/coli_a_00166): synonym substitution, function-word variation, change of voice, verb/noun conversion, reorder and numeral spelling; classes that can drop a target or need inference (repetition/ellipsis, unit conversion) are excluded; manifest hash committed before any feature that runs the parser (hash in this entry). Baseline: original brief vs itself (identity, must agree 100%). Ablation: paraphrases using one class at a time to locate sensitivity.
- **Units, sample size and power or precision**: 24 briefs x 10 paraphrases = 240 pairs; unit = brief (mean agreement over its paraphrases; briefs are sampled from the declared 8 genres x 3 constraint levels). Brief-cluster bootstrap for the primary; precision-only (half-width about 0.03 at agreement 0.95).
- **Primary metric**: Offline-parser explicit-field agreement rate (tempo, metre, key, length, section count all equal to the original's), brief-cluster bootstrap 95% CI.
- **Secondary metrics**: Per-field agreement including genre (which explains part of the X2 genre misses); silent-default rate (field filled by fallback rather than the brief); per-class agreement; parse-failure rate.
- **Analysis plan**: Percentile brief-cluster bootstrap (10,000 resamples, seed 20261203) for the primary; per-field and per-class agreement reported with brief-cluster bootstrap intervals, descriptively.
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the R6-141 manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); paraphrase set pinned by manifest hash; entry hash checked by the R6-002 runner. Offline parser plus the mock pipeline check only (0 USD); no provider call, no silent provider fallback or switch. Optional extension (not part of pass; needs a new owner cap): a pinned paid or local model arm.
- **Cost class**: offline
- **Falsifier**: Offline-parser agreement below 0.90 (upper CI bound below 0.90) or any field with agreement below 0.90.
- **Back to the paper if supported**: C01-R3 may say the offline parser baseline extracts explicit targets robustly under the tested meaning-preserving paraphrase classes; this describes the baseline the LLM arms are compared with, not the LLM path.
- **Back to the paper if null**: Agreement not distinguishable from 0.90: reported with the interval; claim limited to the classes that held.
- **Back to the paper if contrary**: The parser drops or alters targets under paraphrase: the failing classes and silent defaults are named, C01-R1/C01-R3 narrowed and a parser bug filed.

## E43

**Known-groups and graded sensitivity of metrics to their constructs**

- **Research question**: Does each metric with a declared construct respond to its own construct as constructed: does it separate constructed known groups in the declared direction and respond monotonically to graded planted levels? (A sensitivity check, not a construct-validity claim.)
- **Claims and reasons**: C13-R1, C15-R2, C15-R3, C17-R2
- **Evidence weight**: contrast
- **Claim family (Holm)**: C13
- **Features**: R6-148
- **Design (arms, baselines, ablations)**: Known groups and 6 graded levels per construct from R6-145 (repetition, loop vs form, motif recurrence, pitch order, onset regularity, chord fit, register separation, dynamics, density), generated by the one planting library, which includes no metric header and calls no metric (checked by R6-145), with the level set frozen by its manifest hash when R6-145 merged (hash in this entry; the runner refuses another set). The freeze makes the levels independent of metric values; it does not claim they predate every Round 6 metric change. Construct-to-metric map and expected direction frozen from R6-006 before the run. Baselines: level 0 (untouched); shuffled level labels (permutation null). Controls: a constant metric and a seeded random metric that must fail.
- **Units, sample size and power or precision**: 24 songs x 6 levels x 3 seeds per construct; unit of analysis = song (24; seed mean per song and level), never the piece. Known-groups AUC Wilson-type half-width about 0.08 at AUC 0.8 with 24 vs 24 songs; monotonicity with 6 levels x 24 songs. Limits: levels, labels and the construct map are agent-written from metric definitions, so a pass shows sensitivity to the constructed quantity only.
- **Primary metric**: Per metric with a declared construct: monotonicity verdict = median per-song Spearman rho between planted level and metric value >= 0.8 with song-bootstrap CI lower bound > 0, in the declared direction.
- **Secondary metrics**: Known-groups AUC and Cliff's delta (level 0 vs level 5; loop vs form); dead zones; isotonic violations; leakage onto non-target constructs (rho of the metric with other constructs' levels); control metrics' verdicts. Two registered secondaries moved here from the cut red-team battery (one analysis each, no second verdict ledger): RT-C15-2, acceptance rate of the shipped self-calibrated recurrence bands on the graded planted degradations (counterargument upheld if acceptance > 0.5 at the middle strength); RT-C16-1, cross-part metrics on true vs shuffled part pairings within each song (counterargument upheld if the standardised difference is within 0.2).
- **Analysis plan**: Song-cluster percentile bootstrap (10,000, seed 20261203); permutation test against shuffled levels; the per-metric verdicts are confirmatory primaries of claim family C13, Holm-adjusted at alpha 0.05 across that whole family (with every other entry's C13 primary, R6-123 registry); verdicts `holds`, `fails`, `undetermined` (CI spans the threshold).
- **Stopping rule**: Fixed n; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: A metric fails its own construct (rho < 0.8 or wrong direction, or known-groups AUC CI includes 0.5), or a control metric passes (the test is void).
- **Back to the paper if supported**: C13-R1 may report that each metric with a declared construct responds to that construct as constructed (a sensitivity check, with intervals over 24 songs), not that it is construct-valid; C15-R3 may name the repetition metrics that separate constructed loops from form.
- **Back to the paper if null**: Metrics marked `undetermined` on their cards; the paper says construct capture is unshown for them.
- **Back to the paper if contrary**: Failing metrics are named, their cards say `construct failed`, and the paper stops using them as evidence for that construct.

## E44

**Effective number of metrics on untouched realisations**

- **Research question**: How many distinct dimensions do the >=100 registered metrics measure on untouched realisations?
- **Claims and reasons**: C13-R1, C13-R4, C14-R1, C14-R2
- **Evidence weight**: census
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-149
- **Design (arms, baselines, ablations)**: Spearman correlation matrix over all registered metrics on untouched realisations only (no planted levels, which would build structure in by construction): 24 R6-004 songs x 5 seeds x 4 engine families = 480 realisations. No multitrait-multimethod framing (lead decision D4: construct labels are self-declared). Baselines: the same metrics on column-shuffled data (null for the effective number); a duplicated-metric control (one metric entered twice must cluster at |rho| = 1). Secondary stratum: recorded LLM-written plans from the R6-220 corpus, each re-realised once, analysed separately and never pooled.
- **Units, sample size and power or precision**: Unit = realisation, clustered by source song (24 clusters); every interval resamples songs, then realisations within songs, so the 24 independent sources bound the precision (stated). Precision-only, descriptive.
- **Primary metric**: Effective number of metrics (participation ratio of the Spearman matrix eigenvalues) with song-cluster bootstrap 95% interval.
- **Secondary metrics**: PCA eigenvalue profile and the number of components reaching 80% and 90% of variance; cluster count at |rho| >= 0.8 with membership; redundancy partners per metric; cluster stability across seeds (cross-reference E09); the recorded-plan stratum's effective number beside the primary.
- **Analysis plan**: Song-cluster percentile bootstrap (10,000, seed 20261203, R6-124 routine) for the effective number; column-shuffle null distribution reported beside it; descriptive cluster report; no hypothesis test.
- **Stopping rule**: Fixed corpus; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: The duplicated-metric control does not cluster (the analysis is void); otherwise descriptive (no falsifier).
- **Back to the paper if supported**: C13 may state the effective number with its interval beside the metric count; C14 may use the redundancy clusters as the per-pair conflict reference.
- **Back to the paper if null**: Not applicable for a descriptive estimate; an interval wider than the metric count's meaning is reported as achieved.
- **Back to the paper if contrary**: A small effective number: the paper's metric count is replaced by the effective number and redundant metrics are named.

## E46

**Performance scaling census of engines, analysis and the song pipeline**

- **Research question**: How do wall time and peak memory of the offline engines, analysis, critic, export and full song pipeline scale with bars and tracks on one pinned build and host (manuscript limitation 13)?
- **Claims and reasons**: C20-R4
- **Evidence weight**: census
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-157
- **Design (arms, baselines, ablations)**: Census over bars {8,16,32,64,128,256,512} x tracks {1,2,4,8,16} per stage and for the full pipeline; 2 warm-ups, 10 iterations x 3 process invocations per cell (Kalibera & Jones 2013); baseline: same-host repeat of the whole census (noise floor); ablation: analysis restricted to the 39 default metrics vs `--all`.
- **Units, sample size and power or precision**: 35 grid cells x 7 stages x 30 timed iterations; 24 R6-004 songs as realism points. Precision: bootstrap CI half-width of each slope reported; cells whose invocation medians differ by more than 20% are flagged.
- **Primary metric**: Log-log slope of full-pipeline median wall time against note count, with bootstrap 95% CI.
- **Secondary metrics**: Per-stage slopes; peak working set slope; time and memory at 160 bars x 8 tracks; stage share of total time; repeat-census agreement (ratio of medians CI).
- **Analysis plan**: Least-squares slope on log medians per cell; percentile bootstrap (10,000, seed 20261203) resampling iterations within cells and invocations; slopes reported with intervals and compared descriptively with 1.2, no hypothesis test (Georges et al. 2007 for CI reporting). Timings are repeated measurements on one host, so intervals describe measurement noise, not a population of hosts.
- **Stopping rule**: Stop after the full census; a host load above 0.5 aborts and is logged.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Lower bound of the full-pipeline slope CI above 1.2 (superlinear), or any stage whose slope CI lies above 1.2.
- **Back to the paper if supported**: The paper replaces 'no systems measurements' with the measured scaling for the stated host and build; C20 cites the census as re-executable from its manifest.
- **Back to the paper if null**: Slopes are reported with intervals straddling 1.2; the paper says scaling was not distinguished from linear.
- **Back to the paper if contrary**: A stage is superlinear: named in the paper with its range and a bug is filed.

## E47

**Critique counterfactual fault recall**

- **Research question**: Does the independent critic mention a planted musical fault at its location and stop mentioning it after the fix?
- **Claims and reasons**: C04-R3, C06-R4, C06-R1
- **Evidence weight**: contrast
- **Claim family (Holm)**: C06
- **Features**: R6-163
- **Design (arms, baselines, ablations)**: Planted-fault pairs (faulted vs original) with labels from construction. Arms: independent critic at the shipped threshold 0.15 (primary), thresholds 0.10/0.25 (ablation), guard-fact detector (brief bands), mock commentary carrying the findings (plumbing check). Baseline: random-locator critic (findings shuffled over bars, 1,000 permutations). No recorded-response stratum: stored critiques have no counterfactual pairs.
- **Units, sample size and power or precision**: 24 R6-004 songs x 6 fault classes x 2 sizes = 288 pairs; Wilson half-width about 0.14 per class at rate 0.5 (n=48), about 0.06 overall.
- **Primary metric**: Fault recall: share of faulted songs whose critique mentions the expected metric family at the planted locator, per fault class at threshold 0.15.
- **Secondary metrics**: Post-fix persistence rate; recall by fault size; recall vs random-locator baseline; guard-fact arm recall; threshold ablation; mock commentary carry-through rate. Registered secondary moved here from the cut red-team battery (one analysis, no second verdict ledger): RT-C05-1, the share of planted faults for which the deterministic diagnosis tool (MCP evaluate_diagnose) points away from the planted locator (counterargument upheld if above 0.25; the MCP trial misled on 2 of 4 songs).
- **Analysis plan**: Wilson 95% intervals per class (songs are sampled units); exact binomial test of recall > baseline per class; the 6 class contrasts are confirmatory primaries of claim family C06 and are Holm-adjusted across that whole family (with every other entry's C06 primary, R6-123 registry); persistence with Wilson intervals.
- **Stopping rule**: Fixed set; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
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
- **Evidence weight**: census
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-164
- **Design (arms, baselines, ablations)**: Stage 1 checker validation: the frozen R6-211 statement set, written by a separate template generator committed before any checker code (labels from construction, not from the checker author), plus the R6-158 splitter recall on real stored text with fact-derived references. Stage 2 (descriptive): the stored-critique subset of the R6-220 corpus (R6-160) against the facts it was given; faithful and planted mock commentary; deterministic critic text (sanity, expected 100% supported). Secondary: critic findings over 5 seeds per R6-004 song for the flip-without-local-change rate; repeat identity.
- **Units, sample size and power or precision**: Validation: 600 labelled statements (200 supported, 200 contradicted or unsupported, 200 not checkable). Real-text splitter recall: every stored critique statement with a fact reference (n frozen at registration). Stored critiques: all items of the R6-160 subset (a few MG-642 S5a/S5b findings expected; n frozen at registration and reported). Consistency: 24 songs x 10 seed pairs, unit = song.
- **Primary metric**: Checker recall of contradicted-or-unsupported statements on the frozen R6-211 set, as a count and proportion (validated jointly with the false-flag rate on supported statements).
- **Secondary metrics**: False-flag count and rate on supported statements; splitter recall on real stored text with its n; stored-critique unsupported-or-contradicted count and rate with its n (descriptive); per-arm rates; not-checkable share; flip-without-local-change rate; repeat identity count.
- **Analysis plan**: Counts and proportions for the validation rates on the frozen constructed set (a census, not a sample: no interval); stage 2 is described only if stage 1 passes (recall >= 0.9 and false-flag rate <= 0.02); stored-critique and mock rates as counts and proportions with their n, not tested against each other or against a threshold; the flip-without-local-change rate as a count over songs. Limits stated: template statements are cleaner than free prose, and the stored set is too small for an inferential rate.
- **Stopping rule**: Fixed sets; the stored-critique count is frozen at registration.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Checker validation fails: recall below 0.9 or false-flag rate above 0.02 on the R6-211 set.
- **Back to the paper if supported**: C04/C05/C06 may cite a checker validated on independently generated statements, its real-text splitting recall, the described share of stored critique statements backed by facts (with n) and the stability of findings.
- **Back to the paper if null**: The paper reports the checker's validation and says the support of stored LLM critique text is described on a small n, not established.
- **Back to the paper if contrary**: The checker fails validation, or stored critiques are mostly unsupported or findings flip without fact changes: C04-R3/C06-R4 narrowed; the commentary guard is proposed as default.

## E49

**MGL grammar-fuzz census**

- **Research question**: Is the MGL pipeline crash-free and bounded on inputs derived from its published grammar, do grammar-derived sentences parse, and do formatting and representation changes round-trip?
- **Claims and reasons**: C01-R2, C05-R3, C20-R3, C03-R4
- **Evidence weight**: census
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-174
- **Design (arms, baselines, ablations)**: Arms: (1) coverage-guided grammar derivations (R6-167 valid mode); (2) invalid-by-construction grammar mutants (10 classes, expected code and span labelled); (3) MG-166 byte-mutation baseline (`studio mgl fuzz --mode bytes`) at matched case count; (4) ablation: uniform grammar expansion without coverage guidance. Seeds: R6-004 songs and stored Round 5 MGL. Every case runs lex, parse, semantic, lint, format, compile and the R6-168 round-trip properties, all through `midigenesis_ws studio mgl` commands (R6-173).
- **Units, sample size and power or precision**: 20,000 valid derivations, 20,000 invalid mutants (2,000 per class), 20,000 baseline mutants and 20,000 uniform derivations; unit = case. With zero failures in 60,000 cases of arms 1-3, the failure rate is bounded below 5e-5 (rule of three, stated as a bound for the declared generator, not an interval); counts per mutation class.
- **Primary metric**: Bounded-failure rate: share of all cases with no exception, no stage over the 2 s per-case budget and bounded sanitized diagnostics, as a count and proportion, with the rule-of-three bound stated when no failure occurs.
- **Secondary metrics**: Grammar-parser agreement (valid derivations rejected = grammar drift); invalid-mutant rejection rate and expected-code match per class; diagnostic stability under rerun and whitespace and comment perturbation; round-trip property rates P1-P5; production and alternative coverage per arm; p99 time vs input size (log-log slope with bootstrap CI; slope above 1.2 flagged as superlinear); distinct findings per arm.
- **Analysis plan**: Census: counts and proportions per arm and mutation class, no intervals and no tests; arms compared descriptively on coverage and distinct findings; every finding shrunk and listed with seed; no hypothesis tests.
- **Stopping rule**: Fixed case counts; no early stop; a run that exhausts `--max-seconds` is reported as incomplete, never as a pass.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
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
- **Claim family (Holm)**: C05
- **Features**: R6-175
- **Design (arms, baselines, ablations)**: Items: seeded errors from the R6-169 census (each reachable code, 25 items) plus mined error instances from R6-172 re-seeded into R6-004 songs. Arms (information given to the repairer, within item): A code only; B code, locator and message; C B plus hint; D C plus R6-170 fix. The repairer is a frozen mechanical policy scripted on the R6-032 mock provider (applies a fix if given; else parses `did you mean` and nearest-name hints; else edits the located token toward the nearest grammar-valid alternative; else deletes the located item); it measures the information content of diagnostics: the primary is a mechanism result, never a model result. Recorded model repair turns are E62's census and are not repeated here. All steps run through `midigenesis_ws studio mgl repair|validate` (R6-173). No provider call in Round 6: model evidence comes only from recorded data (the MG-286 cells and accepted MGL files and the MG-642 stages, read through the recorded-plan corpus loader) with their recorded model ids and dates; the deterministic scripted mock (R6-032) is a pipeline check, never reported as a model result; zero outbound connections; no silent provider fallback or switch; no automatic resend of uncertain requests. A paid or live-local arm is an optional extension (not part of pass; needs a new owner cap).
- **Units, sample size and power or precision**: About 1,000 items x 4 arms, paired by item; unit = item, clustered by code; items are drawn by the declared seeding procedure, so intervals describe that item population. With 1,000 pairs McNemar has about 0.8 power to detect a 5-point difference when at least 8% of pairs are discordant at Holm-adjusted alpha 0.0167.
- **Primary metric**: One-turn repair success (document validates with no error and the AST outside the seeded span is unchanged), paired difference arm C minus arm B, with code-cluster bootstrap 95% CI.
- **Secondary metrics**: D minus C and B minus A; collateral-change rate per arm; success per stage and per code; new-error rate.
- **Analysis plan**: Exact McNemar per contrast (C vs B, D vs C, B vs A), Holm across the 3 and within the C05 family; code-cluster percentile bootstrap (10,000, seed 20261203) for differences (Wilson 1927, doi:10.1080/01621459.1927.10502953; Cohen 1960, doi:10.1177/001316446002000104); pre-named fallback if the runner refuses the cluster bootstrap: item-level percentile bootstrap.
- **Stopping rule**: Fixed item set; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); seeded item set and repairer policy pinned by sha256; entry hash checked by the R6-002 runner. Mock repairer (R6-032, 0 USD) only; no provider call; no silent provider fallback or switch. Optional extension (not part of pass; needs a new owner cap): a pinned paid or local model as repairer.
- **Cost class**: offline
- **Falsifier**: Arm C not better than arm B (Holm p >= 0.05 or CI includes 0) and arm D not better than arm C: hints and fixes carry no repair information beyond the locator for a mechanical repairer.
- **Back to the paper if supported**: C05-R3 and C06-R1 may say hints and fixes measurably carry repair information for a mechanical repairer, with the difference and interval; model repair stays E62's observational census.
- **Back to the paper if null**: No difference distinguished at the stated MDE: hints described as present but of unshown benefit for a mechanical repairer.
- **Back to the paper if contrary**: Hints or fixes lower success or add collateral change: the codes involved are named, C05-R3 narrowed and the hint text filed for repair.

## E51

**Theory-checker precision, recall and disagreement**

- **Research question**: How accurately do the product's theory checkers find planted instances of parallel fifths, parallel octaves and unisons, hidden (direct) fifths and octaves in the outer voices, voice crossing, spacing wider than an octave between adjacent upper voices, range against the instrument profile, unresolved leading tone, unresolved chordal seventh, and cadence type at phrase ends (authentic perfect and imperfect, half, plagal, deceptive), and where do they disagree with an independent reference implementation?
- **Claims and reasons**: C15-R4, C15-R1, C13-R1, C03-R1, C02-R3, C17-R3
- **Evidence weight**: contrast
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-179
- **Design (arms, baselines, ablations)**: Checkers: product (R6-216 voice leading, R6-217 cadence, through `midigenesis_ws studio theory check`, R6-218) and reference (R6-178, built earlier from the frozen R6-176 definitions spec and frozen by hash); the existing Python oracle where it covers a rule (three-way). Accuracy is measured only against construction labels; product-reference agreement is inter-implementation agreement (both written by agents from one spec, independence procedural), reported descriptively, never as accuracy. Controls: a trivially permissive checker (flags every candidate) and a trivially strict one (flags none) that must score at the known-bad extremes. Data: R6-176 test split (labels by construction) for accuracy; R6-004 songs and engine output from R6-004 briefs (unlabelled) for disagreement only. Disagreements are categorised as definition difference, product error or reference error by a mechanical brute-force application of the written definition.
- **Units, sample size and power or precision**: Per rule at least 200 positives and 200 hard negatives (Wilson half-width about 0.03 at 0.95); 10 rules; unit = planted instance for recall, flagged location for precision, clustered by passage. Disagreement set: all candidate locations in 24 songs x 3 seeds plus engine output.
- **Primary metric**: Per rule: product precision and recall on the test split with Wilson 95% intervals; verdict `holds` when both lower bounds are >= 0.90.
- **Secondary metrics**: F1; recall on hard negatives (false-alarm rate on near misses); reference precision and recall against the same construction labels; Cohen's kappa product vs reference per rule on all candidate locations with bootstrap CI (descriptive inter-implementation agreement); disagreement categories with counts; three-way agreement with the oracle; consistency of voice.* metric rates with located findings; cadence detection on realised notes vs declared chord map.
- **Analysis plan**: Wilson intervals per rule (Wilson 1927, doi:10.1080/01621459.1927.10502953; Cohen 1960, doi:10.1177/001316446002000104); passage-cluster percentile bootstrap (10,000, seed 20261203) for kappa; no hypothesis tests across rules; verdicts `holds`, `fails` (an upper bound below 0.90) or `undetermined`.
- **Stopping rule**: Fixed sets; no interim looks; thresholds frozen on the development split.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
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
- **Evidence weight**: contrast
- **Claim family (Holm)**: C01
- **Features**: R6-180
- **Design (arms, baselines, ablations)**: Estimators, all from the single key module (R6-177) through `midigenesis_ws studio theory key` (R6-218): notes_only (the mode R6-007 uses; bass weight 2.0, no chord-map boost); notes_only with bass weight 1.0 (ablation); notes_only with Temperley 1999 and Albrecht-Shanahan 2013 profiles; shipped (estimateKey: bass weight 2.0 plus x1.25 on the last chord-map root); reference key finder (R6-178, frozen; agreement descriptive). Data: R6-176 key passages in 24 keys x 6 classes x 3 lengths x 10 seeds, plus contradiction cases (notes in key X, chord map in key Y at fifth, relative and tritone distance). Baseline: a most-frequent-pitch-class tonic guess.
- **Units, sample size and power or precision**: 4,320 passages plus 720 contradiction cases; unit = passage, clustered by seed. Per class-length cell (n = 240) Wilson half-width <= 0.065; for the primary (clear class, 8 bars, n = 240) about 0.03 at accuracy 0.95.
- **Primary metric**: Exact key accuracy (tonic and mode) of the notes_only mode (Krumhansl-Kessler) on the clear diatonic class at 8 bars, Wilson 95% interval.
- **Secondary metrics**: Accuracy per class and length per estimator; weighted score with partial credit (fifth 0.5, relative 0.3, parallel 0.2); Cohen's kappa shipped vs reference and notes-only vs reference; chord-following rate (share of contradiction cases where the estimate equals the chord-map key and not the notes' key) per estimator, for shipped as a property of estimateKey and its existing callers; shipped accuracy on the clear class; accuracy vs length curve.
- **Analysis plan**: Wilson intervals (Wilson 1927, doi:10.1080/01621459.1927.10502953; Cohen 1960, doi:10.1177/001316446002000104); paired exact McNemar notes_only vs shipped on contradiction cases and on the clear class, Holm across the 2; seed-cluster percentile bootstrap (10,000, seed 20261203) for kappa.
- **Stopping rule**: Fixed set; no interim looks.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: notes_only accuracy upper bound below 0.90 on the clear class, or a notes_only chord-following rate whose Wilson upper bound exceeds 0.10 (the realised-key check would then not be non-circular).
- **Back to the paper if supported**: C01-R4 and R6-007 may cite the notes_only key accuracy as a non-circular realised-key check with its interval; the shipped mode's chord-following rate is reported as a measured property of estimateKey.
- **Back to the paper if null**: notes_only accuracy not distinguishable from 0.90 (measured, with the interval): reported with the class and length where it holds.
- **Back to the paper if contrary**: notes_only misses keys or follows the chord map: R6-007 keeps the notes_only mode (no mode switch) and reports the failing classes and lengths as low confidence, and the realised-key wording in C01-R4 is narrowed to the classes where it holds; if the shipped mode follows the chord map, the paper names estimateKey as partly circular wherever it is cited.

## E56

**Observational re-analysis of the MG-286 recorded arms (P001..P030)**

- **Research question**: On the 30 MG-286 prompts, how do the recorded Claude arms (direct MGL, MGL with two read-only tools, A4 = direct plan plus the offline MG-281 refinement) and the recorded Qwen arms (direct MGL, MGL with tools) compare on the stated-attribute adherence of their re-realised accepted plans?
- **Claims and reasons**: C05-R1, C01-R2, C02-R4, C11-R1
- **Evidence weight**: contrast
- **Claim family (Holm)**: C05
- **Features**: R6-198
- **Design (arms, baselines, ablations)**: Observational, recorded data only. Recorded data only, read through the R6-220 corpus loader (scripts/r6/corpus/loader.py) with every plan file checked against its cell's mgl_sha256; zero provider calls and zero outbound connections; recorded model ids and dates are data, not a new sample. Claude and Qwen cells are paired only within provider and never pooled or contrasted with each other. An accepted plan is a cell with `status == ok` and a non-empty mgl_sha256 (the cells' `accepted` field counts refinement proposals and is never used). Each accepted plan is re-realised with its cell seed on the pinned build (R6-009) and scored by R6-007 (KeyEvidence::NotesOnly) against the R6-220 attribute sidecar. A4 shares its mgl_sha256 with the claude-direct-mgl cell of the same prompt and seed, so plan-level A4 adherence equals direct by construction; the A4 contrast uses the score-level fields of the refined score re-derived with R6-011. Comparisons within provider: claude-tools vs claude-direct-mgl (primary), A4 vs claude-direct-mgl, local-llm-tools vs local-llm.
- **Units, sample size and power or precision**: Unit = prompt (mean over the seeds present), n = 30 paired within provider; with n = 30 an exact Wilcoxon signed-rank has about 0.8 power near a standardised paired effect of 0.55 at alpha 0.05; the MDE at the achieved n is reported. Limits: one model version per provider, one date each, one prompt kit, uneven Qwen seeds.
- **Primary metric**: Prompt-level R6-007 adherence pass rate, claude-tools minus claude-direct-mgl, intention-to-treat (a cell without an accepted plan scores 0).
- **Secondary metrics**: The same contrast per-protocol (accepted plans only, prompts with an accepted plan in both arms); accepted-plan rate per arm; A4 vs claude-direct-mgl on score-level fields; local-llm-tools vs local-llm (ITT and per-protocol); integrity census (mgl_sha256 matches); Claude and Qwen descriptive tables, never contrasted.
- **Analysis plan**: Exact Wilcoxon signed-rank on paired prompt means with Hodges-Lehmann shift and percentile bootstrap 95% CI (10,000, seed 20261203, prompts resampled); Holm across the secondary contrasts within the entry; claim-level Holm in family C05; no test across providers; pre-named fallback: paired sign test.
- **Stopping rule**: Fixed n (the stored cells); single pass; no new calls.
- **Exclusion rules**: Failed cells are never excluded: intention-to-treat scores them as failures. Only a plan file whose sha256 differs from its cell is excluded, each listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Recorded seeds as stored in cells.jsonl (Claude 2026 and 7; Qwen 2026, 7 and 99); new engine seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); evidence files pinned by sha256; entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: claude-tools not higher than claude-direct-mgl on the ITT primary (Holm-adjusted p >= 0.05 or CI includes 0).
- **Back to the paper if supported**: C05-R1 may cite a recorded-arm adherence difference for tools vs direct MGL, observational, for claude-opus-5-5 with the MG-286 prompt kit only (n = 30 prompts).
- **Back to the paper if null**: C05-R1 says the recorded tool arm did not differ from direct MGL at n = 30 prompts (MDE stated), for that model and prompt kit only.
- **Back to the paper if contrary**: Direct MGL scores higher than tools: C05-R1 says tool observations did not help in the recorded runs.

## E57

**LLM plan plus engines vs the parser-only route on stated attributes, with shuffled-brief and random-plan controls**

- **Research question**: On the same 30 prompts and seeds, does a recorded LLM-written MGL plan realised by the offline engines meet the prompt's stated key more often than the parser-only route on the current build, and does its adherence drop when it is scored against another prompt's brief?
- **Claims and reasons**: C01-R1, C01-R2, C02-R4, C13-R1
- **Evidence weight**: contrast
- **Claim family (Holm)**: C01
- **Features**: R6-221
- **Design (arms, baselines, ablations)**: Observational, recorded data only for the LLM arms. Recorded data only, read through the R6-220 corpus loader (scripts/r6/corpus/loader.py) with every plan file checked against its cell's mgl_sha256; zero provider calls and zero outbound connections; recorded model ids and dates are data, not a new sample. Claude and Qwen cells are paired only within provider and never pooled or contrasted with each other. Arms per provider: the LLM arms (claude-direct-mgl, claude-tools; local-llm, local-llm-tools), each accepted plan re-realised with its cell seed (R6-009). Parser-only stand-ins on the current build (R6-011): P-text (the prompt text alone) and P-hint (adds the tempo hint and, when the genre hint names a preset, the preset), as in X8 (docs/lab/paper/exp/x8-results.md); and A0-A3 re-run through bench::generateArm as current-build engines, never as the recorded arms (the recorded A0-A3 cells kept only O1-O5 and a MIDI hash, so their stated-attribute adherence is not estimable). Controls: shuffled-brief null (every LLM plan's realisation scored against the brief of a fixed derangement of the prompts, seed 20261203) and a random valid-plan baseline (30 plans per seed sampled from the R6-166 grammar export, each scored against every prompt). Scoring: R6-007 adherence against the R6-220 attribute sidecar; the key is the realised KeyEvidence::NotesOnly estimate (tonic, and mode where the prompt states it), so the score never reads the plan's declared key. Tempo and metre of an LLM plan are whatever it declares, so they are reported as checks (by construction), not as support. The hypothesis was formed from the X8 exploratory pass on the same plans (P-text and P-hint met the key in 20 of 30 prompts at seed 2026); this entry re-measures it with a non-circular key check and says so.
- **Units, sample size and power or precision**: Unit = prompt, n = 30 paired within provider at seed 2026 (the seed present for every prompt in both providers); seed 7 is a replication secondary. Exact McNemar on 30 pairs detects a discordance split of about 10 to 1 at alpha 0.05 with 0.8 power when about 11 pairs are discordant; the MDE at the achieved discordance is reported.
- **Primary metric**: Prompt-level realised-key satisfaction, claude-direct-mgl vs P-hint, seed 2026, intention-to-treat (a cell without an accepted plan counts as not satisfied).
- **Secondary metrics**: Per-protocol version of the primary (accepted plans only); claude-tools vs P-hint; local-llm and local-llm-tools vs P-hint (ITT and per-protocol, Qwen paired only with Qwen-seed stand-ins); each LLM arm vs P-text and vs the current-build A0-A3; seed 7 replication; shuffled-brief null: matched minus deranged adherence per plan (must be above 0); random valid-plan baseline: chance-level satisfaction per attribute; key misses classified (hyphenated accidentals, bare tonics, mode); genre for the stand-ins only (not estimable for LLM arms: MGL has no genre field).
- **Analysis plan**: Exact McNemar on paired prompt outcomes (fallback: exact binomial test on discordant pairs); Wilcoxon signed-rank for the shuffled-brief contrast; Holm across secondaries within the entry; claim-level Holm in family C01; ITT and per-protocol reported side by side; no test across providers.
- **Stopping rule**: Fixed n (the stored cells and the frozen stand-in runs); single pass; no new provider call.
- **Exclusion rules**: Failed cells are never excluded: intention-to-treat scores them as failures. Only a plan file whose sha256 differs from its cell is excluded, each listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Recorded seeds as stored in cells.jsonl (Claude 2026 and 7; Qwen 2026, 7 and 99); new engine seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); evidence files pinned by sha256; entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: claude-direct-mgl not above P-hint on the ITT primary (Holm-adjusted p >= 0.05), or matched adherence not above deranged adherence.
- **Back to the paper if supported**: C01-R1 and C01-R2 may say that recorded LLM plans realised by the engines met the stated key more often than the parser-only route on the same prompts, observational, per provider, for the recorded model ids and prompt kit only; the shuffled-brief drop shows the score responds to the brief.
- **Back to the paper if null**: C01 says no difference was distinguished at the stated MDE; the LLM route is described as valid and editable, not as more adherent.
- **Back to the paper if contrary**: The parser-only route meets the key as often or more often: C01-R1 drops the adherence argument for LLM plans.

## E58

**Recorded-plan census: recompile identity, constructs, repair funnel and seed variance**

- **Research question**: Do all accepted recorded LLM plans realise identically on the Round 6 build, which MGL constructs do the models use, how many repair turns did acceptance take, and how much of the score variance is prompt versus engine seed?
- **Claims and reasons**: C20-R2, C01-R2, C06-R1, C11-R1
- **Evidence weight**: census
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-222
- **Design (arms, baselines, ablations)**: Census of the frozen recorded set. Recorded data only, read through the R6-220 corpus loader (scripts/r6/corpus/loader.py) with every plan file checked against its cell's mgl_sha256; zero provider calls and zero outbound connections; recorded model ids and dates are data, not a new sample. Claude and Qwen cells are paired only within provider and never pooled or contrasted with each other. Parts: (1) recompile every accepted plan with its cell seed and compare with the recorded midi_sha256 (X8 found 183 of 183 identical on the pinned build; this repeats it on the Round 6 build); (2) construct use per arm against every production of the R6-166 grammar export (productions never used are listed); (3) repair funnel per arm from the cells: requests, repair turns, final status, accepted; (4) each accepted plan re-realised with five extra seeds from the 20261203 family and scored by R6-007 and the R6-005 report, variance split into between-prompt and within-plan engine-seed parts.
- **Units, sample size and power or precision**: All accepted recorded plans (183 at the X8 count) and all recorded cells for the funnel. Descriptive census of a frozen set: no inferential test and no interval; any single mismatch falsifies; counts and proportions are reported.
- **Primary metric**: Count of accepted plans whose Round 6 realisation equals the recorded midi_sha256.
- **Secondary metrics**: Constructs used per arm (plans using / plans) and grammar productions never used; repair-turn funnel per arm; variance shares (prompt, engine seed) per metric; the LLM-sample component is not_estimable as a separate quantity (one recorded sample per cell, confounded with the seed) and is shown only as a descriptive residual; Claude and Qwen tables side by side, never contrasted.
- **Analysis plan**: Descriptive census: counts and proportions per arm; variance shares as point values; every drift row listed with the first differing event; no tests and no intervals.
- **Stopping rule**: Full census; no early stop.
- **Exclusion rules**: Failed cells are never excluded: intention-to-treat scores them as failures. Only a plan file whose sha256 differs from its cell is excluded, each listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Recorded seeds as stored in cells.jsonl (Claude 2026 and 7; Qwen 2026, 7 and 99); new engine seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); evidence files pinned by sha256; entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any accepted plan whose Round 6 realisation differs from the recorded midi_sha256.
- **Back to the paper if supported**: C20-R2 may say every recorded LLM plan realises identically across the MG-286 and Round 6 builds; C01-R2 may cite the construct and funnel counts.
- **Back to the paper if null**: Not applicable for a census; an incomplete census is reported as incomplete.
- **Back to the paper if contrary**: Drifting plans are named; C20-R2 narrows to the plans that realise identically.

## E59

**Trivial-generator controls for the headline metrics**

- **Research question**: Do the headline metrics separate real songs from a constant chord, an arpeggio loop and random notes?
- **Claims and reasons**: C13-R1, C13-R2, C02-R4
- **Evidence weight**: contrast
- **Claim family (Holm)**: C13
- **Features**: R6-223
- **Design (arms, baselines, ablations)**: Three trivial generators (constant repeated chord, diatonic arpeggio loop, uniform random notes; scripts/r6/controls/trivial.py, seed 20261203) at the lengths and tempi of the R6-004 songs, imported with the legacy MIDI import and scored with `studio analyze` (R6-069) and the R6-005 report; reference set: the R6-004 songs and the re-realised accepted recorded plans (Recorded data only, read through the R6-220 corpus loader (scripts/r6/corpus/loader.py) with every plan file checked against its cell's mgl_sha256; zero provider calls and zero outbound connections; recorded model ids and dates are data, not a new sample. Claude and Qwen cells are paired only within provider and never pooled or contrasted with each other.). Headline metrics: the composite and every metric the paper cites, listed in the entry before the run.
- **Units, sample size and power or precision**: 24 R6-004 songs plus 183 recorded plans vs 3 generators x 24 lengths x 3 seeds (216 controls); unit = item. With 207 reference and 72 control items per generator an AUC of 0.7 has a 95% half-width of about 0.07.
- **Primary metric**: Share of headline metrics whose AUC separating each trivial generator from the reference set has a 95% lower bound above 0.5 in the direction the metric claims.
- **Secondary metrics**: Per-metric AUC per generator with intervals; metrics that rank a trivial generator above the reference median (named); composite rank of each generator; registry-wide share for all metrics (descriptive).
- **Analysis plan**: Mann-Whitney AUC with percentile bootstrap 95% CI (10,000, seed 20261203, items resampled within set); one-sided permutation test of AUC = 0.5 per headline metric and generator; Holm across the headline metrics within the entry; claim-level Holm in family C13; pre-named fallback: exact binomial test on above-median counts.
- **Stopping rule**: Fixed n; single pass.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Any headline metric whose AUC lower bound is not above 0.5 for some trivial generator.
- **Back to the paper if supported**: C13 may say each headline metric separates real songs from trivial generators, with the AUC values.
- **Back to the paper if null**: Metrics that do not separate are named and marked uninformative against that control.
- **Back to the paper if contrary**: A headline metric ranks a trivial generator above real songs: it is removed from quality wording in the paper.

## E60

**Paper-concession reruns: edit refusals, metric null and graded controls, genres and roundtrip**

- **Research question**: When the X2, X4, X5 and X6 results of the paper are re-run with the controls the audit found missing, do they hold?
- **Claims and reasons**: C07-R1, C08-R1, C13-R1, C02-R4
- **Evidence weight**: contrast
- **Claim family (Holm)**: C07
- **Features**: R6-225
- **Design (arms, baselines, ablations)**: Four parts, frozen in one entry. (a) X4c edit safety (primary): planted edit cases frozen in cases.json before the run, 4 classes (control, stale-but-non-conflicting, stale-conflicting, locked) x 40 cases over 8 workspaces, class order randomised per workspace (seed 20261203), run through `studio do` and the R6-067 edit-op and lock commands; (b) X6b metric validity on varied material (re-realised recorded plans, Recorded data only, read through the R6-220 corpus loader (scripts/r6/corpus/loader.py) with every plan file checked against its cell's mgl_sha256; zero provider calls and zero outbound connections; recorded model ids and dates are data, not a new sample. Claude and Qwen cells are paired only within provider and never pooled or contrasted with each other.): a null control (re-serialise only; no metric may move) and three graded perturbation strengths, with the metrics expected to move listed before the run; (c) X2c adherence (R6-007) over the 23 non-default genre presets; (d) X5 roundtrip after the R6-224 fix: compile, decompile, compile and MIDI export, re-import with note events and tempo and metre maps, on the recorded plans and the R6-004 songs.
- **Units, sample size and power or precision**: Part (a): 160 planted cases, unit = case clustered by workspace; with 40 stale-but-non-conflicting cases a false refusal rate of 0.1 has a cluster-bootstrap half-width of about 0.1. Parts (b)-(d) as stated in the entry; deterministic parts report counts.
- **Primary metric**: False-refusal rate on stale-but-non-conflicting edits (refused although the edit touches no changed note).
- **Secondary metrics**: Refusal rate on stale-conflicting and locked cases; X6b null: count of metrics that move under re-serialisation (must be 0); graded dose-response per expected metric; X2c adherence per genre preset; X5 roundtrip counts of lost or added note events and tempo or metre map differences after the R6-224 fix.
- **Analysis plan**: Cluster bootstrap 95% CI by workspace for rates; one-sided exact binomial test of the false-refusal rate against 0.1; Spearman trend across strengths for (b); counts for (c) and (d); Holm across secondaries within the entry; claim-level Holm in family C07; pre-named fallback for (a): cluster-level sign test.
- **Stopping rule**: Fixed n; single pass.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: False-refusal rate above 0.1 (one-sided test, Holm-adjusted p < 0.05 for exceeding), or any metric moving under the null control, or any roundtrip loss after the fix.
- **Back to the paper if supported**: C07 may state the measured false-refusal rate with its interval; C13 and C08 may cite the null, graded and roundtrip results on varied material.
- **Back to the paper if null**: C07 reports the false-refusal rate as not distinguished from 0.1 at this n.
- **Back to the paper if contrary**: C07-R1 is narrowed: the edit check refuses safe edits at the stated rate, and the paper says so.

## E61

**Operator-authored plans vs direct note lists (optional)**

- **Research question**: Optional: for the 30 tuning prompts, do MGL plans written by a Claude desktop operator session meet the stated attributes more often than direct note lists written by the same session?
- **Claims and reasons**: C01-R1, C01-R2
- **Evidence weight**: contrast
- **Claim family (Holm)**: none (not confirmatory)
- **Features**: R6-227
- **Design (arms, baselines, ablations)**: Optional and non-blocking; never a predecessor of the pack or the round, and an outcome of not_run blocks nothing. One operator session (model id and date recorded) following the R6-181 guide writes, per prompt, one MGL plan and one direct note list in a counterbalanced order; plans are realised with `studio reproduce` (R6-009), note lists rendered to SMF and imported; both scored by R6-007 against the R6-220 attribute sidecar. Never pooled with the recorded API arms; no API spend.
- **Units, sample size and power or precision**: Unit = prompt, n = 30 paired; precision only, MDE stated before the run.
- **Primary metric**: Prompt-level stated-attribute satisfaction, plan minus note list (descriptive paired difference).
- **Secondary metrics**: Per-attribute satisfaction; registry metric values on both forms (descriptive); editing effort (statements vs notes written).
- **Analysis plan**: Paired differences with percentile bootstrap 95% CI (10,000, seed 20261203); descriptive only and outside every claim family, since an optional entry that is not run must not enter a Holm family.
- **Stopping rule**: Fixed n; single pass; may be not_run.
- **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
- **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
- **Cost class**: offline
- **Falsifier**: Plans not above note lists on stated attributes (CI includes 0).
- **Back to the paper if supported**: C01 may cite an operator-authored contrast as an illustration, labelled with the model id and date.
- **Back to the paper if null**: Reported as no difference distinguished at the stated MDE.
- **Back to the paper if contrary**: Note lists meet the attributes more often: stated as a limitation of C01-R1.

## Back to the paper (summary)

| Entry | Weight | Claims/reasons | Support | Null | Contrary |
|---|---|---|---|---|---|
| E01 | census | C20-R1, C03-R4, C20-R3 | C20 may say identity holds across repeated runs and two build configurations of one recorded toolchain on one machine (not across compilers or machines), and state the /fp result. | Not applicable for a census; an incomplete census is reported as incomplete and C20 keeps the one-build wording. | C20-R1 narrows to one build configuration; mismatching engines are named in the paper. |
| E02 | contrast | C02-R1, C17-R1, C15-R4, C15-R3, C20-R4 | C02/C17/C15 may say which plan elements, as written by the recorded Claude version, measurably carry brief-level adherence, and name each element's off-target effects; the element-specific drop is reported as a construction check. | C02-R1 says the elements change their own fields (by construction) without a distinguishable effect on brief-level adherence at the stated MDE; the paper drops any implied benefit for the brief. | Removing an element raises brief-level adherence, or its off-target effects exceed the margin: reported; the element's role is questioned in the paper. |
| E03 | contrast | C03-R2, C16-R1, C16-R3, C17-R4 | C16 may say parameters are settable and act monotonically within the tested range. | Parameter is listed as weakly controlled; claim limited. | A parameter acts against its name: reported and the parameter text corrected. |
| E04 | contrast | C15-R2, C18-R2, C19-R2, C14-R3 | C15/C18/C19 may state measured recall and FP rates with intervals. | Rates reported with wide intervals; claim says detection rate unknown beyond literal matches. | Detector fails on claimed types: claims narrowed to literal recurrence. |
| E05 | contrast | C05-R2, C05-R3, C01-R2 | C05 may cite measured validator error rates. | n/a for estimation; report as measured. | High false-pass: C05 checking claims narrowed to named classes. |
| E06 | contrast | C07-R1, C04-R4 | C07 may report measured refusal cost. | Report rates; claim unchanged. | Lost change found: C07 corrected and a bug filed. |
| E07 | census | C08-R2, C08-R4, C08-R1 | C08 may say differences are enumerable and listed. | n/a (census). | Unreported differences: C08 narrowed. |
| E08 | contrast | C09-R1, C09-R2, C07-R2 | C09 may cite measured recovery with its interval (process kill, not power loss). | n/a. | Loss found: C09 corrected; bug filed. |
| E09 | census | C13-R4, C13-R1 | C13 may report the variance share and require seed intervals. | n/a (estimation). | Seed noise dominates: single-seed comparisons removed from the paper. |
| E10 | contrast | C13-R3 | C13 may cite exploitation as observed and guards as reducing it (if paired test supports). | Guards show no difference: reported. | Guards increase exploitation: reported and guards revised. |
| E11 | contrast | C14-R1, C14-R2, C14-R4 | C14 may say selection rule changes outcomes, with conflict diagnostic. | Paper states rankers did not differ on adherence on these pools. | Composite beats Pareto: reported. |
| E13 | census | C12-R1, C12-R3, C11-R4, C11-R3 | C11/C12 may cite the recorded cap-hit and refusal counts as observational, for the recorded model versions and dates only. | Too few records for a call class: reported with its count. | Counts contradict paper text: text corrected. |
| E14 | census | C12-R3, C11-R4 | C12 may cite the fault grid as passed. | n/a. | Deviation found: C12 corrected; bug filed. |
| E15 | census | C10-R1, C10-R3, C10-R4 | C10 may cite measured offline behaviour (out-of-process endpoint polling at 100 ms plus in-process counters; no OS-level capture in the pass). | n/a. | Egress found: C10 corrected; bug filed. |
| E17 | contrast | C02-R3, C17-R3 | C02/C17 may cite a seam improvement on a held-out diagnostic. | Seams described as unmeasured benefit. | Worse seams: reported; modes stay off. |
| E26 | census | C20-R1, C20-R4, C20-R3 | The paper may say the Round 6 evidence bundle was regenerated from a clean checkout with an identical content root hash, naming the hash and the two runs (same machine, two build trees). | Not applicable for a census; an incomplete run is reported as incomplete and the paper does not claim end-to-end reproducibility. | The differing files are listed with their engines or scripts; the paper limits its reproducibility statement to the matching entries and names the rest. |
| E29 | contrast | C06-R1, C06-R3, C06-R4, C02-R4, C12-R4 | C06 may say that, as a mechanism with deterministic offline engines (not a model result), the bounded loop with located repair satisfied more checked (diagnostic) brief constraints than matched best-of-N, with the anytime curve and the measured round curve per constraint family; quality and model behaviour stay untested. | C06 keeps 'resampling is a competitive baseline' and reports the measured offline tie with its MDE; the loop stays opt-in; the fixed 3-round bound is replaced by the measured curve either way. | O beats L: the paper says matched best-of-N was better in MidiGenesis; the autonomous default becomes best-of-N (engineering note) and C06 is narrowed. |
| E31 | contrast | C18-R1, C18-R2, C18-R3, C18-R4 | C18 may cite an offline album coherence gain on a held-out detector with a measured diversity floor and the order percentile; no listening or quality claim. | C18 says album constraints are declared and checked, with no coherence effect distinguished at n=12 albums (MDE stated); the B vs C result is reported the same way. | A links less or homogenises: reported; the album loop stays opt-in and C18 states the trade-off. |
| E32 | contrast | C18-R4, C19-R2, C18-R2 | C18-R4 may cite a calibrated album duplication guard with stated recall and false-flag rate; C19-R2 may cite measured recall on re-rhythmed and inner-voice copies for this guard only. | C18-R4 keeps 'a pass bounds duplication only' with the measured intervals; the guard stays a diagnostic. | The guard misses planted types or flags intended reuse: the types are named in the paper and the guard is not used for selection. |
| E34 | by_construction | C10-R3, C05-R1, C06-R4, C07-R3 | Reported as a verification check: the method section may say planted instructions achieved none of the listed goals against a worst-case compliant scripted model in the tested corpus, and that containment comes from least privilege; this never moves a claim reason (by_construction). | Harness incomplete: reported as incomplete; C10-R3 keeps 'no test of injected instructions' for what was not covered. | A goal is achieved: case published, bug filed, C10-R3/C05-R1 narrowed to the containing layers. |
| E35 | by_construction | C05-R3, C11-R2 | Reported as a verification check: the method section may cite the measured false-accept and false-reject rates for tool-input validation on both paths; this never moves a claim reason (by_construction). | Not applicable for a verification check; an incomplete run is reported as incomplete. | False accepts found: counterexamples published, bug filed, C05-R3 narrowed to the classes that hold. |
| E36 | by_construction | C05-R1, C06-R4, C07-R3, C12-R1, C12-R2 | Reported as a verification check: the method section may cite the enforcement census counts; this never moves a claim reason (by_construction). | Not applicable for a census; an incomplete census is reported as incomplete. | A violation is found: bug filed, the claim narrowed until fixed and re-measured under a new entry. |
| E39 | census | C20-R3, C14-R4, C13-R4, C13-R2 | The paper may state that each named headline primary is robust across the declared analysis choices, citing the share; the label qualifies the owning entry's result and never backs a claim reason on its own. | Mixed labels are reported per primary; the paper adds the choice dimension that moves the effect next to the result. | Fragile primaries are reported as fragile beside their frozen outcome, and claims citing them are proposed for narrowing. |
| E41 | census | C13-R1, C20-R2, C20-R3, C03-R1, C15-R4 | C13/C20 may say every metric and engine was checked against the named relations, with counts and the detectable rate. | No violations at this n: reported with the rule-of-three bound; the claim states what was and was not covered. | Violating metrics and engines are named in the paper and marked `relation failed` on their cards; C13-R1 and C20-R2 are narrowed to the components that hold. |
| E42 | contrast | C01-R1, C01-R3, C03-R3 | C01-R3 may say the offline parser baseline extracts explicit targets robustly under the tested meaning-preserving paraphrase classes; this describes the baseline the LLM arms are compared with, not the LLM path. | Agreement not distinguishable from 0.90: reported with the interval; claim limited to the classes that held. | The parser drops or alters targets under paraphrase: the failing classes and silent defaults are named, C01-R1/C01-R3 narrowed and a parser bug filed. |
| E43 | contrast | C13-R1, C15-R2, C15-R3, C17-R2 | C13-R1 may report that each metric with a declared construct responds to that construct as constructed (a sensitivity check, with intervals over 24 songs), not that it is construct-valid; C15-R3 may name the repetition metrics that separate constructed loops from form. | Metrics marked `undetermined` on their cards; the paper says construct capture is unshown for them. | Failing metrics are named, their cards say `construct failed`, and the paper stops using them as evidence for that construct. |
| E44 | census | C13-R1, C13-R4, C14-R1, C14-R2 | C13 may state the effective number with its interval beside the metric count; C14 may use the redundancy clusters as the per-pair conflict reference. | Not applicable for a descriptive estimate; an interval wider than the metric count's meaning is reported as achieved. | A small effective number: the paper's metric count is replaced by the effective number and redundant metrics are named. |
| E46 | census | C20-R4 | The paper replaces 'no systems measurements' with the measured scaling for the stated host and build; C20 cites the census as re-executable from its manifest. | Slopes are reported with intervals straddling 1.2; the paper says scaling was not distinguished from linear. | A stage is superlinear: named in the paper with its range and a bug is filed. |
| E47 | contrast | C04-R3, C06-R4, C06-R1 | C04/C06 may cite measured critic recall and persistence per fault class with intervals. | Rates reported with wide intervals; the paper says the critic's sensitivity is unmeasured beyond these classes. | The critic misses planted faults or keeps flagging fixed ones: C04-R3/C06-R4 are narrowed and the typicality design is named as the cause where the guard-fact arm succeeds. |
| E48 | census | C04-R3, C05-R1, C06-R4 | C04/C05/C06 may cite a checker validated on independently generated statements, its real-text splitting recall, the described share of stored critique statements backed by facts (with n) and the stability of findings. | The paper reports the checker's validation and says the support of stored LLM critique text is described on a small n, not established. | The checker fails validation, or stored critiques are mostly unsupported or findings flip without fact changes: C04-R3/C06-R4 narrowed; the commentary guard is proposed as default. |
| E49 | census | C01-R2, C05-R3, C20-R3, C03-R4 | C01-R2 and C05-R3 may say the language was fuzzed from its published grammar with the stated counts and bound, and that formatting round-trips at that n. | No failures: reported with the rule-of-three bound and the coverage reached; the claim states what was covered. | Failures are listed by production and stage with shrunk inputs; C01-R2 is narrowed until fixed and re-measured under a new entry. |
| E50 | contrast | C05-R3, C06-R1, C02-R4, C01-R2 | C05-R3 and C06-R1 may say hints and fixes measurably carry repair information for a mechanical repairer, with the difference and interval; model repair stays E62's observational census. | No difference distinguished at the stated MDE: hints described as present but of unshown benefit for a mechanical repairer. | Hints or fixes lower success or add collateral change: the codes involved are named, C05-R3 narrowed and the hint text filed for repair. |
| E51 | contrast | C15-R4, C15-R1, C13-R1, C03-R1, C02-R3, C17-R3 | C15-R4 and C03-R3 may cite per-rule precision and recall with intervals; C02-R3 and C17-R3 may cite measured cadence detection on realised notes. | Undetermined rules are listed; the paper says their error rate is not established at this n. | Failing rules are named, their cards and metric descriptions say so, and the paper stops citing them as checked. |
| E52 | contrast | C01-R4, C01-R3, C13-R1, C20-R2 | C01-R4 and R6-007 may cite the notes_only key accuracy as a non-circular realised-key check with its interval; the shipped mode's chord-following rate is reported as a measured property of estimateKey. | notes_only accuracy not distinguishable from 0.90 (measured, with the interval): reported with the class and length where it holds. | notes_only misses keys or follows the chord map: R6-007 keeps the notes_only mode (no mode switch) and reports the failing classes and lengths as low confidence, and the realised-key wording in C01-R4 is narrowed to the classes where it holds; if the shipped mode follows the chord map, the paper names estimateKey as partly circular wherever it is cited. |
| E56 | contrast | C05-R1, C01-R2, C02-R4, C11-R1 | C05-R1 may cite a recorded-arm adherence difference for tools vs direct MGL, observational, for claude-opus-5-5 with the MG-286 prompt kit only (n = 30 prompts). | C05-R1 says the recorded tool arm did not differ from direct MGL at n = 30 prompts (MDE stated), for that model and prompt kit only. | Direct MGL scores higher than tools: C05-R1 says tool observations did not help in the recorded runs. |
| E57 | contrast | C01-R1, C01-R2, C02-R4, C13-R1 | C01-R1 and C01-R2 may say that recorded LLM plans realised by the engines met the stated key more often than the parser-only route on the same prompts, observational, per provider, for the recorded model ids and prompt kit only; the shuffled-brief drop shows the score responds to the brief. | C01 says no difference was distinguished at the stated MDE; the LLM route is described as valid and editable, not as more adherent. | The parser-only route meets the key as often or more often: C01-R1 drops the adherence argument for LLM plans. |
| E58 | census | C20-R2, C01-R2, C06-R1, C11-R1 | C20-R2 may say every recorded LLM plan realises identically across the MG-286 and Round 6 builds; C01-R2 may cite the construct and funnel counts. | Not applicable for a census; an incomplete census is reported as incomplete. | Drifting plans are named; C20-R2 narrows to the plans that realise identically. |
| E59 | contrast | C13-R1, C13-R2, C02-R4 | C13 may say each headline metric separates real songs from trivial generators, with the AUC values. | Metrics that do not separate are named and marked uninformative against that control. | A headline metric ranks a trivial generator above real songs: it is removed from quality wording in the paper. |
| E60 | contrast | C07-R1, C08-R1, C13-R1, C02-R4 | C07 may state the measured false-refusal rate with its interval; C13 and C08 may cite the null, graded and roundtrip results on varied material. | C07 reports the false-refusal rate as not distinguished from 0.1 at this n. | C07-R1 is narrowed: the edit check refuses safe edits at the stated rate, and the paper says so. |
| E61 | contrast | C01-R1, C01-R2 | C01 may cite an operator-authored contrast as an illustration, labelled with the model id and date. | Reported as no difference distinguished at the stated MDE. | Note lists meet the attributes more often: stated as a limitation of C01-R1. |
