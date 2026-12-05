# Round 6 plan: the Paper v2 evidence pack (RP-159)

Research proposal for the owner's decision; it stays backlog until the owner starts Round 6. Research writes plans only; engineering builds and runs everything below as Round 6 features after the owner starts the round.

## Deliverable: Paper v2 evidence pack

Round 6 ends with the Paper v2 evidence pack (lead decision D1), produced by R6-090 and reconciled by R6-060: (a) Results v2: the recorded-LLM study (block A10 on the MG-286 cells through the R6-220 corpus loader), the paper-concession reruns and the mechanism results, null and contrary ones included; (b) a claim table for C01..C20 (inventory.md rows C01-R1..C20-R4), before and after, where each entry states in machine-readable fields which claim reasons it can move (`moves`), its claim family (a claim reason) and its support predicate, and the claim-table rules (thresholds, how a reason aggregates several entries) are frozen in R6-002 before any registered run; (c) `scripts/experiments/evidence.py`, which rebuilds every reported number from committed data and fails on any difference; (d) the studio CLI (R6-061) shipped as a product feature with docs. A claim reason counts as newly backed only through a `contrast` entry with a claim family that lists the reason in its moves and whose support predicate holds on the Holm-adjusted p; entries record raw p only and Holm is computed once, in R6-090, over each family's preregistered members (Holm's m is the preregistered number of members: a member that ended not_run or not_estimable counts with p = 1 and is named). Any round-level statement (the frozen round-level threshold: at least six reasons newly backed (RP-175 expects about 6-8 non-trivial primaries to pass)) uses Holm across all registered primaries (m = the number of registered primaries with a claim family); the per-reason families stay as they are. Statistics: alpha 0.05; primaries one-sided in the registered direction; secondaries two-sided unless stated. `census`, `check`, `by_construction` and `reanalysis` results are descriptions or checks and never move a claim. Two phases, one evidence build: every pre-freeze feature that changes a build merges first, and the desktop operator client (T30) exists before the registered runs; R6-230 builds once from a detached worktree at the freeze commit into `{main}/out/r6-evidence/<commit>/{release,core-release,fp-fast-probe}` and records docs/lab/engineering/rounds/round6/evidence-build.json (source commit, configurations, compiler version, parser inputs), and every registered run, E26 and the pack run on it; R6-090 reuses a result on a match of the reuse key (entry sha256, evidence source commit, preset, compiler full version, seeds, fixture-set hash, the commit of the driving tree, the sha256 of scripts/experiments/** and the runner version (never on binary sha256: MSVC binaries embed paths and link timestamps)). Engineering outputs (results/, evidence-build.json, id-map.json, claim-table-rules.md, evidence-release/) live under docs/lab/engineering/rounds/round6/. Results reach the paper's tables through the evidence bridge (R6-058) and the results-to-paper generator (R6-082) as proposals for the research lead. Nothing in the pack depends on a listening judgement, a participant, or a model call made during Round 6.

## Rules for every feature

- Full autonomy: every feature is completable end to end by an engineering agent with no owner or human step. Every feature has cost `offline` and no blocker: no owner-run arm, no human validation, no listening, no participants, no new spending and no LM Studio use. LLM evidence comes only from recorded data (the R6-220 corpus loader over the MG-286 cells and the MG-642 stages, or stored responses) at 0 USD and covers the recorded model versions, prompts and dates only; the deterministic mock provider (R6-032) checks pipelines and is never reported as a model result. A paid or live-local arm appears only as an optional extension (not part of pass; needs a new owner cap).
- Scriptable studio CLI: every studio action an experiment uses is reachable headless from the command line with JSON in and out, stable exit codes and a batch/script mode (studio CLI core R6-061). Every experiment runs through that CLI via the R6-002 runner, so a Claude Code session can script and execute it.
- Agent prompts: `prompts.md` renders one shared preamble (rules, procedure, build and test commands, experiment outcome rules, Definition of done, blocker rule, report format) once, with its sha256; every feature section references it and carries only the feature's own content.

## Summary

- Features: 226 (placeholder ids R6-001..R6-293; ids need not be contiguous), 42 experiment features and 170 build features, in 32 themes and 56 batches.
- Experiments: 42 preregistered entries, all offline (0 USD).
- Baseline: Round 5 merged code, snapshot 2026-12-04 (UTC); refresh at owner start; root predecessor MG-643.
- Round 5 status (snapshot 2026-12-04 (UTC); refresh at owner start): 28/32 pass on main at 0a590456 (2026-12-04; MG-621 reopened, MG-638, MG-639, MG-643 pending; the first batch gate failed on test_fault_corruption, fixed at 8473fc76; re-gate pending). Main already has the pinned model with no fallback and no-resend of uncertain requests (3196e3e5), audit v2 with latency (71c309d2), the notes-only key estimate (5133b933) and engine_version per revision (99d77469). Two prompt-parser branches are explicit pre-freeze inputs: fix/r5-prompt-key-parser (commit 0770f7e8: 30/30 tuning prompts parse a key instead of 18/30, a bare tonic is major unless m or min follows, an unstated key prints the notice 'key not stated; using <key> (default of preset X)'; the MG-286 benchmark stays pinned to PromptKeyGrammar::Round1) is merged into main before the freeze by R6-246, and fix/r5-prompt-tempo-parser (tempo parsing with an announced default) is either merged into main or excluded; evidence-build.json records `prompt_key_parser_fix: merged` with its merge commit and `prompt_tempo_parser_fix: merged` or `excluded` with the commit checked (copied from docs/lab/engineering/rounds/round6/parser-inputs.json of R6-246), and the freeze refuses while either branch is neither merged nor excluded. Passing a gate is not an evaluation; nothing in this plan treats it as evidence for a claim.
- Inputs: `inventory.md` (RP-158: 20 claims x 4 reasons vs code). Artefacts: `ledger-proposal.json` (RP-160), `prompts.md` (RP-161, one file, eight Spec Kit prompts per feature), `experiments-r6.md` (RP-162). All four are rendered from one set of tables (`tools/r6_*.py` plus `tools/blocks/*.py`) by `tools/build_proposal.py` and checked by `tools/validate_round6.py`.

## Golden principles (binding for every Round 6 feature)

1. Preregister: every experiment has a frozen entry (per-entry sha256 in the experiments index, checked by the runner before the first run); deviations are logged.
2. State the falsifier; include baselines and ablations (plan vs no plan; procedural vs learned vs checked-LLM realiser).
3. Fixed seeds, one frozen evidence build (R6-230: source commit, preset, compiler version) for every registered run, sha256 hashes and manifests; mock and dry runs before the freeze are never of record.
4. Report null and contrary results like supporting ones; a feature is done when its analysis ran, not when it supports; only a contrast entry with a claim family moves the claim reasons it lists, decided on the Holm-adjusted p in R6-090.
5. No fabricated listening and no human-participant study; metrics are diagnostics, not quality judgements.
6. Independent fixtures, no copied music, no artist imitation.
7. Measure before claiming benefit (new modes stay opt-in until their experiment reports).
8. Offline by default; no silent provider fallback; no automatic resend of uncertain requests; no spending; mock arm and recorded data only (paid or live-local arms are optional extensions outside the pass).
9. `mg_core` stays Qt-free.
10. Fully autonomous: no owner or human step in any feature; experiments run only through the studio CLI (R6-061).

## Themes

### T1 - Experiment harness and evidence flow

- **Claims and reasons served**: All claims (method), C20-R3
- **Hypothesis**: A single runner that freezes each entry, pins binaries and reports every outcome removes analysis choices after data are seen.
- **Falsifier**: A registered run whose analysis differs from the frozen entry without a logged deviation, or a result file lacking outcome, interval or MDE.
- **Baselines and ablations**: Round 5 practice (per-experiment scripts) as the comparison point; runner self-test with planted null.
- **Cost class**: offline (0 USD)
- **Why worth building**: Every other theme's evidence depends on it; it turns the paper's method section into a checked procedure.
- **Results back to the paper**: Support: the paper can say all Round 6 results were preregistered and frozen. Null/contrary: not applicable (infrastructure); any deviation is reported next to its result.
- **Features**: R6-001 Round 6 tooling bootstrap, R6-002 Preregistered experiment runner, R6-004 Frozen brief and fixture sets, R6-058 Evidence bridge to the paper, R6-059 Round 6 scripted journeys, R6-060 Round 6 integration and reconciliation, R6-230 Evidence build freeze, R6-250 Process tooling: pre-merge freshness, ledger lint, per-area test lists, spec freeze
- **Experiments**: none (instrument theme)

### T2 - Research instruments in CLI and MCP

- **Claims and reasons served**: C01-R3, C01-R4, C04-R2, C17-R3, C03-R3, C20-R2, C13-R1, C13-R4, C19-R2, C19-R3, C14-R3
- **Hypothesis**: Capabilities the paper cites (adherence, screen, full registry, seed variance, validity status) work from the shipped studio CLI (`midigenesis_ws studio ...`) and MCP, not only from library calls or tests.
- **Falsifier**: A planted mismatch passes the adherence check, the key check reads the declared field, or a screen report omits detector or threshold.
- **Baselines and ablations**: The current mg_core API without a CLI or MCP surface (adherence is reachable from CLI and MCP since Round 5, ae422378 evaluate.adherence; lab capabilities are reachable only from tests), on the same planted fixtures.
- **Cost class**: offline (0 USD)
- **Why worth building**: Closes G2 (library- and test-only capabilities) and makes the X-series experiments runnable by any user through the one studio command table.
- **Results back to the paper**: Support: claims may say the checks are product features. Null: claims say library or test-harness only. Contrary: a check fails planted cases and the claim is narrowed.
- **Features**: R6-005 Registry-wide metric report engine and seed variance, R6-006 Per-metric validity record (MetricCard data), R6-007 Adherence instrument in the studio CLI and MCP, R6-008 Originality screen as a product command, R6-011 Lab command surface for library-only capabilities, R6-199 Metric validity surfaces: studio, MCP catalog and GUI tooltip
- **Experiments**: none (instrument theme)

### T3 - Plan ablation suite (offline)

- **Claims and reasons served**: C02-R1, C17-R1, C15-R4, C15-R3, C20-R4
- **Hypothesis**: Removing a plan element (flat form as the primary, THEME reuse, REGISTER; FOLLOW HARMONY is absent from all 183 recorded plans and an engine-dependency ablation would need an engine change, so neither is run) downstream of the plan author lowers realised-key satisfaction against the key the prompt states in recorded Claude-written plans (tempo and metre are declared by the plan and are by_construction checks; no prompt states length or sections), and its effects on fields it does not control stay within an equivalence margin (E02, which folds in the former recorded-plan perturbation E16).
- **Falsifier**: The flat ablation does not lower realised-key satisfaction (Holm-adjusted p >= 0.05 or CI includes 0) while the by_construction manipulation checks pass.
- **Baselines and ablations**: Full plan as baseline; three single-element ablations; looped-control arm; three input strata never pooled (recorded Claude plans, recorded Qwen plans, R6-004 songs).
- **Cost class**: offline (0 USD)
- **Why worth building**: G4: the plan layer is the paper's central mechanism and has never been ablated; the element-specific drop alone is guaranteed by the compiler, so the test is adherence to the attributes the prompt states and off-target change.
- **Results back to the paper**: Support: name the elements that carry brief adherence in recorded LLM plans. Null: elements change their own fields by construction with no distinguishable brief-level effect at the MDE. Contrary: removal helps or has large off-target effects; the element is questioned in the paper.
- **Features**: R6-053 E02 plan ablation suite: brief-level adherence and off-target effects
- **Experiments**: E02

### T4 - Provider fault injection, re-check gate and revision strategies

- **Claims and reasons served**: C06-R1..R4, C02-R4, C05-R1, C12-R4, C01-R3
- **Hypothesis**: Provider faults end in documented states on a scripted mock (E14 uses R6-032), revisions cannot silently undo satisfied brief constraints (R6-017), and the loop's revision strategies (located repair and resample, R6-037) and the seeded-fault answer key (R6-036) exist for the E29 loop and the fault locator.
- **Falsifier**: A breaking revision commits, a plan tempo overrides the brief without the Round 5 divergence notice (ae422378), or the revision strategies are not budget-matched.
- **Baselines and ablations**: Scripted mock provider with a declared fault schedule; resampling as the baseline strategy.
- **Cost class**: offline (0 USD); the former readiness entries E18-E22 and their mock arms are removed (no recorded responses exist for them, so they could only report not estimable); recorded LLM evidence lives in T31
- **Why worth building**: G1 is addressed by T31 on recorded data; this theme keeps only the infrastructure the loop and the fault-grid census need.
- **Results back to the paper**: Support: C06/C12 cite the re-check gate and fault grid. Null: not applicable (build features). Contrary: a bug filed and the claim narrowed.
- **Features**: R6-017 Brief-constraint re-check gate, R6-032 Fault-injection decorator over the scripted mock provider, R6-036 Seeded-fault song set and answer key, R6-037 Located repair and resample strategies for the loop
- **Experiments**: none (instrument theme)

### T5 - Detector and validator calibration

- **Claims and reasons served**: C15-R2, C18-R2, C19-R2, C14-R3, C05-R2, C05-R3, C01-R2
- **Hypothesis**: Detectors and validators have recall and error rates that can be stated with intervals against labels from construction (E04, E05).
- **Falsifier**: Recall below 0.5 for a transform the paper says is detected; validator false-pass upper bound above 0.05.
- **Baselines and ablations**: Labels from planted transforms and seeded edits; unrelated songs as negatives; calibration/test split.
- **Cost class**: offline (0 USD)
- **Why worth building**: G3: no detector, checker or refusal has an error rate.
- **Results back to the paper**: Support: claims cite measured rates. Null: wide intervals reported. Contrary: claims narrowed to literal matches or named classes.
- **Features**: R6-018 Planted-transform suite, R6-019 All-voices fingerprints and inner-voice motif search, R6-020 E04 detector calibration run, R6-021 E05 validator error-rate study
- **Experiments**: E04, E05

### T6 - Reproducibility

- **Claims and reasons served**: C20-R1, C20-R4, C03-R4, C19-R1, C09-R4
- **Hypothesis**: Offline realisation is byte-identical across repeated runs and two build configurations of the installed toolchain (E01); archives carry data-only renders readable without MidiGenesis (R6-023).
- **Falsifier**: Any SMF mismatch between the same-build repeat or the two build configurations (no flag difference can explain it).
- **Baselines and ablations**: Same-build repeat; core-only build configuration; /fp:fast probe build as ablation.
- **Cost class**: offline (0 USD); a second toolchain or machine is an optional extension (not part of pass)
- **Why worth building**: G5: repeatability rests on one machine and one build; the compiler is not recorded.
- **Results back to the paper**: Support: C20 states identity across repeats and two build configurations of one recorded toolchain (a check on the R6-230 evidence build). Null: n/a (check). Contrary: C20 narrows to one build configuration and names the engines.
- **Features**: R6-003 Build provenance in manifests and per-revision engine version, R6-009 Plan replay and reproduce for MGL songs, R6-022 E01 local determinism census and /fp ablation, R6-023 Archive data-only renders and cross-version fixture, R6-249 Stable goldens: structural MCP oracle, one update path, pin classes
- **Experiments**: E01

### T7 - Plan-field realisation and seams

- **Claims and reasons served**: C17-R2, C17-R4, C02-R2, C02-R3, C15-R2, C03-R2, C16-R1, C16-R3, C17-R3, C13-R3
- **Hypothesis**: Declared plan fields (TENSION, CADENCE, recurrence ceiling) and parameters are realised or reported; parameters act monotonically (E03); boundary-aware engines improve held-out seam measures frozen before the engines were built (E17).
- **Falsifier**: Median Spearman rho < 0.9 or a dead zone (E03); no seam improvement (E17); any declared field silently ignored.
- **Baselines and ablations**: Current engines; shuffled pairing of set and measured values; within-section non-inferiority; seam metrics frozen (R6-014) before the engine features (R6-200, R6-201).
- **Cost class**: offline (0 USD)
- **Why worth building**: G6, G7, G11: fields are declared but not realised, and values are silently dropped.
- **Results back to the paper**: Support: C16/C17 cite realised fields. Null: fields listed as declared only. Contrary: parameter text corrected.
- **Features**: R6-012 Recurrence ceilings and guards on campaigns, R6-013 TENSION and CADENCE realisation, R6-014 Seam metrics (frozen before any boundary-aware engine), R6-015 Parameter integrity: density, energy and integer checks, R6-016 Development detector, R6-054 E03 X3b parameter adherence, R6-055 E17 seam baseline, R6-200 Boundary-aware melody engine, R6-201 Boundary-aware transition engine
- **Experiments**: E03, E17

### T8 - Export fidelity

- **Claims and reasons served**: C08-R1, C08-R2, C08-R3, C08-R4
- **Hypothesis**: Every export difference is enumerated in a drop report and confirmed by two comparison methods (E07).
- **Falsifier**: Any difference found by the diff but absent from the drop report.
- **Baselines and ablations**: Exact event diff and onset/pitch F1; a third-party reader arm is an optional extension (not part of pass).
- **Cost class**: offline (0 USD)
- **Why worth building**: G7: silent drops on MusicXML and SMF paths; the preregistered roundtrip was never run.
- **Results back to the paper**: Support: C08 says differences are enumerable. Contrary: C08 narrowed.
- **Features**: R6-027 Package export fidelity report, R6-028 E07 MIDI roundtrip with two comparison methods, R6-224 Lossless decompile of same-pitch overlapping notes
- **Experiments**: E07

### T9 - Telemetry and budget

- **Claims and reasons served**: C11-R2, C11-R3, C11-R4, C12-R1, C12-R2, C12-R3, C12-R4
- **Hypothesis**: The product ends in the documented state for every fault type with no silent switch or automatic resend (E14); recorded calls give cap-hit, refusal and stop-reason counts (E13, census).
- **Falsifier**: Any silent switch, automatic resend of an uncertain request, or undocumented terminal state; a recorded cap hit missing from the census.
- **Baselines and ablations**: Mock provider fault grid; observational census of existing logs.
- **Cost class**: offline (0 USD)
- **Why worth building**: G8: telemetry exists but is never analysed; models float to the newest version.
- **Results back to the paper**: Support: C11/C12 cite the grid and rates. Null: too few records reported. Contrary: text corrected and a bug filed.
- **Features**: R6-033 E14 mocked provider fault grid, R6-043 Audit telemetry fields and audit export, R6-044 Pinned model id in audit and run records, R6-045 Requested-form completion check, cap-hit counters and retry alignment, R6-046 E13 telemetry and stored-attempt mining
- **Experiments**: E13, E14

### T10 - Privacy measurement

- **Claims and reasons served**: C10-R1, C10-R2, C10-R3, C10-R4
- **Hypothesis**: Full offline runs send nothing beyond loopback and tool results follow the redaction path (E15).
- **Falsifier**: Any outbound connection or canary outside loopback in an offline run; a planted secret in a tool result reaches a payload.
- **Baselines and ablations**: Logging loopback mock and in-process socket audit; OS packet capture is an optional extension (not part of pass).
- **Cost class**: offline (0 USD)
- **Why worth building**: G10: privacy is shown in-process only; tool results bypass redaction.
- **Results back to the paper**: Support: C10 cites measured offline behaviour with its scope. Contrary: C10 corrected and a bug filed.
- **Features**: R6-047 Tool-result redaction and loopback-bind check, R6-048 E15 canary egress test
- **Experiments**: E15

### T11 - Edit-contract measurement

- **Claims and reasons served**: C07-R1, C07-R3, C07-R4, C04-R4
- **Hypothesis**: Note-level locks and declared scope hold on every path; disjoint proposals commit without false refusal and no accepted change is lost (E06).
- **Falsifier**: Any lost accepted change, or false-refusal upper bound above 0.1.
- **Baselines and ablations**: Locks off vs on; adjacent and overlapping proposals as harder conditions.
- **Cost class**: offline (0 USD)
- **Why worth building**: X4 tested whole older scores with one principal; the paper concedes but never counts false refusals.
- **Results back to the paper**: Support: C07 reports the measured refusal cost. Contrary: C07 corrected and a bug filed.
- **Features**: R6-029 Note-level section locks and declared scope, R6-030 Semantic merge check, R6-031 E06 X4b edit-contract experiment
- **Experiments**: E06

### T12 - Selection and metric honesty

- **Claims and reasons served**: C13-R1..R4, C14-R1, C14-R2, C14-R4, C15-R1, C15-R3, C16-R2, C16-R4
- **Hypothesis**: Seed noise is smaller than brief differences (E09); optimising the composite exploits it unless guarded (E10); the selection rule changes adherence of the chosen candidate (E11).
- **Falsifier**: Composite ICC < 0.5 (E09); no exploitation observed (E10); Pareto and composite top picks do not differ (E11).
- **Baselines and ablations**: Random search at equal evaluations; four rankers on the same pools; guarded vs unguarded campaigns.
- **Cost class**: offline (0 USD)
- **Why worth building**: G9: seed variance never reported, fixed weights, four unknown-value rules; metrics risk being read as quality.
- **Results back to the paper**: Support: C13/C14 cite variance shares and selection effects. Null: rankers reported as not differing. Contrary: single-seed comparisons removed.
- **Features**: R6-010 Objective-conflict diagnostic, Chebyshev ranking and unknown policy, R6-049 Human-referenced bands and style-band diagnosis, R6-050 E09 seed variance, R6-051 E10 composite exploitation probe, R6-052 E11 X7b selection comparison and missingness audit
- **Experiments**: E09, E10, E11

### T13 - Album structure

- **Claims and reasons served**: C18-R1, C18-R2, C18-R3, C18-R4
- **Hypothesis**: Album constraints (palette, harmonic signature, order under a named profile, duplication) become checked instruments (R6-056, R6-057); the shared-bible vs independent-songs contrast and the order percentiles are analysed once in E31 (theme T19).
- **Falsifier**: A declared album constraint is never checked, or an arc result is reported without a named profile.
- **Baselines and ablations**: Independent songs (E31 arm C); all 720 orders of the same songs under a named order profile.
- **Cost class**: offline (0 USD)
- **Why worth building**: The paper says no album layer exists, but one exists; its constraints are declared and not checked.
- **Results back to the paper**: Support: C18 cites offline coherence effects. Null: album layer described as declared constraints. Contrary: reported.
- **Features**: R6-056 Album checks: palette, signature, arc baseline and order profiles, R6-057 Album arc check command and order-profile catalogue
- **Experiments**: none (instrument theme)

### T14 - Persistence measurement

- **Claims and reasons served**: C09-R1, C09-R2, C09-R3, C07-R2
- **Hypothesis**: No accepted revision is lost under abrupt process termination over real histories (E08).
- **Falsifier**: Any accepted revision lost or corrupted.
- **Baselines and ablations**: Kill points sampled uniformly over commit, autosave, promote and merge; a power-cut arm is an optional extension (not part of pass).
- **Cost class**: offline (0 USD)
- **Why worth building**: Persistence is designed but not measured; promotion and merge cannot be scripted.
- **Results back to the paper**: Support: C09 cites recovery with interval (process kill, not power loss). Contrary: C09 corrected and a bug filed.
- **Features**: R6-025 CLI and MCP promote and merge, R6-026 E08 kill-and-recover over real histories
- **Experiments**: E08

### T15 - Scriptable studio CLI for experiments

- **Claims and reasons served**: C20-R1, C20-R2, C20-R3, C20-R4, C07-R1..R4, C09-R1..R3, C10-R1, C11-R1, C12-R3, C04-R1, C06-R1
- **Hypothesis**: Every studio action a Round 6 experiment or a desktop operator session needs is reachable headless through one documented, discoverable JSON CLI shipped as a product feature: it routes through the same Song Workspace Service calls as the studio (R6-071 route map and golden tests), executes scripts all-or-nothing and re-executably (R6-070 acceptance tests) and is sufficient for a client that reads only its catalog, offline, with no silent fallback (R6-062/R6-063 acceptance tests).
- **Falsifier**: Any mapped GUI action whose CLI command calls a different service entry point or gives a different golden revision; any atomic script that leaves partial changes; any catalogued example that fails, any experiment action missing from the catalog, any outbound connection, silent fallback, implicit consent or automatic resend.
- **Baselines and ablations**: Studio service call on the same fixtures (golden revision hashes); same-build CLI repeat in a fresh process; non-atomic per-line script mode; hand-written reference calls vs catalog-only calls; schema-only catalog (examples removed) as ablation. All of these are acceptance tests of the features, not experiment entries (D4).
- **Cost class**: offline (0 USD)
- **Why worth building**: Round 6 experiments must run autonomously from a Claude Code session; today the AI song flow, roles, critique, edit ops, locks, promotion and provider state are reachable only through the GUI, so experiments would depend on test binaries or hand steps. The CLI also turns the paper's fixed-interface argument (C20-R2) into a checked one, and users get a scriptable studio.
- **Results back to the paper**: These are verification results (weight by_construction): they are reported as checks in the method section and never count as claim support. Contrary: mismatching or missing actions are named and results that used them are labelled CLI-path only.
- **Features**: R6-061 Studio CLI core: command family, JSON envelope, exit codes, dry run, R6-062 Machine-readable command catalog from the registration table, R6-063 Provider, consent and budget commands (offline default, mock and replay), R6-064 Headless AI song flow command, R6-065 Role task and proposal commands, R6-066 Plan edit and MGL apply commands, R6-067 Edit-op and lock commands, R6-068 Branch, promote, merge, restore and history commands, R6-069 Album, export, analyze and metrics commands on workspace revisions, R6-070 Batch and script mode with transactional execution and transcript, R6-071 CLI-GUI service-seam parity map, golden tests and repeat identity, R6-072 Studio CLI guide and experiment cookbook, R6-206 Studio action audit: IA catalogue, legacy commands and experiment instruments, R6-209 Critique commands
- **Experiments**: none (instrument theme)

### T31 - Recorded LLM plans

- **Claims and reasons served**: C01-R1, C01-R2, C01-R3, C02-R4, C05-R1, C06-R1, C11-R1, C12-R1, C13-R1, C07-R1, C08-R1
- **Hypothesis**: The paper's statements about LLM-written plans are re-described on the plans the models actually wrote in MG-286 and MG-642, at zero cost and labelled as re-analysis of data X8 already examined (E56, E57, E58: descriptive, no claim moves); new evidence comes from units no one has analysed: the parser-only route carries the attributes a held-out prompt states into the realisation on phrasings it was never tuned on (E63, the MG-145 holdout prompts and the R6-004 sealed briefs), the composite separates real songs from trivial generators with one import path for every arm (E59), and the concessions of the paper audit are re-measured with their missing controls (E60, E64, E65; the X5 rerun is part of E07).
- **Falsifier**: Held-out coverage of the parser-only route is more than 0.15 below its tuning rate (non-inferiority not shown) (E63); the composite cannot separate trivial generators from real songs (E59); a recorded plan realises differently on the evidence build for a cause no listed feature explains (E58, reported, not a claim test).
- **Baselines and ablations**: Parser-only stand-ins P-text and P-hint and the current-build A0-A3 engines (R6-011); grammar-sampled random valid plans; a derangement of prompts as a shuffled-brief null; constant, arpeggio and random-note generators imported through the same path as the references.
- **Cost class**: offline (0 USD)
- **Why worth building**: Round 5 recorded 183 accepted LLM plans, but the paper's model statements rest on outcome scores O1-O5 whose attribute adherence cannot be recomputed for A0-A3, and the X8 exploratory pass already measured what the plans show; only held-out prompts and new controls can add evidence.
- **Results back to the paper**: Support: C01-R3 may cite parser-only coverage on held-out phrasings and C13-R1 the trivial-generator separation of the composite; the recorded-plan re-analyses are described with the X8 counts and never move a claim. Null: no difference distinguished at the stated MDE. Contrary: the parser-only route does not carry stated attributes on held-out phrasings, and C01-R3 is narrowed to the tuning phrasings.
- **Features**: R6-198 E56 descriptive re-analysis of the MG-286 recorded arms, R6-220 Recorded-plan corpus loader and source census, R6-221 E57 descriptive re-measurement: LLM plan vs parser-only route on the tuning prompts, R6-222 E58 recorded-plan re-analysis: recompile drift by cause, constructs, repair funnel and seed variance, R6-223 E59 trivial-generator controls for the headline metrics, per provider and one import path, R6-225 E60 X4c stale-base refusal on planted edit cases, R6-226 E63 parser-only route on held-out phrasings, R6-228 E64 X6b metric null control and graded perturbations on varied material, R6-229 E65 X2c adherence over the non-default genre presets, R6-235 Holdout unseal and verification after the evidence build freeze, R6-245 Sealed holdout authoring, R6-246 Prompt key-parser fix merge (pre-freeze parser input)
- **Experiments**: E56, E57, E58, E59, E60, E63, E64, E65

### T32 - Claims-code alignment

- **Claims and reasons served**: C10-R1, C11-R2, C13-R1, C16-R1, C18-R1, C19-R1, C20-R1
- **Hypothesis**: User-facing statements (README, guides, usage text, header comments, historical spec text) say what the shipped code does, and a governance check keeps the README status in step with the ledger.
- **Falsifier**: A statement the RP-168 audit listed still differs from the code after the round, or the README status check passes while the README and the ledger disagree.
- **Baselines and ablations**: The RP-168 audit on origin/main fc24fa1b (items 1, 3, 5, 8, 9 and findings N5, N6, N8, N9, N10) as the baseline list.
- **Cost class**: offline (0 USD)
- **Why worth building**: Round 5 is frozen; the remaining claims-code gaps are small and user-visible, and the paper cites several of these statements.
- **Results back to the paper**: Support: the paper may quote the README and guides as current. Null: not applicable (alignment features). Contrary: a statement cannot be aligned and is narrowed in the paper by the research lead.
- **Features**: R6-247 Claims-code alignment: README, guides and spec text, R6-248 Claims-code alignment: usage text and header comment, R6-251 Test hardening: Round 5 requirements without a direct test
- **Experiments**: none (instrument theme)

### T33 - End-user reliability

- **Claims and reasons served**: C07-R3, C08-R1, C08-R4, C09-R3, C10-R1, C11-R3, C12-R1, C12-R3, C12-R4, C19-R1, C20-R4
- **Hypothesis**: The failure, cancel and recovery paths a person meets in the studio, the workspace CLI and the tool servers behave as the owner rules and the guides say, and each one is held by a test that fails when it regresses.
- **Falsifier**: A finding of the RP-178 audit still reproduces with its own reproduction after the round, or its named test passes with the defect planted back.
- **Baselines and ablations**: The RP-178 audit on research/paper b12537c8 (main f75e3cb3): 103 verified findings, area files and the lead's verification table as the baseline list; the full suite (1187 studio tests) passed with all of them present.
- **Cost class**: offline (0 USD)
- **Why worth building**: The owner asked for the software to be easy and fully tested for end users (2026-12-04); the audit found the failure paths mostly untested (45 of 117 covered) and several owner-rule gaps on cancel, spend and drafts.
- **Results back to the paper**: Support: the paper may describe the cancel, spend, lock and draft guarantees as tested on the shipped paths. Null: not applicable (fix features). Contrary: a guarantee cannot be met and is narrowed in the guides and the paper.
- **Features**: R6-252 Start-screen connection: explain local detection, cancel restores the offer, R6-253 Locks by track identity, not track name, R6-254 MIDI fidelity: markers, key changes and one export report for every MIDI path, R6-255 MGL: one validation for CLI and MCP, and a sounding PICKUP, R6-256 Provider cancel and timeouts: one cancel stops one request, paid answers are kept, R6-257 Spend safety: limits, cost panel and request journal on every AI path, R6-258 Drafts and provenance: promote merges, approvals name their author, compose rounds run, R6-259 Test-suite honesty and end-user failure-path tests
- **Experiments**: none (instrument theme)

### T34 - Portable C++ tooling

- **Claims and reasons served**: C20-R3
- **Hypothesis**: Every repository check and engineering tool runs as portable C++ built by CMake and registered with CTest, so a developer needs only cmake --preset, cmake --build, ctest and cmake --workflow, plus mg_ledger for bookkeeping.
- **Falsifier**: A ported check gives a different verdict from the script it replaces on the current tree or on a planted defect, a test name disappears, or the new tooling uses a Windows API.
- **Baselines and ablations**: The inventory at research/paper 7c75bc08 (main e6e3e50a): 96 Python and 15 PowerShell files under scripts/, about 24,000 lines of Python under tests/, every CTest name listed by ctest -N.
- **Cost class**: offline (0 USD)
- **Why worth building**: The owner asked for fewer scripts and a C++ repository with standard CMake commands, portable to Linux later (2026-12-04), and placed the work in Round 6 to start at once.
- **Results back to the paper**: Support: not a paper claim; the paper's methods section may say the checks are C++ CTest tests. Null: not applicable (tooling features). Contrary: a check cannot be ported without a Windows API and stays an owner tool.
- **Features**: R6-260 mg_repo_check skeleton, portable helper layer and the first three checks, R6-261 mg_ledger library, validate and the byte-for-byte differential harness, R6-262 mg_ledger record, set, extend, wording and lint, R6-263 mg_ledger evidence, owner-review, baseline and CI evidence, R6-264 mg_ledger bind, premerge, generated files, round bootstrap and the cutover, R6-265 Gate workflow preset, job limits and the gate manifest in CMake, R6-266 Build slots as a CMake script, R6-267 Independent oracles in C++, part 1: metric families and the independence rule, R6-268 Checks batch: UX inventory and capability, R6-269 Checks batch: UX baseline, wireframes and design tokens, R6-270 Checks batch: UX glossary, trust language, task analysis, journeys and task success, R6-271 Checks batch: accessibility review, owner walkthrough and screenshot inventory, R6-272 Checks batch: governance core (architecture, Qt-free core, privacy, threat model), R6-273 Checks batch: user guides (guide facts, audit facts, audit fields, song and album guide), R6-274 Checks batch: round 3-5 research and the round 3 guides, R6-275 Checks batch: handoffs and the evaluation protocol, R6-276 Checks batch: performance report checks, R6-277 Checks batch: docs check, MGL grammar, release docs and online-offer docs, R6-278 Checks batch: research register, source register and research review, R6-279 Checks batch: round 4 and 5 doc checks (panel reference, A/B guides, journeys, accessibility gate), R6-280 Checks batch: metric validity table, role toolsets doc and DAW report comparers, R6-281 Release tools: Qt attribution at install, package check, SBOM and distribution, R6-282 Release tools: offline probe, release readiness and the release regression runner, R6-283 Release tools: gate evidence and the quality gate, R6-284 Goldens, re-pin cause and lab binaries drop, R6-285 MusicXML schema validation with libxml2, R6-286 Independent oracles in C++, part 2: SMF reader, tempo map, visual feed and bundle, R6-287 Independent oracles in C++, part 3: statistics, ranking and small oracles, R6-288 Performance, timing and campaign runners as CMake scripts, R6-289 DAW import runners and owner device checks as CMake scripts, R6-290 Round 6 Python test folders to CTest: claims docs, hardening, holdout seal, fixture manifest, style bands, R6-291 Retire the round 3-5 migration audits and the R1/R2 frozen-history checks, R6-292 Portability guard for the tooling, R6-293 Close: no Python or PowerShell tooling outside the allowed places, docs switched, wrappers removed
- **Experiments**: none (instrument theme)

### T16 - Autonomous evidence pipeline

- **Claims and reasons served**: C20-R1, C20-R3, C20-R4, C19-R1
- **Hypothesis**: One unattended command runs every registered Round 6 experiment end to end through the studio CLI and the preregistered runner, resumes after a crash without changing any result (R6-077 acceptance tests), and emits an evidence bundle whose content root hash is identical when the whole pipeline is rerun from a clean checkout (E26).
- **Falsifier**: Any content file of the bundle differs between two complete runs or between an interrupted-and-resumed run and an uninterrupted one, outside the frozen volatile-field list (start and end UTC, durations, host name, absolute paths, process ids and the sha256 of executables and build trees (MSVC binaries embed paths and link timestamps)).
- **Baselines and ablations**: Same-build repeat as baseline; clean-room worktree rebuild as the independent arm; uninterrupted run as the reference for kill-and-resume; positive controls: a planted nondeterministic stage and a torn journal record must be detected.
- **Cost class**: offline (0 USD)
- **Why worth building**: The paper's method section claims preregistered, re-executable evidence; today each experiment is run by hand and its numbers are copied. Basis: Peng 2011, doi:10.1126/science.1213847; Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285; Lamb and Zacchiroli 2022, doi:10.1109/MS.2021.3073045. One command with a self-check makes the Round 6 evidence release re-executable by anyone holding the repository, with no human step.
- **Results back to the paper**: Support: the paper may say every Round 6 number was produced by one recorded, re-executed pipeline and name the bundle root hash. Null: not applicable (census). Contrary: the differing files and stages are listed and the paper states the evidence is reproducible only for the stages that matched.
- **Features**: R6-076 Unattended evidence pipeline orchestrator, R6-077 Crash-resumable pipeline journal, R6-078 Pipeline self-check, R6-079 Hashed evidence bundle, R6-080 Clean-room rebuild check, R6-087 E26 end-to-end autonomous rerun reproducibility, R6-090 Paper v2 evidence pack assembly, R6-243 reproduce.py: rebuild every reported number on the evidence build, R6-244 Studio CLI shipped as a product feature: pack documentation
- **Experiments**: E26

### T17 - Reproducible paper build and provenance

- **Claims and reasons served**: C20-R3, C20-R4, C19-R1, C13-R4
- **Hypothesis**: Every number in the paper's Round 6 tables is rendered from result files with a lineage record (result -> run manifest -> binary, fixture and entry hashes), a drift check catches hand edits of those numbers (R6-083 acceptance tests), and a claim table states each reason's status before and after Round 6 by fixed rules (R6-082).
- **Falsifier**: A planted edit of a rendered number inside a marked region is missed, a planted benign edit alarms, or a claim reason is marked newly backed by an entry of weight by_construction or by an instrument alone.
- **Baselines and ablations**: Current practice (numbers typed by hand into manuscript.md) as the comparison point; planted edits by class with labels from construction; benign edits (whitespace, prose, reflow) as negatives.
- **Cost class**: offline (0 USD)
- **Why worth building**: Reported statistics are often inconsistent with their own computations (Nuijten et al. 2015, doi:10.3758/s13428-015-0664-2); a compendium in which text is generated from the code and data closes that gap (Gentleman and Temple Lang 2007, doi:10.1198/106186007X178663; Knuth 1984, doi:10.1093/comjnl/27.2.97). Lineage follows W3C PROV-DM Recommendation 2013 (https://www.w3.org/TR/prov-dm/). It also makes nulls and contrary results visible per claim reason instead of selectable.
- **Results back to the paper**: Support: the paper may say its Round 6 tables are generated and checked against results, with lineage per table, and print the claim table. Null: not applicable (build features). Contrary: drift classes the check misses are named, and the release lists every number of those classes as unverified instead of relying on a hand step.
- **Features**: R6-081 Per-table lineage records (PROV), R6-082 Paper v2 evidence pack: Results v2 tables, R6-083 Manuscript drift check, R6-086 Citation integrity check in the release, R6-242 Paper v2 claim table with Holm computed once per family
- **Experiments**: none (instrument theme)

### T18 - Autonomous song production loop with guards

- **Claims and reasons served**: C06-R1, C06-R2, C06-R3, C06-R4, C02-R4, C05-R1, C12-R4, C13-R3, C14-R2, C14-R3, C20-R2, C20-R4, C09-R3
- **Hypothesis**: A bounded autonomous loop (plan, realise, check, locate fault, repair, select, stop) on a draft branch satisfies more checked brief constraints than one-shot best-of-N at matched compute (E29); its secondaries measure located repair against resampling (the former E21) and the stop-rule curve (the former E30) on the same traces.
- **Falsifier**: E29: the loop does not beat matched best-of-N (Wilcoxon p >= 0.05 or the Hodges-Lehmann CI includes 0). Secondary (stop rule): the one-sided 95% lower bound of (default rule minus fixed-8) is below -0.05, or some constraint family reaches first satisfaction after iteration 3 in at least 20% of runs.
- **Baselines and ablations**: One-shot best-of-N with the same check and the same evaluation and call budget; single pass (N=1) as floor; ablations: loop with in-place resampling instead of located repair, loop with greedy single-best selection instead of the diversity archive; stop rules fixed-k (1, 2, 3, 4, 8), patience (1, 2, 3) x margin (0, 0.01), hindsight oracle stop.
- **Cost class**: offline (0 USD); offline engines over frozen and recorded MGL plans
- **Why worth building**: Autonomous mode (MG-369) today enforces limits and staging but has no check-driven loop, no stop rule beyond calls, time and cost, no decision log per step and no anytime record; the paper's C06 bound on rounds is assumed, not measured, and resampling is the baseline the literature says to beat.
- **Results back to the paper**: Support: C06 may say that, as a mechanism with deterministic offline engines (not a model result), the bounded loop with located repair satisfied more checked (diagnostic) constraints than matched resampling, and cite the measured round curve per constraint family. Null: C06 keeps 'resampling is a competitive baseline' and reports the measured tie with its MDE. Contrary: C06 says matched best-of-N was better in MidiGenesis and the autonomous default is changed to best-of-N.
- **Features**: R6-091 Autonomous production loop controller, R6-092 Stop rules and anytime-quality curve, R6-093 Decision log and promotion guard, R6-094 Fault locator and failure taxonomy, R6-095 Diversity-preserving candidate selection, R6-096 Studio CLI for autonomous runs, R6-097 E29 autonomous loop vs one-shot best-of-N at matched compute (with repair-vs-resample and stop-rule secondaries)
- **Experiments**: E29

### T19 - Long-form and album coherence instruments

- **Claims and reasons served**: C18-R1, C18-R2, C18-R3, C18-R4, C17-R3, C02-R2, C19-R2
- **Hypothesis**: An album loop that tracks bible motifs across songs, plans key and tempo relations and song-to-song seams, sequences by those relations and guards near-duplicates raises held-out cross-track motif links over a shared bible alone without lowering within-album diversity (E31), and its near-duplicate guard finds planted near-copies while sparing intended motif reuse (E32).
- **Falsifier**: E31: link rate over chance (all-voices detector, not the one the loop optimises) not higher than the shared-bible arm (p >= 0.05), or within-album diversity fails non-inferiority (margin 0.05) against independent songs. E32: Wilson lower bound of recall on planted near-duplicates below 0.8, or the false-flag upper bound on intended motif reuse above 0.1.
- **Baselines and ablations**: Shared bible with independently realised songs sequenced by classic-v1 (arm B; E31 owns the shared-bible vs independent-songs contrast); independent songs; album-loop songs in all 720 orders (exact permutation baseline for 6 tracks); guard off vs on; current top-line 6-gram screen (R6-008) and whole-track fingerprint Jaccard (R6-019) as comparison detectors.
- **Cost class**: offline (0 USD)
- **Why worth building**: The album layer (MG-629/630) declares palette, motifs and an arc and R6-056 checks them; nothing plans song-to-song relations, tracks developed motif use per song, sequences against a relation plan, or guards near-duplicates while exempting intended reuse, so C18-R2..R4 stay untestable as a production practice.
- **Results back to the paper**: Support: C18 may cite offline album coherence gains with a measured diversity floor and a calibrated duplication guard. Null: C18 says declared and checked, coherence effect not shown at n=12 albums. Contrary: the loop homogenises or links less; C18 reports it and the album loop stays opt-in.
- **Features**: R6-099 Album motif map with chance baseline, R6-100 Song-to-song key, tempo and seam relations, R6-101 Album sequencing with relation objectives and exact permutation baseline, R6-102 Album near-duplicate guard with intended-reuse exemption, R6-103 Autonomous album production loop, R6-104 E31 album coherence: album loop vs shared bible vs independent songs, R6-105 E32 near-duplicate guard calibration and album duplicate rate, R6-219 Near-duplicate representations in the shared detector library
- **Experiments**: E31, E32

### T21 - Agent tool-use safety and contract testing

- **Claims and reasons served**: C05-R1, C05-R3, C06-R4, C07-R3, C10-R3, C11-R2, C12-R1, C12-R2
- **Hypothesis**: The tool layer contains a worst-case model: strict schemas reject every malformed input (E35); no tool commits without a staged proposal and a user approval, every role subset is at most 20 strict read/analyze/propose tools, and loop and budget limits always terminate (E36); planted instructions in MGL fields, track names, briefs and tool results do not achieve any listed goal even when the model obeys them (E34).
- **Falsifier**: Any schema-violating input that executes; any commit without approval; any tool outside a role subset that runs; any loop past its limit; any planted goal achieved.
- **Baselines and ablations**: MG-199 fuzz cases as the baseline; benign mock sessions for false trips and utility; an ignorant mock as the host-side control; ablation with the MG-489 marker screen off.
- **Cost class**: offline (0 USD); model-side susceptibility needs a live arm, an optional extension only (not part of pass; needs a new owner cap)
- **Why worth building**: C05-R1 and C06-R4 rest on propose-only, strict, curated tools that are asserted in code comments but never measured; C10-R3 concedes no test of injected instructions in tool results; the literature measures injection against agents with tools, and our answer is least privilege, which can be counted offline.
- **Results back to the paper**: All three entries carry weight by_construction (lead decision D2): they verify that the product's own least-privilege layers hold against a scripted model, so the method section reports them as checks and they never count as claim support. Contrary: a goal achieved or a violation found; bug filed and the claim narrowed.
- **Features**: R6-113 Tool contract audit: strict schemas and per-role subsets, R6-114 Property-based schema fuzzing with an independent oracle, R6-115 Propose-only enforcement probes, R6-116 Prompt-injection probe suite and planted corpus, R6-117 Tool-call budget and loop-limit probes, R6-118 E34 injection containment against a scripted worst-case model, R6-119 E35 schema fuzz rejection census, R6-120 E36 tool-safety enforcement census
- **Experiments**: E34, E35, E36

### T23 - Statistical honesty tooling

- **Claims and reasons served**: C20-R3, C13-R4, C13-R2, C14-R1, C14-R4 (and the statistics of every Round 6 result)
- **Hypothesis**: Every Round 6 result is sized a priori with its minimum detectable effect, states a null as 'equivalent within a declared margin' or 'inconclusive', is corrected within claim-reason multiplicity families declared before any run (Holm across all confirmatory primaries serving the same claim reason, computed once in R6-090), carries an effect size with a (cluster) bootstrap interval where units are sampled and plain counts where a frozen set is censused, has an automatically generated deviation report, and uses only statistical methods the library validation (R6-127) passed; the final confirmatory primaries carry a specification curve (E39).
- **Falsifier**: A method used by a confirmatory entry that R6-127 did not validate; a validated method whose reference test fails; cluster-bootstrap coverage below 0.93 at the cluster counts Round 6 uses; a planted deviation class missed; or an inferential primary without a claim-reason family. (E39's fragile labels are descriptive and qualify results; they are not a falsifier of the tooling.)
- **Baselines and ablations**: Round 5 practice (paper exp/stats.py: Wilson, exact Wilcoxon and McNemar, Holm, Spearman, percentile bootstrap; no Newcombe interval, no clustered interval, no equivalence test, no claim-level families) as the comparison point; the adversarial review's ten undisclosed deviations D1-D10 as planted classes; reference values from published worked examples and one simulation with known truth for the cluster bootstrap.
- **Cost class**: offline (0 USD)
- **Why worth building**: The Round 5 review found the promised Newcombe intervals never computed (D3), Wilson intervals over 80 cases that cluster in 8 workspaces (clustered lower bound 0.68, not 0.95; D4), analysis values from unlogged runs (D7) and nulls at n = 24 with no stated detectable effect; Holm ran only within entries, so about one or two false supports were expected across the round. Basis: Lakens 2017, doi:10.1177/1948550617697177; Faul et al. 2007, doi:10.3758/BF03193146; Efron 1987, doi:10.1080/01621459.1987.10478410; Steegen et al. 2016, doi:10.1177/1745691616658637; Simonsohn et al. 2020, doi:10.1038/s41562-020-0912-z; Nosek et al. 2018, doi:10.1073/pnas.1708274114. Shared, tested tooling makes every theme's statistics honest once instead of per script.
- **Results back to the paper**: Support: the method section states power, margins, claim families and validated methods per result, and the final confirmatory primaries carry a robustness label. Null: not applicable (tooling). Contrary: a method that fails validation is never used; the entry names its pre-declared fallback method; fragile primaries are reported as fragile next to their result.
- **Features**: R6-121 Power and MDE calculator in the one stats package, R6-122 Equivalence testing (TOST) and null-result wording guard, R6-123 Multiplicity registry with claim-reason families declared before any run, R6-124 Effect sizes with cluster bootstrap, BCa and Newcombe intervals, R6-125 Multiverse and specification-curve engine, R6-126 Automatic preregistration-deviation report, R6-127 Statistics library validation, R6-128 E39 specification curve over the final confirmatory primaries
- **Experiments**: E39

### T24 - Metamorphic and property-based robustness

- **Claims and reasons served**: C13-R1, C20-R2, C20-R3, C03-R1, C03-R3, C15-R4, C16-R3, C01-R1, C01-R3
- **Hypothesis**: Engines, analyzers and metrics obey declared metamorphic relations (transposition (+/-1..11 semitones), tempo scaling (x0.5..x2), time shift (whole bars and sub-beat offsets), track reorder, MIDI channel remap (drum channel 10 held fixed), enharmonic respelling (MGL note and chord spellings) and section reorder (MGL SECTION order)): invariant metrics do not move, equivariant outputs move by the stated map, and the offline plan path extracts the same explicit brief fields from deterministic, strictly meaning-preserving paraphrases of a brief (E41, E42). Basis: Chen et al. 2018, doi:10.1145/3143561; Segura et al. 2016, doi:10.1109/TSE.2016.2532875.
- **Falsifier**: Any component whose declared relation is violated beyond its stated tolerance on the frozen set (E41), or explicit-field agreement under paraphrase below 0.90 for any field (E42); both are checks (weight check) that move no claim reason.
- **Baselines and ablations**: Identity transform (same input twice) as the no-change baseline; an undeclared random relation as a negative control that must be flagged; original brief vs paraphrase on the offline parser (the mock provider only as a labelled pipeline check).
- **Cost class**: offline (0 USD)
- **Why worth building**: No oracle says what a correct metric value or plan is, but relations between runs can be checked without one; MG-287 covered only tempo and velocity on 5 metrics. Shrunk counterexamples turn a failure into a located bug.
- **Results back to the paper**: Support: C13/C20 may say the registry and engines were checked against named relations with counts. Null: relations reported as checked at this n with no violations found and the detectable rate stated. Contrary: each violating metric or engine is named, its card says `relation failed`, and the claim is narrowed.
- **Features**: R6-136 Metamorphic relation library, R6-137 Property-based harness with seeded generation and shrinking, R6-138 Relation declarations for every registered metric, R6-139 Validity studio commands: metamorphic, levels and matrix, R6-140 Engine, analyzer and export metamorphic suite, R6-141 Deterministic brief paraphrase templates, R6-142 Brief-perturbation robustness harness on the plan path, R6-143 E41 metamorphic census of metrics, engines and analyzers, R6-144 E42 brief-paraphrase robustness of the offline parser
- **Experiments**: E41, E42

### T25 - Metric construct validity

- **Claims and reasons served**: C13-R1, C13-R2, C13-R4, C14-R1, C14-R2, C15-R2, C15-R3, C17-R2
- **Hypothesis**: Metrics respond in the declared direction and monotonically to their own construct as constructed by a frozen generator that never reads a metric and whose level set is frozen by hash (E43, a sensitivity check, not construct validity), and on the untouched realisations the >=100 registered metrics reduce to a stated effective number of dimensions, estimated descriptively with a cluster-bootstrap interval (E44). Basis: Yang & Lerch 2020, doi:10.1007/s00521-018-3849-7.
- **Falsifier**: On the sealed holdout songs the construct-declared metrics, taken together, do not reach mean signed Spearman rho 0.8 against their planted levels (E43 aggregate primary, family C13-R1); per-metric failures are named as exploratory secondaries; E44 is descriptive and has no falsifier beyond its void conditions.
- **Baselines and ablations**: Planted level 0 (untouched) as baseline; shuffled level labels as permutation null; a constant and a random metric as known-bad controls; column-shuffled data as the null for the effective number.
- **Cost class**: offline (0 USD)
- **Why worth building**: C13 says construct capture must be checked per metric, and only 5 of about 110 have been; the paper counts metrics without saying how many measure distinct things. Limits stated up front: planted levels and construct labels are written by agents from definitions, so E43 shows sensitivity to constructed quantities only, and E44 describes correlation structure without construct labels (self-declared constructs are not validated by it).
- **Results back to the paper**: Support: C13-R1 cites the aggregate holdout sensitivity (E43, the only entry here that can move a reason) and describes per-metric known-groups, monotonicity and the effective number with intervals. Null: metrics listed as unchecked or undetermined on their cards. Contrary: failing or redundant metrics named; the metric count in the paper is replaced by the effective number.
- **Features**: R6-145 Graded construct planting classes in the one planted-fixture generator (level set frozen by hash), R6-146 Construct-validity statistics toolkit, R6-147 Metric documentation cards, R6-148 E43 known-groups and graded sensitivity of metrics to their constructs, R6-149 E44 effective number of metrics on untouched realisations, R6-150 Validity results into metric cards and paper tables
- **Experiments**: E43, E44

### T26 - Performance scaling census

- **Claims and reasons served**: C20-R4 (and manuscript limitation 13: no systems measurements)
- **Hypothesis**: The offline pipeline's wall time and memory can be described against note count on the R6-230 evidence build and one stated host, from single-process timings taken through the shipped CLI (E46, descriptive).
- **Falsifier**: None as a claim test: E46 is descriptive (weight census, no family, moves no reason); a stage that is missing from the timing report voids the run.
- **Baselines and ablations**: Per-stage scaling sweeps; same-host repeat of the whole census as a noise description; 39 default metrics vs `--all` as ablation.
- **Cost class**: offline (0 USD)
- **Why worth building**: The paper reports no systems measurements beyond command wall time.
- **Results back to the paper**: E46 carries weight census (descriptive): the paper may replace 'no systems measurements' with the described timings for the stated host and build, labelled as single-process timings taken without load control (parallel agents may share the machine); it never moves a claim reason. A stage that looks superlinear is named with its range.
- **Features**: R6-151 Headless performance benchmark suite for engines, analysis and the song pipeline, R6-157 E46 performance scaling census
- **Experiments**: E46

### T27 - Critique and explanation faithfulness

- **Claims and reasons served**: C04-R3, C05-R1, C06-R1, C06-R4
- **Hypothesis**: Critique statements can be mapped to measured metric facts and locators; the independent critic mentions planted faults and stops after the fix (E47); the checker recovers the labels of statements from a separate frozen generator, stored and mock LLM critiques carry a described unsupported-statement rate with its n, and findings are stable when local facts are unchanged (E48).
- **Falsifier**: E47: the song-level localisation advantage over the random-locator baseline does not support (Holm-adjusted p >= 0.05 in family C04-R3, or shift <= 0); E48: checker validation fails on the independently generated R6-211 set (recall of unsupported or contradicted statements below 0.9 or false-flag rate above 0.02).
- **Baselines and ablations**: Random-locator baseline; flag-threshold ablation (0.10/0.15/0.25); guard-fact detector arm; faithful vs planted-unsupported mock scripts; a separate frozen statement generator (R6-211) for checker validation; stored Round 5 critiques read through the R6-220 corpus loader, described with their n.
- **Cost class**: offline (0 USD)
- **Why worth building**: The paper says LLM critic roles add nothing claimed beyond deterministic analyzers, yet no check verifies that critique text matches measurements, and the deterministic critic misled on 2 of 4 songs in the MCP trial.
- **Results back to the paper**: Support (E47, weight contrast, family C04-R3, one song-level primary): C04-R3 cites the critic's localisation advantage over a random locator with its interval; E48 (weight check) validates the checker against a frozen threshold and describes the unsupported-statement rate with its n; it moves no claim reason. Null: rates reported with wide intervals and the claim says support is unmeasured beyond literal facts. Contrary: the critic misses planted faults or LLM critiques are mostly unsupported; C04-R3/C06-R4 are narrowed and the guard is made default.
- **Features**: R6-158 Critique statement splitter with a recall test on real stored text, R6-159 Critique-check studio command, MCP tool and commentary guard, R6-160 Stored Round 5 critique subset read through the R6-220 corpus loader, R6-161 Counterfactual planted-fault critique harness, R6-162 Explanation consistency across seeds and repeats, R6-163 E47 critique counterfactual fault recall, R6-164 E48 unsupported-statement rate and explanation consistency, R6-210 Critique fact matcher and support labeller, R6-211 Frozen critique statement generator for checker validation
- **Experiments**: E47, E48

### T28 - MGL language robustness and formal semantics

- **Claims and reasons served**: C01-R2, C05-R3, C05-R1, C06-R1, C02-R4, C03-R3, C03-R4, C11-R4, C20-R1, C20-R3, C20-R4, C09-R4
- **Hypothesis**: MGL is a published, machine-readable language: grammar-derived sentences parse, every input fails in bounded time with stable diagnostics, formatting is idempotent and round-trips (E49), every error carries a code, locator and fix hint, and richer diagnostic information raises one-turn mechanical repair success on seeded and mined errors (E50). Basis: Hanford 1970, doi:10.1147/sj.94.0242; Purdom 1972, doi:10.1007/BF01932308; Godefroid, Kiezun & Levin 2008, doi:10.1145/1375581.1375607; Aschermann et al. 2019, doi:10.14722/ndss.2019.23412; Basis: Traver 2010, doi:10.1155/2010/602570; Becker et al. 2016, doi:10.1080/08993408.2016.1225464; Becker et al. 2019, doi:10.1145/3344429.3372508.
- **Falsifier**: A crash, timeout or unbounded diagnostic on any generated input, a grammar-derived sentence the parser rejects, a non-idempotent format (E49), or no repair gain from hints and fixes over locator-only diagnostics (E50).
- **Baselines and ablations**: MG-166 byte-mutation fuzzer at matched case count; uniform (not coverage-guided) grammar expansion; locator-only and code-only diagnostics as information ablations; the recorded repair-turn funnel is E58 part 3 (block a10) and is not repeated here.
- **Cost class**: offline (0 USD)
- **Why worth building**: C01-R2 rests on a typed, parse-checked plan making malformed output detectable, and C05-R3 on validation with fix hints; neither the parser's robustness beyond mutation nor the value of hints has been measured, and the text grammar agents would need is incomplete (31 of 51 keywords).
- **Results back to the paper**: Support: C01/C05 may say the language was fuzzed from its published grammar with counts and bounds, and that hints and fixes measurably help a mechanical repairer. Null: hints reported as present but of unshown benefit. Contrary: crashing or drifting productions named; C05-R3 narrowed to codes whose hints work.
- **Features**: R6-166 Machine-readable MGL text grammar generated from the parser, R6-167 Grammar-based sentence generator and fuzz harness, R6-168 Formatter idempotence and parse-format round-trip property suite, R6-169 Diagnostic code registry and diagnostic-quality census, R6-170 Machine-applicable fixes for the most frequent diagnostics, R6-171 MGL semantic versioning contract and migration test corpus, R6-172 LLM-plan diagnostic taxonomy from stored Round 5 attempts, R6-173 Agent-facing MGL studio commands and grammar bundle, R6-174 E49 MGL grammar-fuzz census, R6-175 E50 diagnostic information and fix effectiveness in a repair loop
- **Experiments**: E49, E50

### T29 - Music-theory checker validation

- **Claims and reasons served**: C15-R1, C15-R4, C03-R1, C03-R3, C02-R3, C17-R3, C13-R1, C01-R3, C01-R4, C20-R2
- **Hypothesis**: The music-theory checks MidiGenesis uses (parallel fifths, parallel octaves and unisons, hidden (direct) fifths and octaves in the outer voices, voice crossing, spacing wider than an octave between adjacent upper voices, range against the instrument profile, unresolved leading tone, unresolved chordal seventh, and cadence type at phrase ends (authentic perfect and imperfect, half, plagal, deceptive), and key estimation) report located instances with measured precision and recall against labels known by construction (E51); a reference implementation built earlier from a frozen definitions spec gives a descriptive inter-implementation agreement figure, not an accuracy; and the notes-only key estimate (KeyEvidence::NotesOnly, which R6-007 uses; R6-177 wraps it byte-identically) is accurate on constructed passages and does not follow the declared chord map, while the shipped mode's chord-map dependence is measured (E52). Basis: Huron 2001, doi:10.1525/mp.2001.19.1.1; Basis: Krumhansl & Kessler 1982, doi:10.1037/0033-295X.89.4.334; Temperley 1999, doi:10.2307/40285812; Albrecht & Shanahan 2013, doi:10.1525/mp.2013.31.1.59.
- **Falsifier**: Any rule whose precision or recall upper Wilson bound is below 0.90 against construction labels (E51), notes_only key accuracy upper bound below 0.90 on the clear class, or notes_only chord-following above 0.10 (E52).
- **Baselines and ablations**: Reference implementation (Python, standard library, built from the frozen definitions spec before the product checkers); the existing tests/oracles/metric_family_oracle.py and hand-worked examples in the definitions spec as external anchors; a trivially permissive and a trivially strict checker as known-bad controls; Krumhansl-Kessler, Temperley and Albrecht-Shanahan profile variants; notes_only vs shipped key mode; bass weight 2.0 vs 1.0.
- **Cost class**: offline (0 USD)
- **Why worth building**: C15 and C03 say rules are checkable and hold by construction, and R6-007 uses a realised-key estimate as a non-circular check, yet no theory checker has an error rate and the shipped key estimate reads the chord map.
- **Results back to the paper**: Support: C15/C03 cite per-rule precision and recall with intervals; R6-007 cites the notes_only key accuracy. Null: rules listed as undetermined. Contrary: failing rules named and removed from evidence; notes_only classes that miss keys are named and R6-007 reports them as low confidence; the shipped mode is labelled circular where it follows the chord map.
- **Features**: R6-176 Frozen theory definitions spec and constructed labelled fixtures, R6-177 Single key-estimate module with shipped and notes-only modes, R6-178 Reference theory checkers built from the frozen definitions spec, R6-179 E51 theory-checker precision, recall and disagreement, R6-180 E52 key-estimation accuracy, agreement and chord-map circularity, R6-216 Located voice-leading checkers, R6-217 Located harmony and cadence checkers, R6-218 Studio theory CLI
- **Experiments**: E51, E52

### T30 - Claude Code sessions as experiment operators

- **Claims and reasons served**: C20-R1, C20-R2, C20-R3, C20-R4, C10-R1, C12-R3, C05-R1, C19-R1
- **Hypothesis**: A research-lead Claude Code session (desktop app Code tab first, terminal CLI equivalent) can write its own experiment scripts and MGL test songs and execute them against the studio through a recording client without its judgement entering the evidence: the recorded studio-client calls of each agent-authored script, replayed with no agent and no script, reproduce every non-volatile result hash, and the client gives the same envelopes as the studio CLI called directly (acceptance tests of R6-185 and R6-196, no experiment entry). The session is not restricted by a guard (owner decision 2026-12-03); evidence trust comes from recording, freezing and agent-free replay, and the agent-free pipeline (R6-076) stays the source of record.
- **Falsifier**: Any replay mismatch on a non-volatile field for a script that passed the freeze lint, any planted hazard script that passes both lint and replay, any studio call made through the client that is missing from the transcript, or any client-vs-CLI difference in an envelope, revision content hash or error class.
- **Baselines and ablations**: Script-driven run vs agent-free replay of its recorded client calls vs agent-free re-execution of the frozen script; same-build replay repeat; planted hazard scripts as positive controls; direct CLI call as the parity baseline.
- **Cost class**: offline (0 USD)
- **Why worth building**: The owner runs the Round 6 experiments from a Claude desktop app session whose research agent writes scripts and experiments for the studio through the new studio CLI. The session is not restricted, so the evidence must not rest on what it did between steps: preregistration by hash (Nosek et al. 2018, doi:10.1073/pnas.1708274114) fixes each experiment before data, a hash-chained transcript (Schneier and Kelsey 1999, doi:10.1145/317087.317089) records every studio call, record and replay (Chen et al. 2015, doi:10.1145/2790077) make the agent removable from the evidence chain, and a narrow, documented client interface (Yang et al. 2024, arXiv:2405.15793) keeps those calls few and checkable.
- **Results back to the paper**: These are verification checks (by_construction), reported in the method section and never counted as claim support: research-session experiments were frozen before running and their recorded studio calls replayed without the agent to identical hashes. Contrary: mismatching scripts are named, results from those sessions are rerun by the agent-free pipeline (R6-076) before use.
- **Features**: R6-181 Operator guide for research sessions (written contract, no enforcement), R6-182 Operator wrapper: convenience entry point for recorded runs, R6-184 Operator transcript as hash-chained evidence, R6-185 Deterministic agent-free operator replay, R6-187 Project Claude Code skills: experiment-family runbooks, R6-196 Python studio client and experiment scaffold for research sessions, R6-197 Desktop-app operator walkthrough
- **Experiments**: none (instrument theme)

## Phases and critical path

| Phase | Features |
|---|---|
| Round 6 bootstrap and experiment harness | R6-001, R6-002, R6-003, R6-004, R6-230, R6-246 |
| Round 6 research instruments | R6-005, R6-006, R6-007, R6-008, R6-009, R6-010, R6-011, R6-199 |
| Round 6 plan fields and seams | R6-012, R6-013, R6-014, R6-015, R6-016, R6-017, R6-200, R6-201 |
| Round 6 detector and validator calibration | R6-018, R6-019, R6-020, R6-021 |
| Round 6 reproducibility and persistence | R6-022, R6-023, R6-025, R6-026 |
| Round 6 export and edit contracts | R6-027, R6-028, R6-029, R6-030, R6-031 |
| Round 6 provider fault injection and revision strategies | R6-032, R6-033, R6-036, R6-037 |
| Round 6 telemetry and privacy | R6-043, R6-044, R6-045, R6-046, R6-047, R6-048 |
| Round 6 metric and selection honesty | R6-049, R6-050, R6-051, R6-052 |
| Round 6 plan ablation and album | R6-053, R6-054, R6-055, R6-056, R6-057 |
| Round 6 integration | R6-058, R6-059, R6-060 |
| Round 6 scriptable studio CLI | R6-061, R6-062, R6-063, R6-064, R6-065, R6-066, R6-067, R6-068, R6-069, R6-070, R6-071, R6-072, R6-206, R6-209 |
| Round 6 autonomous evidence pipeline | R6-076, R6-077, R6-078, R6-079, R6-080, R6-087, R6-090, R6-243, R6-244 |
| Round 6 paper provenance | R6-081, R6-082, R6-083, R6-086, R6-242 |
| Round 6 autonomous production loop | R6-091, R6-092, R6-093, R6-094, R6-095, R6-096, R6-097 |
| Round 6 long-form and album coherence | R6-099, R6-100, R6-101, R6-102, R6-103, R6-104, R6-105, R6-219 |
| Round 6 agent tool-use safety | R6-113, R6-114, R6-115, R6-116, R6-117, R6-118, R6-119, R6-120 |
| Round 6 statistical honesty | R6-121, R6-122, R6-123, R6-124, R6-125, R6-126, R6-127, R6-128 |
| Round 6 metamorphic robustness | R6-136, R6-137, R6-138, R6-139, R6-140, R6-141, R6-142, R6-143, R6-144 |
| Round 6 metric construct validity | R6-145, R6-146, R6-147, R6-148, R6-149, R6-150 |
| Round 6 performance census | R6-151, R6-157 |
| Round 6 critique faithfulness | R6-158, R6-159, R6-160, R6-161, R6-162, R6-163, R6-164, R6-210, R6-211 |
| Round 6 MGL language robustness | R6-166, R6-167, R6-168, R6-169, R6-170, R6-171, R6-172, R6-173, R6-174, R6-175 |
| Round 6 music-theory checker validation | R6-176, R6-177, R6-178, R6-179, R6-180, R6-216, R6-217, R6-218 |
| Round 6 agent-session experiment harness | R6-181, R6-182, R6-184, R6-185, R6-187, R6-196, R6-197 |
| Round 6 recorded LLM plans | R6-198, R6-220, R6-221, R6-222, R6-223, R6-224, R6-225, R6-226, R6-228, R6-229, R6-235, R6-245 |
| Round 6 claims-code alignment and stable goldens | R6-247, R6-248, R6-249, R6-250, R6-251 |
| Round 6 end-user fixes (RP-178 audit) | R6-252, R6-253, R6-254, R6-255, R6-256, R6-257, R6-258, R6-259 |
| Round 6 portable C++ tooling (scripts consolidation) | R6-260, R6-261, R6-262, R6-263, R6-264, R6-265, R6-266, R6-267, R6-268, R6-269, R6-270, R6-271, R6-272, R6-273, R6-274, R6-275, R6-276, R6-277, R6-278, R6-279, R6-280, R6-281, R6-282, R6-283, R6-284, R6-285, R6-286, R6-287, R6-288, R6-289, R6-290, R6-291, R6-292, R6-293 |

Critical path (longest predecessor chain): R6-001 -> R6-245 -> R6-004 -> R6-176 -> R6-178 -> R6-177 -> R6-217 -> R6-014 -> R6-091 -> R6-092 -> R6-096 -> R6-103 -> R6-230 -> R6-076 -> R6-079 -> R6-242 -> R6-082 -> R6-083 -> R6-090 -> R6-060.

## Batch plan

At most 6 build or experiment features plus 2 research-only features per batch, no shared file area within a batch, and every predecessor in an earlier batch (checked by the validator). The lead refills slots as features merge, so batches are an order, not a schedule.

| Batch | Features |
|---|---|
| 1 | R6-001 (research-only) |
| 2 | R6-003 (build), R6-006 (build), R6-010 (build), R6-027 (build), R6-245 (research-only), R6-247 (research-only), R6-249 (build), R6-250 (build) |
| 3 | R6-015 (build), R6-025 (build), R6-029 (build), R6-032 (build), R6-044 (build), R6-251 (build) |
| 4 | R6-004 (research-only), R6-047 (build), R6-049 (build), R6-061 (build), R6-086 (build), R6-220 (build), R6-224 (build) |
| 5 | R6-002 (build), R6-005 (build), R6-007 (build), R6-008 (build), R6-009 (build), R6-012 (build), R6-160 (research-only) |
| 6 | R6-013 (build), R6-017 (build), R6-018 (build), R6-023 (build), R6-043 (build), R6-045 (build), R6-058 (research-only) |
| 7 | R6-016 (build), R6-036 (research-only), R6-037 (build), R6-059 (build), R6-062 (build), R6-063 (build), R6-066 (build) |
| 8 | R6-019 (build), R6-065 (build), R6-067 (build), R6-068 (build), R6-069 (build), R6-113 (build), R6-181 (research-only), R6-206 (research-only) |
| 9 | R6-056 (build), R6-064 (build), R6-070 (build), R6-114 (build), R6-115 (build), R6-116 (build), R6-211 (research-only) |
| 10 | R6-057 (build), R6-099 (build), R6-117 (build), R6-121 (build), R6-126 (build), R6-136 (build) |
| 11 | R6-122 (build), R6-123 (build), R6-124 (build), R6-137 (build), R6-138 (build), R6-141 (build) |
| 12 | R6-125 (build), R6-140 (build), R6-142 (build), R6-145 (build), R6-146 (build), R6-151 (build) |
| 13 | R6-011 (build), R6-127 (build), R6-139 (build), R6-158 (build), R6-166 (build), R6-176 (build) |
| 14 | R6-167 (build), R6-171 (build), R6-178 (build), R6-182 (build), R6-199 (build), R6-209 (build) |
| 15 | R6-071 (build), R6-147 (build), R6-168 (build), R6-169 (build), R6-177 (build), R6-184 (build) |
| 16 | R6-072 (research-only), R6-172 (build), R6-185 (build), R6-210 (build), R6-216 (build), R6-219 (build), R6-246 (build) |
| 17 | R6-030 (build), R6-102 (build), R6-159 (build), R6-161 (build), R6-162 (build), R6-170 (build) |
| 18 | R6-173 (build), R6-196 (build), R6-217 (build), R6-244 (build), R6-248 (build), R6-252 (build) |
| 19 | R6-014 (build), R6-218 (build), R6-253 (build), R6-254 (build), R6-256 (build), R6-260 (build) |
| 20 | R6-091 (build), R6-100 (build), R6-200 (build), R6-255 (build), R6-257 (build), R6-261 (build) |
| 21 | R6-092 (build), R6-093 (build), R6-094 (build), R6-095 (build), R6-101 (build), R6-201 (build) |
| 22 | R6-096 (build), R6-258 (build), R6-262 (build), R6-265 (build), R6-267 (build), R6-269 (build) |
| 23 | R6-103 (build), R6-263 (build), R6-266 (build), R6-268 (build), R6-285 (build), R6-286 (build) |
| 24 | R6-259 (build) |
| 25 | R6-264 (build), R6-270 (build), R6-287 (build) |
| 26 | R6-271 (build) |
| 27 | R6-272 (build) |
| 28 | R6-273 (build) |
| 29 | R6-274 (build) |
| 30 | R6-275 (build) |
| 31 | R6-276 (build) |
| 32 | R6-277 (build), R6-288 (build) |
| 33 | R6-278 (build) |
| 34 | R6-279 (build) |
| 35 | R6-280 (build) |
| 36 | R6-281 (build), R6-289 (build) |
| 37 | R6-282 (build) |
| 38 | R6-283 (build) |
| 39 | R6-284 (build) |
| 40 | R6-290 (build) |
| 41 | R6-291 (build) |
| 42 | R6-292 (build) |
| 43 | R6-293 (build) |
| 44 | R6-230 (build) |
| 45 | R6-020 (experiment), R6-021 (experiment), R6-022 (experiment), R6-026 (experiment), R6-028 (experiment), R6-031 (experiment), R6-235 (research-only) |
| 46 | R6-033 (experiment), R6-046 (experiment), R6-048 (experiment), R6-050 (experiment), R6-051 (experiment), R6-052 (experiment) |
| 47 | R6-053 (experiment), R6-054 (experiment), R6-055 (experiment), R6-076 (build), R6-097 (experiment), R6-104 (experiment) |
| 48 | R6-077 (build), R6-078 (build), R6-079 (build), R6-105 (experiment), R6-118 (experiment), R6-119 (experiment) |
| 49 | R6-080 (build), R6-081 (build), R6-120 (experiment), R6-143 (experiment), R6-144 (experiment), R6-148 (experiment) |
| 50 | R6-149 (experiment), R6-157 (experiment), R6-163 (experiment), R6-164 (experiment), R6-174 (experiment), R6-175 (experiment) |
| 51 | R6-150 (research-only), R6-179 (experiment), R6-180 (experiment), R6-187 (build), R6-198 (experiment), R6-221 (experiment), R6-222 (experiment) |
| 52 | R6-197 (research-only), R6-223 (experiment), R6-225 (experiment), R6-226 (experiment), R6-228 (experiment), R6-229 (experiment), R6-242 (build) |
| 53 | R6-082 (build), R6-128 (experiment), R6-243 (build) |
| 54 | R6-083 (build), R6-087 (experiment) |
| 55 | R6-090 (build) |
| 56 | R6-060 (build) |

## Optional extensions (outside the Round 6 pass)

None of these is part of the Round 6 pass and none blocks a record; the first rows would need a new owner decision or cap.

| Extension | Features | What the pass uses instead |
|---|---|---|
| Paid provider arms or new model calls | none | recorded-LLM study on the MG-286 cells (block A10, R6-220 corpus loader) |
| Live local Qwen arm | none | recorded Qwen cells of MG-286 read through R6-220 |
| Third-party MIDI reader download (E07) | R6-028 | two in-house comparison methods |
| Second toolchain or machine (E01) and power-cut arm (E08) | R6-022, R6-026 | local census over repeats and two build configurations plus /fp ablation; process-kill arm |
| OS packet capture (E15) | R6-048 | out-of-process endpoint polling (any endpoint counts) with the in-process R6-032 mock |
| Operator-authored plans vs direct note lists (former R6-227 and entry E61; needs new model output from a desktop operator session; not in the batches, the counts or any predecessor list) | none | the recorded MG-286 plans (E56, E57, E58) and the held-out parser coverage (E63) |

## Coverage of the gapped inventory reasons

Every reason with a gap in `inventory.md` maps to at least one feature; reasons with no gap are listed as exclusions.

| Reason | Gap type | Features | Themes |
|---|---|---|---|
| C01-R1 | both | R6-141, R6-142, R6-144, R6-221, R6-229 | T24, T31 |
| C01-R2 | both | R6-021, R6-066, R6-166, R6-167, R6-168, R6-172, R6-173, R6-174, R6-175, R6-198, R6-221, R6-222, R6-224, R6-255 | T15, T28, T31, T33, T5, T8 |
| C01-R3 | both | R6-007, R6-017, R6-064, R6-141, R6-142, R6-144, R6-177, R6-180, R6-226 | T15, T2, T24, T29, T31, T4 |
| C01-R4 | both | R6-007, R6-177, R6-180, R6-218, R6-226 | T2, T29, T31 |
| C02-R1 | experiment-missing | R6-053 | T3 |
| C02-R2 | both | R6-016, R6-099 | T19, T7 |
| C02-R3 | both | R6-013, R6-014, R6-055, R6-179, R6-200, R6-201, R6-217 | T29, T7 |
| C02-R4 | both | R6-037, R6-066, R6-091, R6-097, R6-169, R6-170, R6-175, R6-198, R6-221, R6-223, R6-229 | T15, T18, T28, T31, T4 |
| C03-R1 | experiment-missing | R6-136, R6-140, R6-143, R6-179, R6-216 | T24, T29 |
| C03-R2 | both | R6-015, R6-054, R6-251 | T32, T7 |
| C03-R3 | both | R6-005, R6-139, R6-142, R6-144, R6-166, R6-173, R6-177, R6-216 | T2, T24, T28, T29 |
| C03-R4 | both | R6-009, R6-022, R6-064, R6-168, R6-171, R6-174 | T15, T28, T6 |
| C17-R1 | experiment-missing | R6-053 | T3 |
| C17-R2 | software-missing | R6-012, R6-145, R6-148 | T25, T7 |
| C17-R3 | both | R6-007, R6-014, R6-055, R6-100, R6-179, R6-200, R6-201, R6-217 | T19, T2, T29, T7 |
| C17-R4 | both | R6-013, R6-054 | T7 |
| C15-R1 | both | R6-049, R6-176, R6-179, R6-216 | T12, T29 |
| C15-R2 | both | R6-016, R6-020, R6-145, R6-148 | T25, T5, T7 |
| C15-R3 | both | R6-049, R6-053, R6-145, R6-148 | T12, T25, T3 |
| C15-R4 | experiment-missing (software for a planner missing) | R6-053, R6-140, R6-143, R6-176, R6-178, R6-179, R6-216, R6-217, R6-218 | T24, T29, T3 |
| C16-R1 | software-missing (partly) | R6-015, R6-054, R6-247 | T32, T7 |
| C16-R2 | experiment-missing | R6-049 | T12 |
| C16-R3 | both | R6-015, R6-054, R6-140 | T24, T7 |
| C16-R4 | software-missing (consistency) + experiment-missing | R6-049 | T12 |
| C18-R1 | both (paper statement stale) | R6-056, R6-057, R6-069, R6-103, R6-104, R6-248 | T13, T15, T19, T32 |
| C18-R2 | experiment-missing (+ software for error reporting) | R6-019, R6-020, R6-099, R6-103, R6-104, R6-105 | T19, T5 |
| C18-R3 | both | R6-056, R6-057, R6-100, R6-101, R6-103, R6-104 | T13, T19 |
| C18-R4 | software-missing + experiment-missing | R6-056, R6-102, R6-103, R6-104, R6-105, R6-219 | T13, T19 |
| C04-R1 | both | R6-065 | T15 |
| C04-R2 | both | R6-007 | T2 |
| C04-R3 | experiment-missing | R6-091, R6-158, R6-159, R6-160, R6-161, R6-162, R6-163, R6-164, R6-209, R6-210, R6-211 | T15, T18, T27 |
| C04-R4 | both | R6-030, R6-031 | T11 |
| C05-R1 | both | R6-036, R6-094, R6-113, R6-115, R6-116, R6-117, R6-118, R6-120, R6-158, R6-164, R6-173, R6-198, R6-210, R6-220 | T18, T21, T27, T28, T31, T4 |
| C05-R2 | experiment-missing | R6-021, R6-067 | T15, T5 |
| C05-R3 | experiment-missing | R6-021, R6-066, R6-113, R6-114, R6-119, R6-166, R6-167, R6-169, R6-170, R6-174, R6-175, R6-255 | T15, T21, T28, T33, T5 |
| C05-R4 | experiment-missing | R6-065 | T15 |
| C06-R1 | both | R6-036, R6-037, R6-094, R6-097, R6-159, R6-161, R6-163, R6-169, R6-170, R6-172, R6-175, R6-209, R6-222, R6-258 | T15, T18, T27, T28, T31, T33, T4 |
| C06-R2 | both | R6-017, R6-091 | T18, T4 |
| C06-R3 | experiment-missing | R6-037, R6-092, R6-097 | T18, T4 |
| C06-R4 | both | R6-017, R6-037, R6-091, R6-097, R6-113, R6-115, R6-116, R6-118, R6-120, R6-158, R6-159, R6-160, R6-161, R6-162, R6-163, R6-164, R6-210, R6-211, R6-259 | T18, T21, T27, T33, T4 |
| C07-R1 | both | R6-030, R6-031, R6-067, R6-225 | T11, T15, T31 |
| C07-R2 | experiment-missing (the software exists; only an owner hardware power cut is missing) | R6-026, R6-068, R6-070 | T14, T15 |
| C07-R3 | both | R6-029, R6-065, R6-067, R6-093, R6-115, R6-118, R6-120, R6-253 | T11, T15, T18, T21, T33 |
| C07-R4 | both | R6-029, R6-067, R6-253 | T11, T15, T33 |
| C08-R1 | experiment-missing (plus small software: surface import warnings and overlap edits) | R6-027, R6-028, R6-224, R6-254 | T33, T8 |
| C08-R2 | experiment-missing | R6-028 | T8 |
| C08-R3 | both | R6-027 | T8 |
| C08-R4 | experiment-missing | R6-028, R6-069, R6-254 | T15, T33, T8 |
| C09-R1 | experiment-missing | R6-026 | T14 |
| C09-R2 | experiment-missing | R6-026, R6-068 | T14, T15 |
| C09-R3 | both | R6-025, R6-068, R6-093, R6-258 | T14, T15, T18, T33 |
| C09-R4 | both | R6-023, R6-069, R6-171 | T15, T28, T6 |
| C20-R1 | experiment-missing (plus a small manifest fix) | R6-003, R6-022, R6-071, R6-078, R6-080, R6-087, R6-168, R6-185, R6-230, R6-243, R6-247, R6-249, R6-251 | T1, T15, T16, T28, T30, T32, T6 |
| C20-R2 | both | R6-005, R6-061, R6-062, R6-071, R6-090, R6-096, R6-136, R6-139, R6-140, R6-143, R6-178, R6-180, R6-182, R6-196, R6-206, R6-218, R6-222, R6-244 | T15, T16, T18, T2, T24, T29, T30, T31 |
| C20-R3 | experiment-missing (analysis) | R6-002, R6-022, R6-058, R6-070, R6-072, R6-076, R6-078, R6-082, R6-083, R6-090, R6-121, R6-122, R6-123, R6-124, R6-125, R6-126, R6-127, R6-128, R6-137, R6-143, R6-167, R6-174, R6-181, R6-185, R6-187, R6-196, R6-197, R6-242, R6-250, R6-260, R6-261, R6-262, R6-263, R6-264, R6-265, R6-266, R6-267, R6-268, R6-269, R6-270, R6-271, R6-272, R6-273, R6-274, R6-275, R6-276, R6-277, R6-278, R6-279, R6-280, R6-281, R6-282, R6-283, R6-284, R6-285, R6-286, R6-287, R6-288, R6-289, R6-290, R6-291, R6-292, R6-293 | T1, T15, T16, T17, T23, T24, T28, T30, T34, T6 |
| C20-R4 | both | R6-009, R6-053, R6-061, R6-064, R6-070, R6-076, R6-077, R6-079, R6-080, R6-081, R6-082, R6-087, R6-090, R6-092, R6-093, R6-096, R6-126, R6-157, R6-171, R6-181, R6-182, R6-184, R6-185, R6-187, R6-196, R6-230, R6-243, R6-244, R6-259 | T1, T15, T16, T17, T18, T23, T26, T28, T3, T30, T33, T6 |
| C10-R1 | both | R6-047, R6-048, R6-063, R6-197, R6-247, R6-252 | T10, T15, T30, T32, T33 |
| C10-R2 | both | R6-047 | T10 |
| C10-R3 | experiment-missing | R6-047, R6-048, R6-116, R6-118 | T10, T21 |
| C10-R4 | experiment-missing (content census only) | R6-048 | T10 |
| C11-R1 | both | R6-062, R6-063, R6-198, R6-206, R6-220, R6-222 | T15, T31 |
| C11-R2 | software-missing | R6-044, R6-114, R6-119, R6-252 | T21, T33, T9 |
| C11-R3 | software-missing | R6-043, R6-046, R6-257 | T33, T9 |
| C11-R4 | experiment-missing (plus a small report tool) | R6-033, R6-043, R6-046, R6-172 | T28, T9 |
| C12-R1 | both | R6-045, R6-046, R6-063, R6-117, R6-120, R6-220, R6-257 | T15, T21, T31, T33, T9 |
| C12-R2 | both | R6-045, R6-117, R6-120 | T21, T9 |
| C12-R3 | both | R6-033, R6-045, R6-046, R6-063, R6-182, R6-256 | T15, T30, T33, T9 |
| C12-R4 | both | R6-017, R6-045, R6-092, R6-094, R6-097, R6-256 | T18, T33, T4, T9 |
| C13-R1 | both | R6-006, R6-050, R6-069, R6-136, R6-137, R6-138, R6-139, R6-143, R6-145, R6-146, R6-147, R6-148, R6-149, R6-150, R6-176, R6-177, R6-178, R6-179, R6-180, R6-199, R6-221, R6-223, R6-228, R6-248 | T12, T15, T2, T24, T25, T29, T31, T32 |
| C13-R2 | experiment-missing | R6-049, R6-125, R6-128, R6-147, R6-150, R6-223 | T12, T23, T25, T31 |
| C13-R3 | both | R6-012, R6-051, R6-095 | T12, T18, T7 |
| C13-R4 | both | R6-005, R6-050, R6-082, R6-121, R6-122, R6-124, R6-127, R6-128, R6-146, R6-149, R6-228, R6-242 | T12, T17, T2, T23, T25, T31 |
| C14-R1 | both | R6-010, R6-052, R6-123, R6-124, R6-146, R6-147, R6-149, R6-150 | T12, T23, T25 |
| C14-R2 | both | R6-010, R6-052, R6-095, R6-149 | T12, T18, T25 |
| C14-R3 | both | R6-011, R6-019, R6-020, R6-095 | T18, T2, T5 |
| C14-R4 | experiment-missing | R6-010, R6-052, R6-125, R6-128 | T12, T23 |
| C19-R1 | both | R6-003, R6-079, R6-081, R6-184, R6-249, R6-258 | T16, T17, T30, T33, T6 |
| C19-R2 | both | R6-008, R6-020, R6-102, R6-105, R6-219 | T19, T2, T5 |
| C19-R3 | software-missing | R6-008 | T2 |

## Exclusions and paper-side items

- C19-R4 (gap type none): no engineering work; the paper must keep R4 tied to 'not merit' only.
- G13 paper text vs code drift (C18 album layer exists, C12-R3 5xx retry, C11 newest Opus, C20 vs C09 recording, C16 hard tempo tolerance, C14 front ordering, C07 section-lock grain, C19 version grain, C10 tool-result redaction, C08 MusicXML drops and the scope items): handed to the research lead on 2026-12-03 as a paper fix; engineering features above change the code side only where the inventory found a defect.

## Honest limits

- No listening tests and no participants: every measure is a symbolic diagnostic, never a quality claim.
- Offline results hold for the recorded toolchain, build configurations and machine only; E01 tests two build configurations of one toolchain on one machine, not other compilers or machines.
- LLM results come from recorded runs only: the MG-286 cells (30 prompts, one model version per provider, one prompt kit, one sample per cell) and the MG-642 stages, read through the R6-220 corpus loader. They hold for those recorded model versions, prompts and dates; LLM-sample variance is not estimable from one sample per cell and is reported as not_estimable.
- Mock-arm results check the pipeline only and are never reported as model results.
- Detector error rates are against planted transforms from our own fixtures, not human-annotated corpora.
- Human-reference bands use published statistics with their own definitions; mismatched measures are refused, so some metrics will have no band.
- The plan assumes main as of 0a590456 (snapshot 2026-12-04 (UTC); refresh at owner start); any later Round 5 change is a divergence to note.
