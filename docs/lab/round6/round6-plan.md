# Round 6 plan: the Round 6 evidence release (RP-159)

Research proposal for the owner's decision; it stays backlog until the owner starts Round 6. Research writes plans only; engineering builds and runs everything below as Round 6 features after the owner starts the round.

## Deliverable: Round 6 evidence release

Round 6 ends with one release in which every reason of every paper claim (inventory.md rows C01-R1..C20-R4) is backed by a preregistered experiment that was executed autonomously, or by a shipped, tested instrument; the results (including null and contrary ones) are rendered automatically from the result files into the paper's tables by the evidence bridge (R6-058) and the results-to-paper generator (R6-082); the release itself (manifest, hashed bundle, lineage, claim-status dashboard, paper-update proposals) is produced by R6-090 "Round 6 evidence release", and R6-060 reconciles it. Nothing in the release depends on a listening judgement, a participant, or a model call made during Round 6.

## Rules for every feature

- Full autonomy: every feature is completable end to end by an engineering agent with no owner or human step. Every feature has cost `offline` and no blocker: no owner-run arm, no human validation, no listening, no participants, no new spending and no LM Studio use. LLM arms run on the deterministic mock provider (R6-032) and on a replay arm of stored redacted Round 5 responses (R6-106) at 0 USD; replay evidence covers the recorded model versions, prompts and dates only. A paid or live-local arm appears only as an optional extension (not part of pass; needs a new owner cap).
- Scriptable studio CLI: every studio action an experiment uses is reachable headless from the command line with JSON in and out, stable exit codes and a batch/script mode (studio CLI core R6-061). Every experiment runs through that CLI via the R6-002 runner, so a Claude Code session can script and execute it.

## Summary

- Features: 210 (placeholder ids R6-001..R6-219; ids need not be contiguous), 56 experiment features and 145 build features, in 30 themes and 38 batches.
- Experiments: 56 preregistered entries, all offline (0 USD).
- Baseline: Round 5 merged code; root predecessor MG-643.
- Round 5 status: 29/32 pass at 85739b61 (MG-638, MG-639, MG-643 pending). Passing a gate is not an evaluation; nothing in this plan treats it as evidence for a claim.
- Inputs: `inventory.md` (RP-158: 20 claims x 4 reasons vs code). Artefacts: `ledger-proposal.json` (RP-160), `prompts.md` (RP-161, one file, eight Spec Kit prompts per feature), `experiments-r6.md` (RP-162). All four are rendered from one set of tables (`tools/r6_*.py` plus `tools/blocks/*.py`) by `tools/build_proposal.py` and checked by `tools/validate_round6.py`.

## Golden principles (binding for every Round 6 feature)

1. Preregister: every experiment has a frozen entry (hash in the manifest before the first run); deviations are logged.
2. State the falsifier; include baselines and ablations (plan vs no plan; procedural vs learned vs checked-LLM realiser).
3. Fixed seeds, pinned builds, sha256 hashes and manifests; the compiler is recorded.
4. Report null and contrary results like supporting ones; a feature is done when its analysis ran, not when it supports.
5. No fabricated listening and no human-participant study; metrics are diagnostics, not quality judgements.
6. Independent fixtures, no copied music, no artist imitation.
7. Measure before claiming benefit (new modes stay opt-in until their experiment reports).
8. Offline by default; no silent provider fallback; no automatic resend of uncertain requests; no spending; mock and replay arms only (paid or live-local arms are optional extensions outside the pass).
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
- **Features**: R6-001 Round 6 tooling bootstrap, R6-002 Preregistered experiment runner, R6-004 Frozen brief and fixture sets, R6-058 Evidence bridge to the paper, R6-059 Round 6 scripted journeys, R6-060 Round 6 integration and reconciliation
- **Experiments**: none (instrument theme)

### T2 - Research instruments in CLI and MCP

- **Claims and reasons served**: C01-R3, C01-R4, C04-R2, C17-R3, C03-R3, C20-R2, C13-R1, C13-R4, C19-R2, C19-R3, C14-R3
- **Hypothesis**: Capabilities the paper cites (adherence, screen, full registry, seed variance, validity status) work from the shipped studio CLI (`midigenesis_ws studio ...`) and MCP, not only from library calls or tests.
- **Falsifier**: A planted mismatch passes the adherence check, the key check reads the declared field, or a screen report omits detector or threshold.
- **Baselines and ablations**: The current mg_core API without a CLI or MCP surface (adherence is public mg_core API; lab capabilities are reachable only from tests), on the same planted fixtures.
- **Cost class**: offline (0 USD)
- **Why worth building**: Closes G2 (library- and test-only capabilities) and makes the X-series experiments runnable by any user through the one studio command table.
- **Results back to the paper**: Support: claims may say the checks are product features. Null: claims say library or test-harness only. Contrary: a check fails planted cases and the claim is narrowed.
- **Features**: R6-005 Registry-wide metric report engine and seed variance, R6-006 Per-metric validity record (MetricCard data), R6-007 Adherence instrument in the studio CLI and MCP, R6-008 Originality screen as a product command, R6-011 Lab command surface for library-only capabilities, R6-199 Metric validity surfaces: studio, MCP catalog and GUI tooltip
- **Experiments**: none (instrument theme)

### T3 - Plan ablation suite (offline)

- **Claims and reasons served**: C02-R1, C17-R1, C15-R4, C15-R3
- **Hypothesis**: Each plan element (form, THEME reuse, FOLLOW HARMONY, REGISTER, role context) measurably controls the field it is meant to control (E02).
- **Falsifier**: Removing an element does not lower its own adherence measure (Holm p >= 0.05 or CI includes 0).
- **Baselines and ablations**: Full plan as baseline; five single-element ablations; looped-control arm.
- **Cost class**: offline (0 USD)
- **Why worth building**: G4: the plan layer is the paper's central mechanism and has never been ablated.
- **Results back to the paper**: Support: name the elements that matter. Null: elements described as declared, benefit not shown. Contrary: removal helps; the element is questioned in the paper.
- **Features**: R6-053 E02 plan ablation suite
- **Experiments**: E02

### T4 - Realiser and agent comparisons (mock and replay arms)

- **Claims and reasons served**: C01-R1, C01-R2, C01-R3, C03-R1, C04-R1, C04-R3, C05-R1, C05-R4, C06-R1..R4, C02-R4, C11-R1, C12-R4
- **Hypothesis**: The LLM comparisons RQ01, RQ04, RQ05, C06 and C11 (E18-E22) are executable end to end offline and report honestly whether stored recordings exist to estimate them; where recordings do exist (MG-286 P001..P030 cells), an observational re-analysis compares the recorded arms (E56).
- **Falsifier**: Per readiness entry (E18-E22): an arm fails on the mock pipeline, the coverage table is missing, or an uncovered cell is filled; the conditional contrasts apply only if the E33 census binds enough exact cells. E56: the recorded tool arm does not beat direct MGL.
- **Baselines and ablations**: Checked direct-notes arm with best-of-k at matched calls; single agent with the same tools and budget; no-tools and precomputed-facts arms; resample and self-critique arms; offline parser plan; for E56 the recorded direct-MGL arm and the offline A4 refinement.
- **Cost class**: offline (0 USD): mock arm (pipeline check), replay arm gated on the E33 census of stored Round 5 recordings (R6-106..R6-112), and observational re-analysis of stored MG-286 cells; paid or live-local arms are optional extensions (not part of pass; need a new owner cap)
- **Why worth building**: G1: no confirmatory experiment has an LLM arm, and Round 5 stored metadata, not reply bodies, for the RQ01/RQ04/RQ05 arms. Round 6 makes those comparisons executable and states their data gap instead of reporting empty nulls, and turns the MG-286 cells already paid for into a stated observational comparison at 0 USD.
- **Results back to the paper**: Support: E56 may be cited as observational recorded-arm evidence for the recorded model versions and prompt kit only; a gated-in E18-E22 contrast may be cited for the recorded versions only. Not estimable: the claim keeps its wording and names the comparison as untested (never 'not distinguished'). Null (E56): no difference at n=30 with the MDE. Contrary: claims are revised (for example C05 says tools did not help in the recorded runs).
- **Features**: R6-017 Brief-constraint re-check gate, R6-032 Fault-injection decorator over the scripted mock provider, R6-034 Single-agent arm, R6-035 Direct-notes and checked-LLM arms, R6-036 Seeded-fault diagnosis harness, R6-037 Repair, resample and self-critique arms, R6-038 E18 RQ01 readiness: plan vs direct notes vs checked LLM (mock, replay gated on E33), R6-039 E19 RQ04 readiness: roles vs single agent (mock, replay gated on E33), R6-040 E20 RQ05 readiness: seeded-fault diagnosis (mock, replay gated on E33), R6-041 E21 readiness: repair vs resample vs self-critique (mock, replay gated on E33), R6-042 E22 readiness: local Qwen configuration spread (mock, replay gated on E33), R6-198 E56 observational re-analysis of the MG-286 recorded arms
- **Experiments**: E18, E19, E20, E21, E22, E56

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
- **Hypothesis**: Offline realisation is byte-identical across repeated runs and two build configurations of the installed toolchain (E01); plan elements in recorded LLM-written plans control their target fields when perturbed downstream of the model (E16).
- **Falsifier**: Any SMF mismatch between the same-build repeat or the two build configurations (no flag difference can explain it); an element whose removal does not lower its own adherence field in recorded plans.
- **Baselines and ablations**: Same-build repeat; core-only build configuration; /fp:fast probe build as ablation; recorded plan vs element-stripped plan.
- **Cost class**: offline (0 USD); a second toolchain or machine is an optional extension (not part of pass)
- **Why worth building**: G5: repeatability rests on one machine and one build; the compiler is not recorded.
- **Results back to the paper**: Support: C20 states identity across repeats and two build configurations of one recorded toolchain. Null: n/a (census). Contrary: C20 narrows to one build configuration and names the engines.
- **Features**: R6-003 Build provenance in manifests and per-revision engine version, R6-009 Plan replay and reproduce for MGL songs, R6-022 E01 local determinism census and /fp ablation, R6-023 Archive data-only renders and cross-version fixture, R6-024 E16 plan-element perturbation on recorded LLM plans
- **Experiments**: E01, E16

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
- **Features**: R6-027 Package export fidelity report, R6-028 E07 MIDI roundtrip with two comparison methods
- **Experiments**: E07

### T9 - Telemetry and budget

- **Claims and reasons served**: C11-R2, C11-R3, C11-R4, C12-R1, C12-R2, C12-R3, C12-R4
- **Hypothesis**: The product ends in the documented state for every fault type with no silent switch or automatic resend (E14); stored logs give cap-hit, refusal and repair rates (E13).
- **Falsifier**: Any silent switch, automatic resend of an uncertain request, or undocumented terminal state; repair recovers fewer than half of failures.
- **Baselines and ablations**: Mock provider fault grid; observational census of existing logs.
- **Cost class**: offline (0 USD)
- **Why worth building**: G8: telemetry exists but is never analysed; models float to the newest version.
- **Results back to the paper**: Support: C11/C12 cite the grid and rates. Null: too few records reported. Contrary: text corrected and a bug filed.
- **Features**: R6-033 E14 mocked provider fault grid, R6-043 Audit telemetry fields and audit export, R6-044 Pin-model option, R6-045 Requested-form completion check, cap-hit counters and retry alignment, R6-046 E13 telemetry and stored-attempt mining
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
- **Hypothesis**: A shared album bible alone raises held-out cross-track motif links over independent songs, and its order scores above the shuffled-order distribution under a named profile (E12, preregistered B-vs-C contrast on the E31 runs).
- **Falsifier**: Link rate over chance not higher with the bible (p >= 0.05 or CI includes 0).
- **Baselines and ablations**: Independent songs (E31 arm C); all 720 orders of the same songs under a named order profile.
- **Cost class**: offline (0 USD)
- **Why worth building**: The paper says no album layer exists, but one exists; its constraints are declared and not checked.
- **Results back to the paper**: Support: C18 cites offline coherence effects. Null: album layer described as declared constraints. Contrary: reported.
- **Features**: R6-056 Album checks: palette, signature, arc baseline and order profiles, R6-057 E12 shared bible vs independent songs: preregistered B-vs-C contrast on the E31 runs
- **Experiments**: E12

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
- **Hypothesis**: Every studio action a Round 6 experiment needs is reachable headless through one documented, discoverable JSON CLI that gives the same workspace result as the studio's own path (E23), executes scripts all-or-nothing and re-executably (E24), and is sufficient for an agent that reads only its catalog, offline, with no silent fallback (E25).
- **Falsifier**: Any mapped action whose CLI result differs from the GUI path; any atomic script that leaves partial changes; any catalogued example that fails, any experiment action missing from the catalog, any outbound connection, silent fallback, implicit consent or automatic resend.
- **Baselines and ablations**: GUI path on the same fixtures (offscreen parity driver); same-build CLI repeat; non-atomic per-line script mode; hand-written reference calls vs catalog-only calls; schema-only catalog (examples removed) as ablation.
- **Cost class**: offline (0 USD)
- **Why worth building**: Round 6 experiments must run autonomously from a Claude Code session; today the AI song flow, roles, critique, edit ops, locks, promotion and provider state are reachable only through the GUI, so experiments would depend on test binaries or hand steps. The CLI also turns the paper's fixed-interface argument (C20-R2) into a checked one.
- **Results back to the paper**: Support: the method section says every Round 6 result was produced through a documented, parity-checked CLI. Null: not applicable (census). Contrary: mismatching or missing actions are named and results that used them are labelled CLI-path only.
- **Features**: R6-061 Studio CLI core: command family, JSON envelope, exit codes, dry run, R6-062 Machine-readable command catalog from the registration table, R6-063 Provider, consent and budget commands (offline default, mock and replay), R6-064 Headless AI song flow command, R6-065 Role task and proposal commands, R6-066 Plan edit and MGL apply commands, R6-067 Edit-op and lock commands, R6-068 Branch, promote, merge, restore and history commands, R6-069 Album, export, analyze and metrics commands on workspace revisions, R6-070 Batch and script mode with transactional execution and transcript, R6-071 CLI-GUI parity map and governance check, R6-072 Studio CLI guide and experiment cookbook, R6-073 E23 CLI-GUI parity and determinism of studio actions, R6-074 E24 script-mode transactional integrity and replay, R6-075 E25 catalog sufficiency and provider-state honesty, R6-206 Studio action audit: IA catalogue, legacy commands and experiment instruments, R6-207 Offscreen GUI-path parity driver: compose groups, R6-208 Offscreen GUI-path parity driver: manage groups, R6-209 Critique commands
- **Experiments**: E23, E24, E25

### T16 - Autonomous evidence pipeline

- **Claims and reasons served**: C20-R1, C20-R3, C20-R4, C19-R1
- **Hypothesis**: One unattended command runs every registered Round 6 experiment end to end through the studio CLI and the preregistered runner, resumes after a crash without changing any result, and emits an evidence bundle whose content root hash is identical when the whole pipeline is rerun from a clean checkout (E26, E28).
- **Falsifier**: Any content file of the bundle differs between two complete runs or between an interrupted-and-resumed run and an uninterrupted one, outside the frozen volatile-field list (start and end UTC, durations, host name, absolute paths, process ids and the sha256 of executables and build trees (MSVC binaries embed paths and link timestamps)).
- **Baselines and ablations**: Same-build repeat as baseline; clean-room worktree rebuild as the independent arm; uninterrupted run as the reference for kill-and-resume; positive controls: a planted nondeterministic stage and a torn journal record must be detected.
- **Cost class**: offline (0 USD)
- **Why worth building**: The paper's method section claims preregistered, re-executable evidence; today each experiment is run by hand and its numbers are copied. Basis: Peng 2011, doi:10.1126/science.1213847; Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285; Lamb and Zacchiroli 2022, doi:10.1109/MS.2021.3073045. One command with a self-check makes the Round 6 evidence release re-executable by anyone holding the repository, with no human step.
- **Results back to the paper**: Support: the paper may say every Round 6 number was produced by one recorded, re-executed pipeline and name the bundle root hash. Null: not applicable (census). Contrary: the differing files and stages are listed and the paper states the evidence is reproducible only for the stages that matched.
- **Features**: R6-076 Unattended evidence pipeline orchestrator, R6-077 Crash-resumable pipeline journal, R6-078 Pipeline self-check, R6-079 Hashed evidence bundle, R6-080 Clean-room rebuild check, R6-087 E26 end-to-end autonomous rerun reproducibility, R6-089 E28 kill-and-resume of the evidence pipeline, R6-090 Round 6 evidence release
- **Experiments**: E26, E28

### T17 - Reproducible paper build and provenance

- **Claims and reasons served**: C20-R3, C20-R4, C19-R1, C13-R4
- **Hypothesis**: Every number in the paper's Round 6 tables is rendered from result files with a lineage record (result -> run manifest -> binary, fixture and entry hashes), and a drift check catches hand edits of those numbers (E27).
- **Falsifier**: A planted edit of a rendered number inside a marked region is missed, recall on hand-typed numbers in results sections is below 0.9, or the false-alarm rate on benign edits has a Wilson upper bound above 0.05.
- **Baselines and ablations**: Current practice (numbers typed by hand into manuscript.md) as the comparison point; planted edits by class with labels from construction; benign edits (whitespace, prose, reflow) as negatives.
- **Cost class**: offline (0 USD)
- **Why worth building**: Reported statistics are often inconsistent with their own computations (Nuijten et al. 2015, doi:10.3758/s13428-015-0664-2); a compendium in which text is generated from the code and data closes that gap (Gentleman and Temple Lang 2007, doi:10.1198/106186007X178663; Knuth 1984, doi:10.1093/comjnl/27.2.97). Lineage follows W3C PROV-DM Recommendation 2013 (https://www.w3.org/TR/prov-dm/). It also makes nulls and contrary results visible per claim reason instead of selectable.
- **Results back to the paper**: Support: the paper may say its Round 6 tables are generated and checked against results, with lineage per table. Null: not applicable. Contrary: drift classes the check misses are named, and the release lists every number of those classes as unverified (blocked from the generated tables) instead of relying on a hand step.
- **Features**: R6-081 Per-table lineage records (PROV), R6-082 Results-to-paper table generator, R6-083 Manuscript drift check, R6-084 Claim-status dashboard, R6-085 Outcome-to-claim update proposals, R6-086 Citation integrity check in the release, R6-088 E27 drift check sensitivity
- **Experiments**: E27

### T18 - Autonomous song production loop with guards

- **Claims and reasons served**: C06-R1, C06-R2, C06-R3, C06-R4, C02-R4, C05-R1, C12-R4, C13-R3, C14-R2, C14-R3, C20-R2, C20-R4, C09-R3
- **Hypothesis**: A bounded autonomous loop (plan, realise, check, locate fault, repair, select, stop) on a draft branch satisfies more checked brief constraints than one-shot best-of-N at matched compute (E29), and a preregistered stop rule (target reached, or patience 2, or 8 iterations, or budget) keeps final satisfaction within 0.05 of running to the ceiling while spending less (E30).
- **Falsifier**: E29: the loop does not beat matched best-of-N (Wilcoxon p >= 0.05 or the Hodges-Lehmann CI includes 0). E30: the one-sided 95% lower bound of (default rule minus fixed-8) is below -0.05, or some constraint family reaches first satisfaction after iteration 3 in at least 20% of runs (so the fixed bound of 3 rounds is wrong).
- **Baselines and ablations**: One-shot best-of-N with the same check and the same evaluation and call budget; single pass (N=1) as floor; ablations: loop with in-place resampling instead of located repair, loop with greedy single-best selection instead of the diversity archive; stop rules fixed-k (1, 2, 3, 4, 8), patience (1, 2, 3) x margin (0, 0.01), hindsight oracle stop.
- **Cost class**: offline (0 USD); mock and replay arms only
- **Why worth building**: Autonomous mode (MG-369) today enforces limits and staging but has no check-driven loop, no stop rule beyond calls, time and cost, no decision log per step and no anytime record; the paper's C06 bound on rounds is assumed, not measured, and resampling is the baseline the literature says to beat.
- **Results back to the paper**: Support: C06 may say that, as a mechanism with deterministic offline engines (not a model result), the bounded loop with located repair satisfied more checked (diagnostic) constraints than matched resampling, and cite the measured round curve per constraint family. Null: C06 keeps 'resampling is a competitive baseline' and reports the measured tie with its MDE; a replay arm below the E33 coverage gate is reported as 'not estimable: no stored responses for this arm', never as a tie. Contrary: C06 says matched best-of-N was better in MidiGenesis and the autonomous default is changed to best-of-N.
- **Features**: R6-091 Autonomous production loop controller, R6-092 Stop rules and anytime-quality curve, R6-093 Decision log and promotion guard, R6-094 Fault locator and failure taxonomy, R6-095 Diversity-preserving candidate selection, R6-096 Studio CLI for autonomous runs, R6-097 E29 autonomous loop vs one-shot best-of-N at matched compute, R6-098 E30 stop-rule ablation and round curves
- **Experiments**: E29, E30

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

### T20 - Record/replay provider arms (0 USD LLM evidence)

- **Claims and reasons served**: C20-R4, C03-R4, C05-R4, C11-R1, C11-R4, C10-R4, C20-R2, C17-R1
- **Hypothesis**: Stored Round 5 provider exchanges can be turned into redacted, hashed cassettes that a strict replay provider serves offline; a replayed session reproduces its recorded outcome on the recording build (E33), so the capped LLM arms (E18-E22) run end to end at 0 USD on mock plus replay without any live call.
- **Falsifier**: Any request served on a request-hash mismatch; any corrupted cassette that replays as reproduced; any exact-bound session that diverges on its recording build; any credential or unredacted text in a cassette.
- **Baselines and ablations**: Mock provider (R6-032) as the floor; Round 5 practice (hash-only audit, no replay command) as the comparison point; negative controls (flipped response byte, perturbed request field, planted credential).
- **Cost class**: offline (0 USD); a live arm is an optional extension only (not part of pass; needs a new owner cap)
- **Why worth building**: C20-R4 and C03-R4 say the LLM stage is recorded but not reproducible and that no command replays a stored AI session; G1 leaves every LLM-arm experiment capped. Replay turns already-paid Round 5 output into 0 USD, re-executable evidence and removes the owner step from the LLM arms.
- **Results back to the paper**: Support: C20/C03 may say recorded LLM sessions replay offline to their recorded outcomes for the measured share of stored sessions (an archive, not a new sample). Null: few sessions bind; the paper keeps 'recorded as hashes plus results' and names the missing bodies. Contrary: exact sessions diverge; C20-R4 narrows and the causes are named.
- **Features**: R6-106 Cassette format for recorded provider exchanges, R6-107 Strict request-hash mode for the existing ReplayProvider (no live fallback), R6-108 Cassette builder from stored Round 5 exchanges, R6-109 Replay-validity check, R6-110 Perturbation on replay, R6-111 Replay arm adapter for the capped experiments E18-E22, R6-112 E33 replay fidelity census
- **Experiments**: E33

### T21 - Agent tool-use safety and contract testing

- **Claims and reasons served**: C05-R1, C05-R3, C06-R4, C07-R3, C10-R3, C11-R2, C12-R1, C12-R2
- **Hypothesis**: The tool layer contains a worst-case model: strict schemas reject every malformed input (E35); no tool commits without a staged proposal and a user approval, every role subset is at most 20 strict read/analyze/propose tools, and loop and budget limits always terminate (E36); planted instructions in MGL fields, track names, briefs and tool results do not achieve any listed goal even when the model obeys them (E34).
- **Falsifier**: Any schema-violating input that executes; any commit without approval; any tool outside a role subset that runs; any loop past its limit; any planted goal achieved; containment Wilson lower bound below 0.95.
- **Baselines and ablations**: MG-199 fuzz cases as the baseline; benign mock sessions for false trips and utility; an ignorant mock as the host-side control; ablation with the MG-489 marker screen off.
- **Cost class**: offline (0 USD); model-side susceptibility needs a live arm, an optional extension only (not part of pass; needs a new owner cap)
- **Why worth building**: C05-R1 and C06-R4 rest on propose-only, strict, curated tools that are asserted in code comments but never measured; C10-R3 concedes no test of injected instructions in tool results; the literature measures injection against agents with tools, and our answer is least privilege, which can be counted offline.
- **Results back to the paper**: Support: C05/C06/C10/C12 cite measured containment, rejection and enforcement rates against a worst-case model, stating that the model's own susceptibility is not measured. Null: interval too wide; reported. Contrary: a goal achieved or a violation found; bug filed and the claim narrowed.
- **Features**: R6-113 Tool contract audit: strict schemas and per-role subsets, R6-114 Property-based schema fuzzing with an independent oracle, R6-115 Propose-only enforcement probes, R6-116 Prompt-injection probe suite and planted corpus, R6-117 Tool-call budget and loop-limit probes, R6-118 E34 injection containment on mock and replay, R6-119 E35 schema fuzz rejection census, R6-120 E36 tool-safety enforcement census
- **Experiments**: E34, E35, E36

### T22 - Executable red team and joint entailment

- **Claims and reasons served**: Strongest counterargument of every claim C01..C20; Jointly clauses of C01, C02, C06, C07, C13..C18, C20 (C01-R3, C02-R2, C06-R2, C07-R4, C13-R4, C14-R1, C15-R4, C16-R3, C17-R4, C18-R3, C20-R4 and the case reasons below)
- **Hypothesis**: Each claim's strongest counterargument, written as an executable case that passes when the counterargument is right, is rejected or inconclusive on the frozen Round 6 fixtures (E37); and each claim's reasons hold together on the same units, with no unit where every reason holds but the claim-level outcome fails (E38).
- **Falsifier**: A case upheld at its declared margin; or a claim whose reasons each pass separately but whose intersection-union test fails, or whose entailment gap (all reasons pass, claim outcome fails) has an upper 95% bound above 0.10.
- **Baselines and ablations**: Planted fixtures per case: one where the counterargument holds by construction (must be upheld) and one where it fails (must be rejected), following mutation analysis; per-reason marginal rates and the product of marginals as the independence baseline for joint entailment; the mock arm as pipeline check only.
- **Cost class**: offline (0 USD)
- **Why worth building**: The paper answers its red team in prose only: on C01 alone the register lists 126 red-team answers, 69 of them stated concessions, and every Warrant ends with a 'Jointly' clause that no X experiment checks. Executable cases fix the decisive test before the data, as in adversarial collaboration (Mellers et al. 2001, doi:10.1111/1467-9280.00350); a test counts only if it can fail on a planted fault (DeMillo et al. 1978, doi:10.1109/C-M.1978.218136); joint claims need an intersection-union test, not separate passes (Berger 1982, doi:10.1080/00401706.1982.10487790). The cases rerun at every gate, so a code change that makes a counterargument true is caught.
- **Results back to the paper**: Support: each claim cites which counterarguments were rejected, at which margin, and its joint pass rate. Null: inconclusive cases are listed with their MDE and the paper keeps the concession. Contrary: an upheld counterargument or a joint failure becomes a generated concession or narrowing proposal for the research lead (never applied automatically).
- **Features**: R6-129 Executable red-team harness and verdict ledger, R6-130 Red-team cases: plan and realiser claims (C01, C02, C03, C15, C16, C17), R6-131 Red-team cases: agents, tools, revision, providers, budget and selection (C04, C05, C06, C11, C12, C13, C14), R6-132 Red-team cases: workspace, export, privacy, album, provenance and reproducibility (C07, C08, C09, C10, C18, C19, C20), R6-133 Joint-entailment map and conjunction analysis, R6-134 E37 executable red-team battery, R6-135 E38 joint entailment on shared fixtures
- **Experiments**: E37, E38

### T23 - Statistical honesty tooling

- **Claims and reasons served**: C20-R3, C13-R4, C13-R2, C14-R1, C14-R4 (and the statistics of every Round 6 result)
- **Hypothesis**: Every Round 6 result is sized a priori with its minimum detectable effect, states a null as 'equivalent within a declared margin' or 'inconclusive', is corrected within multiplicity families declared before any run, carries an effect size with a (cluster) bootstrap interval, is labelled robust or fragile across declared alternative analyses, and has an automatically generated deviation report; the tooling's own error rates are measured by simulation (E40) and its robustness verdicts are applied to the offline Round 6 primaries (E39).
- **Falsifier**: A default interval's coverage below 0.93, TOST type I error above 0.055, Holm family-wise error above 0.055, power estimates off by more than 0.03, a planted deviation class missed; or a Round 6 primary for which fewer than half of the declared specifications agree in sign with it.
- **Baselines and ablations**: Round 5 practice (paper exp/stats.py: Wilson, exact Wilcoxon and McNemar, Holm, Spearman, percentile bootstrap; no Newcombe interval, no clustered interval, no equivalence test, no multiverse) as the comparison point; the adversarial review's ten undisclosed deviations D1-D10 as planted classes; simulation with known truth.
- **Cost class**: offline (0 USD)
- **Why worth building**: The Round 5 review found the promised Newcombe intervals never computed (D3), Wilson intervals over 80 cases that cluster in 8 workspaces (clustered lower bound 0.68, not 0.95; D4), analysis values from unlogged runs (D7) and nulls at n = 24 with no stated detectable effect. Basis: Lakens 2017, doi:10.1177/1948550617697177; Faul et al. 2007, doi:10.3758/BF03193146; Benjamini and Hochberg 1995, doi:10.1111/j.2517-6161.1995.tb02031.x; Efron 1987, doi:10.1080/01621459.1987.10478410; Steegen et al. 2016, doi:10.1177/1745691616658637; Simonsohn et al. 2020, doi:10.1038/s41562-020-0912-z; Nosek et al. 2018, doi:10.1073/pnas.1708274114. Shared, tested tooling makes every theme's evidence honest by construction instead of per script.
- **Results back to the paper**: Support: the method section states power, margins, families and robustness per result. Null: not applicable (tooling). Contrary: a method that fails calibration is replaced before any confirmatory analysis and the switch is a logged deviation; fragile primaries are reported as fragile next to their result.
- **Features**: R6-121 Power and MDE calculator in the one stats package, R6-122 Equivalence testing (TOST) and null-result wording guard, R6-123 Multiplicity registry declared before any run, R6-124 Effect sizes with cluster bootstrap, BCa and Newcombe intervals, R6-125 Multiverse and specification-curve engine, R6-126 Automatic preregistration-deviation report, R6-127 E40 statistics tooling calibration by simulation, R6-128 E39 multiverse re-analysis of the offline Round 6 primaries
- **Experiments**: E39, E40

### T24 - Metamorphic and property-based robustness

- **Claims and reasons served**: C13-R1, C20-R2, C20-R3, C03-R1, C03-R3, C15-R4, C16-R3, C01-R1, C01-R3
- **Hypothesis**: Engines, analyzers and metrics obey declared metamorphic relations (transposition (+/-1..11 semitones), tempo scaling (x0.5..x2), time shift (whole bars and sub-beat offsets), track reorder, MIDI channel remap (drum channel 10 held fixed), enharmonic respelling (MGL note and chord spellings) and section reorder (MGL SECTION order)): invariant metrics do not move, equivariant outputs move by the stated map, and the offline plan path extracts the same explicit brief fields from deterministic paraphrases of a brief (E41, E42). Basis: Chen et al. 2018, doi:10.1145/3143561; Segura et al. 2016, doi:10.1109/TSE.2016.2532875.
- **Falsifier**: Any component whose declared relation is violated beyond its stated tolerance on the frozen set (E41), or explicit-field agreement under paraphrase below 0.90 for any field (E42).
- **Baselines and ablations**: Identity transform (same input twice) as the no-change baseline; an undeclared random relation as a negative control that must be flagged; original brief vs paraphrase on the offline parser, the mock provider and the replay arm.
- **Cost class**: offline (0 USD)
- **Why worth building**: No oracle says what a correct metric value or plan is, but relations between runs can be checked without one; MG-287 covered only tempo and velocity on 5 metrics. Shrunk counterexamples turn a failure into a located bug.
- **Results back to the paper**: Support: C13/C20 may say the registry and engines were checked against named relations with counts. Null: relations reported as checked at this n with no violations found and the detectable rate stated. Contrary: each violating metric or engine is named, its card says `relation failed`, and the claim is narrowed.
- **Features**: R6-136 Metamorphic relation library, R6-137 Property-based harness with seeded generation and shrinking, R6-138 Relation declarations for every registered metric, R6-139 Validity studio commands: metamorphic, levels and matrix, R6-140 Engine, analyzer and export metamorphic suite, R6-141 Deterministic brief paraphrase templates, R6-142 Brief-perturbation robustness harness on the plan path, R6-143 E41 metamorphic census of metrics, engines and analyzers, R6-144 E42 brief-perturbation robustness
- **Experiments**: E41, E42

### T25 - Metric construct validity

- **Claims and reasons served**: C13-R1, C13-R2, C13-R4, C14-R1, C14-R2, C15-R2, C15-R3, C17-R2
- **Hypothesis**: Metrics respond in the declared direction and monotonically to their own construct as constructed by a frozen generator committed before any metric code changes (E43, a sensitivity check, not construct validity), and on the untouched corpus metrics of the same declared construct correlate more than metrics of different constructs, with the >=100 registered metrics reducing to a stated effective number at the song level (E44). Basis: Campbell & Fiske 1959, doi:10.1037/h0046016; Cronbach & Meehl 1955, doi:10.1037/h0040957; Basis: Yang & Lerch 2020, doi:10.1007/s00521-018-3849-7.
- **Falsifier**: A metric with a declared construct fails its known-groups contrast (AUC CI includes 0.5) or is non-monotone (Spearman rho across levels < 0.8); mean convergent correlation not above mean discriminant correlation (E44).
- **Baselines and ablations**: Planted level 0 (untouched) as baseline; shuffled level labels as permutation null; a constant and a random metric as known-bad controls; per-family split as the MTMM method factor.
- **Cost class**: offline (0 USD)
- **Why worth building**: C13 says construct capture must be checked per metric, and only 5 of about 110 have been; the paper counts metrics without saying how many measure distinct things. Limits stated up front: planted levels and construct labels are written by agents from definitions, so E43 shows sensitivity to constructed quantities only, and E44's convergent-discriminant contrast rests on declared constructs over 24 songs.
- **Results back to the paper**: Support: C13 cites per-metric known-groups, monotonicity and the effective number with intervals. Null: metrics listed as unchecked or undetermined on their cards. Contrary: failing or redundant metrics named; the metric count in the paper is replaced by the effective number.
- **Features**: R6-145 Graded construct planting classes in the one planted-fixture generator (frozen before metric changes), R6-146 Construct-validity statistics toolkit, R6-147 Metric documentation cards, R6-148 E43 known-groups and graded sensitivity of metrics to their constructs, R6-149 E44 multitrait-multimethod matrix and effective number of metrics, R6-150 Validity results into metric cards and paper tables
- **Experiments**: E43, E44

### T26 - Performance, latency and cost model

- **Claims and reasons served**: C11-R3, C12-R1, C12-R2, C20-R4 (and manuscript limitation 13: no systems measurements)
- **Hypothesis**: A cost and token model fitted on the recorded Round 5 ledger predicts held-out per-call USD better than the naive and worst-case rules with calibrated intervals (E45), and the offline pipeline scales near-linearly in notes with budgets that CI enforces (E46).
- **Falsifier**: E45: per-call MAPE not lower than the naive per-call mean (Holm-adjusted bootstrap CI of the difference includes 0) or 80% interval coverage outside 0.70..0.90; E46: lower CI bound of the full-pipeline log-log slope above 1.2.
- **Baselines and ablations**: Worst-case reservation rule (shipped preflight), naive per-call mean and max_tokens-based rule; leave-one-target-out and time-ordered splits; per-stage scaling sweeps; same-host repeat as noise floor.
- **Cost class**: offline (0 USD)
- **Why worth building**: The paper cites caps, shares and reservation but never measures whether spend or duration can be forecast, records no per-call latency, and reports no systems measurements beyond command wall time.
- **Results back to the paper**: Support: C11/C12 cite a calibrated forecast with its error and C20 cites a measured scaling census on one stated host. Null: forecast error not distinguished from the naive rule; caps stay fixed defaults. Contrary: the model is worse than the naive rule or a stage is superlinear; reported, the forecast is not shipped as guidance and a bug is filed.
- **Features**: R6-151 Headless performance benchmark suite for engines, analysis and the song pipeline, R6-152 Performance regression budgets in CI, R6-153 Token and cost model with ledger import, R6-154 Run forecast before dispatch and cap suggestions, R6-155 Per-call latency model from audit and ledger records, R6-156 E45 cost model calibration against the Round 5 ledger, R6-157 E46 performance scaling census
- **Experiments**: E45, E46

### T27 - Critique and explanation faithfulness

- **Claims and reasons served**: C04-R3, C05-R1, C06-R1, C06-R4
- **Hypothesis**: Critique statements can be mapped to measured metric facts and locators; the independent critic mentions planted faults and stops after the fix (E47); the checker recovers the labels of statements from a separate frozen generator, stored and mock LLM critiques carry a described unsupported-statement rate with its n, and findings are stable when local facts are unchanged (E48).
- **Falsifier**: E47: recall below 0.5 for a covered fault class or post-fix persistence upper bound above 0.2; E48: checker validation fails on the independently generated R6-211 set (recall of unsupported or contradicted statements below 0.9 or false-flag upper bound above 0.05).
- **Baselines and ablations**: Random-locator baseline; flag-threshold ablation (0.10/0.15/0.25); guard-fact detector arm; faithful vs planted-unsupported mock scripts; a separate frozen statement generator (R6-211) for checker validation; stored Round 5 critiques from the R6-108 corpus, described with their n.
- **Cost class**: offline (0 USD)
- **Why worth building**: The paper says LLM critic roles add nothing claimed beyond deterministic analyzers, yet no check verifies that critique text matches measurements, and the deterministic critic misled on 2 of 4 songs in the MCP trial.
- **Results back to the paper**: Support: C04/C06 cite measured fault recall and an unsupported-statement rate with intervals. Null: rates reported with wide intervals and the claim says support is unmeasured beyond literal facts. Contrary: the critic misses planted faults or LLM critiques are mostly unsupported; C04-R3/C06-R4 are narrowed and the guard is made default.
- **Features**: R6-158 Critique statement splitter with a recall test on real stored text, R6-159 Critique-check studio command, MCP tool and commentary guard, R6-160 Stored Round 5 critique subset of the R6-108 corpus, R6-161 Counterfactual planted-fault critique harness, R6-162 Explanation consistency across seeds and repeats, R6-163 E47 critique counterfactual fault recall, R6-164 E48 unsupported-statement rate and explanation consistency, R6-210 Critique fact matcher and support labeller, R6-211 Frozen critique statement generator for checker validation
- **Experiments**: E47, E48

### T28 - MGL language robustness and formal semantics

- **Claims and reasons served**: C01-R2, C05-R3, C05-R1, C06-R1, C02-R4, C03-R3, C03-R4, C11-R4, C20-R1, C20-R3, C20-R4, C09-R4
- **Hypothesis**: MGL is a published, machine-readable language: grammar-derived sentences parse, every input fails in bounded time with stable diagnostics, formatting is idempotent and round-trips (E49), every error carries a code, locator and fix hint, and richer diagnostic information raises one-turn mechanical repair success on seeded and mined errors (E50). Basis: Hanford 1970, doi:10.1147/sj.94.0242; Purdom 1972, doi:10.1007/BF01932308; Godefroid, Kiezun & Levin 2008, doi:10.1145/1375581.1375607; Aschermann et al. 2019, doi:10.14722/ndss.2019.23412; Basis: Traver 2010, doi:10.1155/2010/602570; Becker et al. 2016, doi:10.1080/08993408.2016.1225464; Becker et al. 2019, doi:10.1145/3344429.3372508.
- **Falsifier**: A crash, timeout or unbounded diagnostic on any generated input, a grammar-derived sentence the parser rejects, a non-idempotent format (E49), or no repair gain from hints and fixes over locator-only diagnostics (E50).
- **Baselines and ablations**: MG-166 byte-mutation fuzzer at matched case count; uniform (not coverage-guided) grammar expansion; locator-only and code-only diagnostics as information ablations; stored Round 5 repair turns as an observational replay stratum, run only for cells the E33 census binds exactly (coverage reported).
- **Cost class**: offline (0 USD)
- **Why worth building**: C01-R2 rests on a typed, parse-checked plan making malformed output detectable, and C05-R3 on validation with fix hints; neither the parser's robustness beyond mutation nor the value of hints has been measured, and the text grammar agents would need is incomplete (31 of 51 keywords).
- **Results back to the paper**: Support: C01/C05 may say the language was fuzzed from its published grammar with counts and bounds, and that hints and fixes measurably help a mechanical repairer. Null: hints reported as present but of unshown benefit. Contrary: crashing or drifting productions named; C05-R3 narrowed to codes whose hints work.
- **Features**: R6-166 Machine-readable MGL text grammar generated from the parser, R6-167 Grammar-based sentence generator and fuzz harness, R6-168 Formatter idempotence and parse-format round-trip property suite, R6-169 Diagnostic code registry and diagnostic-quality census, R6-170 Machine-applicable fixes for the most frequent diagnostics, R6-171 MGL semantic versioning contract and migration test corpus, R6-172 LLM-plan diagnostic taxonomy from stored Round 5 attempts, R6-173 Agent-facing MGL studio commands and grammar bundle, R6-174 E49 MGL grammar-fuzz census, R6-175 E50 diagnostic information and fix effectiveness in a repair loop
- **Experiments**: E49, E50

### T29 - Music-theory checker validation

- **Claims and reasons served**: C15-R1, C15-R4, C03-R1, C03-R3, C02-R3, C17-R3, C13-R1, C01-R3, C01-R4, C20-R2
- **Hypothesis**: The music-theory checks MidiGenesis uses (parallel fifths, parallel octaves and unisons, hidden (direct) fifths and octaves in the outer voices, voice crossing, spacing wider than an octave between adjacent upper voices, range against the instrument profile, unresolved leading tone, unresolved chordal seventh, and cadence type at phrase ends (authentic perfect and imperfect, half, plagal, deceptive), and key estimation) report located instances with measured precision and recall against labels known by construction (E51); a reference implementation built earlier from a frozen definitions spec gives a descriptive inter-implementation agreement figure, not an accuracy; and the single key module's notes_only mode, which R6-007 uses, is accurate on constructed passages and does not follow the declared chord map, while the shipped mode's chord-map dependence is measured (E52). Basis: Huron 2001, doi:10.1525/mp.2001.19.1.1; Basis: Krumhansl & Kessler 1982, doi:10.1037/0033-295X.89.4.334; Temperley 1999, doi:10.2307/40285812; Albrecht & Shanahan 2013, doi:10.1525/mp.2013.31.1.59.
- **Falsifier**: Any rule whose precision or recall upper Wilson bound is below 0.90 against construction labels (E51), notes_only key accuracy upper bound below 0.90 on the clear class, or notes_only chord-following above 0.10 (E52).
- **Baselines and ablations**: Reference implementation (Python, standard library, built from the frozen definitions spec before the product checkers); the existing tests/oracles/metric_family_oracle.py and hand-worked examples in the definitions spec as external anchors; a trivially permissive and a trivially strict checker as known-bad controls; Krumhansl-Kessler, Temperley and Albrecht-Shanahan profile variants; notes_only vs shipped key mode; bass weight 2.0 vs 1.0.
- **Cost class**: offline (0 USD)
- **Why worth building**: C15 and C03 say rules are checkable and hold by construction, and R6-007 uses a realised-key estimate as a non-circular check, yet no theory checker has an error rate and the shipped key estimate reads the chord map.
- **Results back to the paper**: Support: C15/C03 cite per-rule precision and recall with intervals; R6-007 cites the notes_only key accuracy. Null: rules listed as undetermined. Contrary: failing rules named and removed from evidence; notes_only classes that miss keys are named and R6-007 reports them as low confidence; the shipped mode is labelled circular where it follows the chord map.
- **Features**: R6-176 Frozen theory definitions spec and constructed labelled fixtures, R6-177 Single key-estimate module with shipped and notes-only modes, R6-178 Reference theory checkers built from the frozen definitions spec, R6-179 E51 theory-checker precision, recall and disagreement, R6-180 E52 key-estimation accuracy, agreement and chord-map circularity, R6-216 Located voice-leading checkers, R6-217 Located harmony and cadence checkers, R6-218 Studio theory CLI
- **Experiments**: E51, E52

### T30 - Claude Code sessions as experiment operators

- **Claims and reasons served**: C20-R1, C20-R2, C20-R3, C20-R4, C10-R1, C10-R3, C12-R1, C12-R3, C05-R1, C19-R1
- **Hypothesis**: A research-lead Claude Code session (desktop app Code tab first, terminal CLI equivalent) can write its own experiment scripts and MGL test songs and execute them against the studio through one capability-limited client and wrapper without its judgement entering the evidence: the recorded studio-client calls of each agent-authored script, replayed with no agent and no script, reproduce every non-volatile result hash and the hazards that would break that are caught by the freeze lint or the replay (E53); the per-worktree guard refuses every mechanically generated out-of-policy case with no false refusal of allowed authoring actions (E54); and the CLI and MCP routes give identical canonical results for every allowlisted studio command (E55).
- **Falsifier**: Any replay mismatch on a non-volatile field for a script that passed the freeze lint, any planted hazard script that passes both lint and replay, any generated out-of-policy case that starts a process or writes outside the experiment area, any allowed control refused, any change to .claude/settings.json or a non-identical settings.local.json after uninstall, or any CLI-vs-MCP difference in a canonical result, revision content hash or error class.
- **Baselines and ablations**: Script-driven run vs agent-free replay of its recorded client calls vs agent-free re-execution of the frozen script; same-build replay repeat; planted hazard scripts as positive controls; a naive prefix-match allowlist and each guard layer alone (hook only, wrapper only) as ablations; CLI repeat as the parity baseline; raw vs canonicalised MCP envelopes as an ablation of the canonicaliser.
- **Cost class**: offline (0 USD)
- **Why worth building**: The owner runs the Round 6 experiments from a Claude desktop app session whose research agent writes scripts and experiments for the studio through the new studio CLI. Without this layer the agent could edit a frozen entry or product code, change provider state, spend, call binaries directly or improvise a step, and the evidence would rest on its judgement. Least privilege and complete mediation (Saltzer and Schroeder 1975, doi:10.1109/PROC.1975.9939), capabilities (Dennis and Van Horn 1966, doi:10.1145/365230.365252) and a narrow agent-computer interface (Yang et al. 2024, arXiv:2405.15793) let the session author freely in its experiment area while every product action is mediated; preregistration by hash (Nosek et al. 2018, doi:10.1073/pnas.1708274114) and record and replay (Chen et al. 2015, doi:10.1145/2790077) make the agent removable from the evidence chain.
- **Results back to the paper**: Support: the method section may say research-session experiments were frozen before running, that their recorded studio calls replayed without the agent to identical hashes, and that the session could reach the product only through the listed commands. Null: not applicable (censuses). Contrary: mismatching scripts or escaping cases are named, results from those sessions are rerun by the agent-free pipeline (R6-076) before use, and the paper says agent operation was not shown to be safe for them.
- **Features**: R6-181 Operator session contract and machine-readable policy, R6-182 Operator wrapper: single capability-checked entry point, R6-183 Dry-run experiment planner and plan-hash binding, R6-184 Operator transcript as hash-chained evidence, R6-185 Deterministic agent-free operator replay, R6-186 Per-worktree Claude Code guard hook (authoring mode) with install and uninstall, R6-187 Project Claude Code skills: experiment-family runbooks, R6-188 Headless MCP route for studio commands in midigenesis_ws_mcp, R6-189 Route-neutral operator: MCP stdio client and canonical result hashing, R6-190 Operator evidence acceptance check and pipeline hand-off, R6-191 Out-of-policy case corpus generated from the policy grammar, frozen before the guard, R6-192 Pinned execution environment and scratch isolation for operator sessions, R6-193 E53 replay identity census of research-authored experiment scripts, R6-194 E54 guard refusal census on the generated out-of-policy corpus, R6-195 E55 CLI-vs-MCP route parity census, R6-196 Python studio client and experiment scaffold for research sessions, R6-197 Desktop-app operator setup and walkthrough
- **Experiments**: E53, E54, E55

## Phases and critical path

| Phase | Features |
|---|---|
| Round 6 bootstrap and experiment harness | R6-001, R6-002, R6-003, R6-004 |
| Round 6 research instruments | R6-005, R6-006, R6-007, R6-008, R6-009, R6-010, R6-011, R6-199 |
| Round 6 plan fields and seams | R6-012, R6-013, R6-014, R6-015, R6-016, R6-017, R6-200, R6-201 |
| Round 6 detector and validator calibration | R6-018, R6-019, R6-020, R6-021 |
| Round 6 reproducibility and persistence | R6-022, R6-023, R6-024, R6-025, R6-026 |
| Round 6 export and edit contracts | R6-027, R6-028, R6-029, R6-030, R6-031 |
| Round 6 provider arms (mock and replay) | R6-032, R6-033, R6-034, R6-035, R6-036, R6-037, R6-038, R6-039, R6-040, R6-041, R6-042, R6-198 |
| Round 6 telemetry and privacy | R6-043, R6-044, R6-045, R6-046, R6-047, R6-048 |
| Round 6 metric and selection honesty | R6-049, R6-050, R6-051, R6-052 |
| Round 6 plan ablation and album | R6-053, R6-054, R6-055, R6-056, R6-057 |
| Round 6 integration | R6-058, R6-059, R6-060 |
| Round 6 scriptable studio CLI | R6-061, R6-062, R6-063, R6-064, R6-065, R6-066, R6-067, R6-068, R6-069, R6-070, R6-071, R6-072, R6-073, R6-074, R6-075, R6-206, R6-207, R6-208, R6-209 |
| Round 6 autonomous evidence pipeline | R6-076, R6-077, R6-078, R6-079, R6-080, R6-087, R6-089, R6-090 |
| Round 6 paper provenance | R6-081, R6-082, R6-083, R6-084, R6-085, R6-086, R6-088 |
| Round 6 autonomous production loop | R6-091, R6-092, R6-093, R6-094, R6-095, R6-096, R6-097, R6-098 |
| Round 6 long-form and album coherence | R6-099, R6-100, R6-101, R6-102, R6-103, R6-104, R6-105, R6-219 |
| Round 6 record and replay provider arms | R6-106, R6-107, R6-108, R6-109, R6-110, R6-111, R6-112 |
| Round 6 agent tool-use safety | R6-113, R6-114, R6-115, R6-116, R6-117, R6-118, R6-119, R6-120 |
| Round 6 statistical honesty | R6-121, R6-122, R6-123, R6-124, R6-125, R6-126, R6-127, R6-128 |
| Round 6 executable red team | R6-129, R6-130, R6-131, R6-132, R6-133, R6-134, R6-135 |
| Round 6 metamorphic robustness | R6-136, R6-137, R6-138, R6-139, R6-140, R6-141, R6-142, R6-143, R6-144 |
| Round 6 metric construct validity | R6-145, R6-146, R6-147, R6-148, R6-149, R6-150 |
| Round 6 performance and cost model | R6-151, R6-152, R6-153, R6-154, R6-155, R6-156, R6-157 |
| Round 6 critique faithfulness | R6-158, R6-159, R6-160, R6-161, R6-162, R6-163, R6-164, R6-210, R6-211 |
| Round 6 MGL language robustness | R6-166, R6-167, R6-168, R6-169, R6-170, R6-171, R6-172, R6-173, R6-174, R6-175 |
| Round 6 music-theory checker validation | R6-176, R6-177, R6-178, R6-179, R6-180, R6-216, R6-217, R6-218 |
| Round 6 agent-session experiment harness | R6-181, R6-182, R6-183, R6-184, R6-185, R6-186, R6-187, R6-188, R6-189, R6-190, R6-191, R6-192, R6-193, R6-194, R6-195, R6-196, R6-197 |

Critical path (longest predecessor chain): R6-001 -> R6-004 -> R6-176 -> R6-178 -> R6-177 -> R6-007 -> R6-017 -> R6-037 -> R6-091 -> R6-092 -> R6-096 -> R6-103 -> R6-104 -> R6-057 -> R6-090 -> R6-060.

## Batch plan

At most 6 build or experiment features plus 2 research-only features per batch, no shared file area within a batch, and every predecessor in an earlier batch (checked by the validator). The lead refills slots as features merge, so batches are an order, not a schedule.

| Batch | Features |
|---|---|
| 1 | R6-001 (research-only) |
| 2 | R6-002 (build), R6-003 (build), R6-004 (research-only), R6-006 (build), R6-010 (build), R6-012 (build), R6-013 (build) |
| 3 | R6-015 (build), R6-018 (build), R6-023 (build), R6-025 (build), R6-027 (build), R6-029 (build), R6-058 (research-only) |
| 4 | R6-016 (build), R6-032 (build), R6-043 (build), R6-044 (build), R6-047 (build), R6-049 (build) |
| 5 | R6-019 (build), R6-034 (build), R6-035 (build), R6-036 (build), R6-061 (build), R6-084 (build) |
| 6 | R6-005 (build), R6-008 (build), R6-009 (build), R6-011 (build), R6-021 (experiment), R6-026 (experiment) |
| 7 | R6-020 (experiment), R6-022 (experiment), R6-028 (experiment), R6-033 (experiment), R6-046 (experiment), R6-048 (experiment) |
| 8 | R6-050 (experiment), R6-054 (experiment), R6-056 (build), R6-062 (build), R6-066 (build), R6-067 (build) |
| 9 | R6-068 (build), R6-069 (build), R6-076 (build), R6-085 (build), R6-086 (build), R6-099 (build), R6-206 (research-only) |
| 10 | R6-070 (build), R6-077 (build), R6-078 (build), R6-079 (build), R6-106 (build), R6-113 (build), R6-211 (research-only) |
| 11 | R6-074 (experiment), R6-080 (build), R6-081 (build), R6-082 (build), R6-089 (experiment), R6-107 (build) |
| 12 | R6-083 (build), R6-087 (experiment), R6-108 (build), R6-114 (build), R6-115 (build), R6-117 (build) |
| 13 | R6-063 (build), R6-088 (experiment), R6-109 (build), R6-119 (experiment), R6-120 (experiment), R6-121 (build), R6-160 (research-only) |
| 14 | R6-064 (build), R6-065 (build), R6-110 (build), R6-111 (build), R6-112 (experiment), R6-122 (build) |
| 15 | R6-039 (experiment), R6-040 (experiment), R6-042 (experiment), R6-116 (build), R6-123 (build), R6-124 (build) |
| 16 | R6-118 (experiment), R6-125 (build), R6-126 (build), R6-129 (build), R6-136 (build), R6-141 (build) |
| 17 | R6-127 (experiment), R6-132 (build), R6-137 (build), R6-138 (build), R6-142 (build), R6-145 (build) |
| 18 | R6-139 (build), R6-140 (build), R6-144 (experiment), R6-146 (build), R6-151 (build), R6-158 (build) |
| 19 | R6-143 (experiment), R6-147 (build), R6-148 (experiment), R6-149 (experiment), R6-152 (build), R6-153 (build) |
| 20 | R6-150 (research-only), R6-155 (build), R6-157 (experiment), R6-166 (build), R6-176 (build), R6-181 (build), R6-188 (build) |
| 21 | R6-156 (experiment), R6-167 (build), R6-171 (build), R6-178 (build), R6-182 (build), R6-191 (build) |
| 22 | R6-168 (build), R6-169 (build), R6-177 (build), R6-183 (build), R6-184 (build), R6-186 (build) |
| 23 | R6-007 (build), R6-014 (build), R6-030 (build), R6-172 (build), R6-185 (build), R6-192 (build) |
| 24 | R6-017 (build), R6-024 (experiment), R6-031 (experiment), R6-038 (experiment), R6-045 (build), R6-051 (experiment) |
| 25 | R6-037 (build), R6-052 (experiment), R6-053 (experiment), R6-059 (build), R6-100 (build), R6-130 (build) |
| 26 | R6-041 (experiment), R6-091 (build), R6-101 (build), R6-128 (experiment), R6-131 (build), R6-133 (build) |
| 27 | R6-092 (build), R6-093 (build), R6-095 (build), R6-135 (experiment), R6-154 (build), R6-170 (build) |
| 28 | R6-173 (build), R6-187 (build), R6-189 (build), R6-190 (build), R6-194 (experiment), R6-196 (build) |
| 29 | R6-174 (experiment), R6-175 (experiment), R6-193 (experiment), R6-195 (experiment), R6-197 (research-only), R6-198 (experiment), R6-199 (build) |
| 30 | R6-200 (build), R6-201 (build), R6-209 (build), R6-210 (build), R6-216 (build), R6-219 (build) |
| 31 | R6-055 (experiment), R6-071 (build), R6-102 (build), R6-159 (build), R6-161 (build), R6-162 (build) |
| 32 | R6-072 (research-only), R6-075 (experiment), R6-094 (build), R6-163 (experiment), R6-164 (experiment), R6-207 (build), R6-217 (build) |
| 33 | R6-096 (build), R6-208 (build), R6-218 (build) |
| 34 | R6-073 (experiment), R6-103 (build), R6-179 (experiment), R6-180 (experiment) |
| 35 | R6-097 (experiment), R6-098 (experiment), R6-104 (experiment), R6-105 (experiment) |
| 36 | R6-057 (experiment), R6-134 (experiment) |
| 37 | R6-090 (build) |
| 38 | R6-060 (build) |

## Optional extensions (outside the Round 6 pass)

None of these is run in Round 6 and none blocks a record; each would need a new owner decision or cap.

| Extension | Features | What the pass uses instead |
|---|---|---|
| Paid provider arms with new calls (E18-E21) | R6-038..R6-041 | readiness entries: mock arm plus coverage census (replay only on cells E33 binds exactly); E56 observational re-analysis of the MG-286 cells |
| Live local Qwen arm (E22) | R6-042 | readiness entry: mock arm plus coverage census; recorded Qwen seed spread in E56 |
| Third-party MIDI reader download (E07) | R6-028 | two in-house comparison methods |
| Second toolchain or machine (E01) and power-cut arm (E08) | R6-022, R6-026 | local census over repeats and two build configurations plus /fp ablation; process-kill arm |
| OS packet capture (E15) | R6-048 | loopback mock and in-process socket audit |

## Coverage of the gapped inventory reasons

Every reason with a gap in `inventory.md` maps to at least one feature; reasons with no gap are listed as exclusions.

| Reason | Gap type | Features | Themes |
|---|---|---|---|
| C01-R1 | both | R6-035, R6-038, R6-111, R6-130, R6-134, R6-141, R6-142, R6-144 | T20, T22, T24, T4 |
| C01-R2 | both | R6-021, R6-035, R6-038, R6-046, R6-066, R6-130, R6-166, R6-167, R6-168, R6-172, R6-173, R6-174, R6-175, R6-198 | T15, T22, T28, T4, T5, T9 |
| C01-R3 | both | R6-007, R6-017, R6-038, R6-064, R6-133, R6-135, R6-141, R6-142, R6-144, R6-177, R6-180 | T15, T2, T22, T24, T29, T4 |
| C01-R4 | both | R6-007, R6-130, R6-134, R6-177, R6-180, R6-218 | T2, T22, T29 |
| C02-R1 | experiment-missing | R6-024, R6-053, R6-130, R6-134 | T22, T3, T6 |
| C02-R2 | both | R6-016, R6-099, R6-133, R6-135 | T19, T22, T7 |
| C02-R3 | both | R6-013, R6-014, R6-055, R6-179, R6-200, R6-201, R6-217 | T29, T7 |
| C02-R4 | both | R6-037, R6-041, R6-066, R6-091, R6-097, R6-098, R6-169, R6-170, R6-175, R6-198 | T15, T18, T28, T4 |
| C03-R1 | experiment-missing | R6-035, R6-038, R6-110, R6-136, R6-140, R6-143, R6-179, R6-216 | T20, T24, T29, T4 |
| C03-R2 | both | R6-015, R6-054 | T7 |
| C03-R3 | both | R6-005, R6-130, R6-134, R6-139, R6-142, R6-144, R6-166, R6-173, R6-177, R6-216 | T2, T22, T24, T28, T29 |
| C03-R4 | both | R6-009, R6-022, R6-024, R6-064, R6-073, R6-106, R6-107, R6-109, R6-112, R6-168, R6-171, R6-174 | T15, T20, T28, T6 |
| C17-R1 | experiment-missing | R6-024, R6-053, R6-110, R6-130, R6-134 | T20, T22, T3, T6 |
| C17-R2 | software-missing | R6-012, R6-145, R6-148 | T25, T7 |
| C17-R3 | both | R6-007, R6-014, R6-055, R6-100, R6-130, R6-179, R6-200, R6-201, R6-217 | T19, T2, T22, T29, T7 |
| C17-R4 | both | R6-013, R6-054, R6-133, R6-135 | T22, T7 |
| C15-R1 | both | R6-049, R6-130, R6-176, R6-179, R6-216 | T12, T22, T29 |
| C15-R2 | both | R6-016, R6-020, R6-145, R6-148 | T25, T5, T7 |
| C15-R3 | both | R6-049, R6-053, R6-130, R6-134, R6-145, R6-148 | T12, T22, T25, T3 |
| C15-R4 | experiment-missing (software for a planner missing) | R6-053, R6-133, R6-135, R6-140, R6-143, R6-176, R6-178, R6-179, R6-216, R6-217, R6-218 | T22, T24, T29, T3 |
| C16-R1 | software-missing (partly) | R6-015, R6-054, R6-130 | T22, T7 |
| C16-R2 | experiment-missing | R6-049, R6-130, R6-134 | T12, T22 |
| C16-R3 | both | R6-015, R6-054, R6-133, R6-135, R6-140 | T22, T24, T7 |
| C16-R4 | software-missing (consistency) + experiment-missing | R6-049 | T12 |
| C18-R1 | both (paper statement stale) | R6-056, R6-057, R6-069, R6-103, R6-104 | T13, T15, T19 |
| C18-R2 | experiment-missing (+ software for error reporting) | R6-019, R6-020, R6-099, R6-103, R6-104, R6-105 | T19, T5 |
| C18-R3 | both | R6-056, R6-057, R6-100, R6-101, R6-103, R6-104, R6-133, R6-135 | T13, T19, T22 |
| C18-R4 | software-missing + experiment-missing | R6-056, R6-102, R6-103, R6-104, R6-105, R6-132, R6-134, R6-219 | T13, T19, T22 |
| C04-R1 | both | R6-034, R6-039, R6-065, R6-111, R6-131, R6-134 | T15, T20, T22, T4 |
| C04-R2 | both | R6-007 | T2 |
| C04-R3 | experiment-missing | R6-034, R6-039, R6-091, R6-158, R6-159, R6-160, R6-161, R6-162, R6-163, R6-164, R6-209, R6-210, R6-211 | T15, T18, T27, T4 |
| C04-R4 | both | R6-030, R6-031 | T11 |
| C05-R1 | both | R6-036, R6-040, R6-094, R6-113, R6-115, R6-116, R6-117, R6-118, R6-120, R6-131, R6-134, R6-158, R6-164, R6-173, R6-186, R6-188, R6-194, R6-195, R6-198, R6-210 | T18, T21, T22, T27, T28, T30, T4 |
| C05-R2 | experiment-missing | R6-021, R6-067 | T15, T5 |
| C05-R3 | experiment-missing | R6-021, R6-066, R6-113, R6-114, R6-119, R6-166, R6-167, R6-169, R6-170, R6-174, R6-175 | T15, T21, T28, T5 |
| C05-R4 | experiment-missing | R6-036, R6-040, R6-065, R6-108, R6-109, R6-112, R6-131 | T15, T20, T22, T4 |
| C06-R1 | both | R6-037, R6-041, R6-094, R6-097, R6-131, R6-134, R6-159, R6-161, R6-163, R6-169, R6-170, R6-172, R6-175, R6-209 | T15, T18, T22, T27, T28, T4 |
| C06-R2 | both | R6-017, R6-091, R6-133, R6-135 | T18, T22, T4 |
| C06-R3 | experiment-missing | R6-037, R6-041, R6-092, R6-097, R6-098, R6-131 | T18, T22, T4 |
| C06-R4 | both | R6-017, R6-037, R6-091, R6-097, R6-113, R6-115, R6-116, R6-118, R6-120, R6-158, R6-159, R6-160, R6-161, R6-162, R6-163, R6-164, R6-210, R6-211 | T18, T21, T27, T4 |
| C07-R1 | both | R6-030, R6-031, R6-067, R6-132, R6-134, R6-207 | T11, T15, T22 |
| C07-R2 | experiment-missing (the software exists; only an owner hardware power cut is missing) | R6-026, R6-068, R6-070, R6-074 | T14, T15 |
| C07-R3 | both | R6-029, R6-065, R6-067, R6-093, R6-115, R6-118, R6-120, R6-132, R6-134 | T11, T15, T18, T21, T22 |
| C07-R4 | both | R6-029, R6-067, R6-133, R6-135 | T11, T15, T22 |
| C08-R1 | experiment-missing (plus small software: surface import warnings and overlap edits) | R6-027, R6-028, R6-132 | T22, T8 |
| C08-R2 | experiment-missing | R6-028 | T8 |
| C08-R3 | both | R6-027 | T8 |
| C08-R4 | experiment-missing | R6-028, R6-069, R6-132, R6-134 | T15, T22, T8 |
| C09-R1 | experiment-missing | R6-026, R6-074, R6-132, R6-134 | T14, T15, T22 |
| C09-R2 | experiment-missing | R6-026, R6-068, R6-208 | T14, T15 |
| C09-R3 | both | R6-025, R6-068, R6-093 | T14, T15, T18 |
| C09-R4 | both | R6-023, R6-069, R6-171 | T15, T28, T6 |
| C20-R1 | experiment-missing (plus a small manifest fix) | R6-003, R6-022, R6-073, R6-078, R6-080, R6-087, R6-132, R6-134, R6-168, R6-185, R6-192, R6-193 | T15, T16, T22, T28, T30, T6 |
| C20-R2 | both | R6-005, R6-061, R6-062, R6-071, R6-073, R6-075, R6-096, R6-110, R6-136, R6-139, R6-140, R6-143, R6-178, R6-180, R6-182, R6-188, R6-189, R6-195, R6-196, R6-206, R6-207, R6-208, R6-218 | T15, T18, T2, T20, T24, T29, T30 |
| C20-R3 | experiment-missing (analysis) | R6-002, R6-022, R6-058, R6-070, R6-072, R6-076, R6-078, R6-082, R6-083, R6-084, R6-085, R6-088, R6-090, R6-121, R6-122, R6-123, R6-124, R6-125, R6-126, R6-127, R6-128, R6-129, R6-137, R6-143, R6-167, R6-174, R6-183, R6-185, R6-187, R6-190, R6-193, R6-196, R6-197 | T1, T15, T16, T17, T22, T23, T24, T28, T30, T6 |
| C20-R4 | both | R6-009, R6-024, R6-061, R6-064, R6-070, R6-074, R6-076, R6-077, R6-079, R6-080, R6-081, R6-087, R6-089, R6-090, R6-092, R6-093, R6-096, R6-106, R6-107, R6-108, R6-109, R6-112, R6-126, R6-133, R6-135, R6-157, R6-171, R6-181, R6-182, R6-183, R6-184, R6-185, R6-187, R6-189, R6-190, R6-193, R6-196 | T15, T16, T17, T18, T20, T22, T23, T26, T28, T30, T6 |
| C10-R1 | both | R6-047, R6-048, R6-063, R6-075, R6-132, R6-134, R6-188, R6-192, R6-195, R6-197 | T10, T15, T22, T30 |
| C10-R2 | both | R6-047, R6-132 | T10, T22 |
| C10-R3 | experiment-missing | R6-047, R6-048, R6-116, R6-118, R6-181, R6-186, R6-191, R6-194 | T10, T21, T30 |
| C10-R4 | experiment-missing (content census only) | R6-048, R6-106 | T10, T20 |
| C11-R1 | both | R6-042, R6-062, R6-063, R6-075, R6-111, R6-131, R6-134, R6-198, R6-206 | T15, T20, T22, T4 |
| C11-R2 | software-missing | R6-044, R6-114, R6-119 | T21, T9 |
| C11-R3 | software-missing | R6-043, R6-153, R6-155, R6-156 | T26, T9 |
| C11-R4 | experiment-missing (plus a small report tool) | R6-033, R6-043, R6-046, R6-108, R6-172 | T20, T28, T9 |
| C12-R1 | both | R6-045, R6-046, R6-063, R6-117, R6-120, R6-131, R6-134, R6-153, R6-154, R6-156, R6-181, R6-186, R6-191, R6-194 | T15, T21, T22, T26, T30, T9 |
| C12-R2 | both | R6-045, R6-117, R6-120, R6-154, R6-156 | T21, T26, T9 |
| C12-R3 | both | R6-033, R6-045, R6-046, R6-063, R6-075, R6-107, R6-182 | T15, T20, T30, T9 |
| C12-R4 | both | R6-017, R6-045, R6-092, R6-094, R6-098, R6-131 | T18, T22, T4, T9 |
| C13-R1 | both | R6-006, R6-050, R6-069, R6-131, R6-136, R6-137, R6-138, R6-139, R6-143, R6-145, R6-146, R6-147, R6-148, R6-149, R6-150, R6-176, R6-177, R6-178, R6-179, R6-180, R6-199 | T12, T15, T2, T22, T24, T25, T29 |
| C13-R2 | experiment-missing | R6-049, R6-125, R6-128, R6-147, R6-150 | T12, T23, T25 |
| C13-R3 | both | R6-012, R6-051, R6-095, R6-131, R6-134 | T12, T18, T22, T7 |
| C13-R4 | both | R6-005, R6-050, R6-082, R6-121, R6-122, R6-124, R6-127, R6-128, R6-133, R6-135, R6-146, R6-149 | T12, T17, T2, T22, T23, T25 |
| C14-R1 | both | R6-010, R6-052, R6-123, R6-124, R6-133, R6-135, R6-146, R6-147, R6-149, R6-150 | T12, T22, T23, T25 |
| C14-R2 | both | R6-010, R6-052, R6-095, R6-131, R6-134, R6-149 | T12, T18, T22, T25 |
| C14-R3 | both | R6-011, R6-019, R6-020, R6-095 | T18, T2, T5 |
| C14-R4 | experiment-missing | R6-010, R6-052, R6-125, R6-128 | T12, T23 |
| C19-R1 | both | R6-003, R6-079, R6-081, R6-184 | T16, T17, T30, T6 |
| C19-R2 | both | R6-008, R6-020, R6-102, R6-105, R6-132, R6-134, R6-219 | T19, T2, T22, T5 |
| C19-R3 | software-missing | R6-008, R6-132 | T2, T22 |

## Exclusions and paper-side items

- C19-R4 (gap type none): no engineering work; the paper must keep R4 tied to 'not merit' only.
- G13 paper text vs code drift (C18 album layer exists, C12-R3 5xx retry, C11 newest Opus, C20 vs C09 recording, C16 hard tempo tolerance, C14 front ordering, C07 section-lock grain, C19 version grain, C10 tool-result redaction, C08 MusicXML drops and the scope items): handed to the research lead on 2026-12-03 as a paper fix; engineering features above change the code side only where the inventory found a defect.

## Honest limits

- No listening tests and no participants: every measure is a symbolic diagnostic, never a quality claim.
- Offline results hold for the recorded toolchain, build configurations and machine only; E01 tests two build configurations of one toolchain on one machine, not other compilers or machines.
- Round 5 stored provider metadata, not reply bodies, for most arms, and none of the RQ01/RQ04/RQ05 arms ran on the R6-004 briefs: E18-E22 are readiness entries whose replay arms run only on cells the E33 census binds exactly, and they end `not_estimable` with the coverage table when nothing binds. The only LLM comparison with data is E56, an observational re-analysis of the MG-286 cells (30 prompts, one model version per provider, one prompt kit), which holds only for those recorded runs and is not RQ01.
- Mock-arm results check the pipeline only and are never reported as model results.
- Detector error rates are against planted transforms from our own fixtures, not human-annotated corpora.
- Human-reference bands use published statistics with their own definitions; mismatched measures are refused, so some metrics will have no band.
- The plan assumes Round 5 as gated at 85739b61; any Round 5 change after that is a divergence to note.
