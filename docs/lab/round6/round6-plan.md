# Round 6 plan: evidence for the paper's claims (RP-159)

Research proposal for the owner's decision; it stays backlog until the owner starts Round 6. Research writes plans only; engineering builds and runs everything below as Round 6 features after the owner starts the round.

- Features: 60 (placeholder ids R6-001..R6-060), in 14 themes and 12 batches.
- Experiments: 22 preregistered entries, 17 offline, 4 capped, 1 local-model.
- Baseline: Round 5 merged code (about 75%% implemented, owner 2026-12-03), credited as merged-not-gated; root predecessor MG-643.
- Note 2026-12-03 (later): "merged-not-gated" is superseded. On `origin/main` a3408665 the engineering ledger records 28 of 32 Round 5 features (MG-612..643) as pass at the batch gate on main a3408665, 2026-12-03; MG-638, MG-639 and MG-643 are pending and MG-642 is in progress. Passing a gate is not an evaluation; nothing in this plan treats it as evidence for a claim.
- Inputs: `inventory.md` (RP-158: 20 claims x 4 reasons vs code). Artefacts: `ledger-proposal.json` (RP-160), `prompts.md` (RP-161, one file, eight Spec Kit prompts per feature), `experiments-r6.md` (RP-162). All four are rendered from one table by `tools/build_proposal.py` and checked by `tools/validate_round6.py`.

## Golden principles (binding for every Round 6 feature)

1. Preregister: every experiment has a frozen entry (hash in the manifest before the first run); deviations are logged.
2. State the falsifier; include baselines and ablations (plan vs no plan; procedural vs learned vs checked-LLM realiser).
3. Fixed seeds, pinned builds, sha256 hashes and manifests; the compiler is recorded.
4. Report null and contrary results like supporting ones; a feature is done when its analysis ran, not when it supports.
5. No fabricated listening and no human-participant study; metrics are diagnostics, not quality judgements.
6. Independent fixtures, no copied music, no artist imitation.
7. Measure before claiming benefit (new modes stay opt-in until their experiment reports).
8. Offline by default; no silent provider fallback; no automatic resend of uncertain requests; no spend without a new owner cap; mock arm first.
9. `mg_core` stays Qt-free.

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
- **Hypothesis**: Capabilities the paper cites (adherence, screen, full registry, seed variance, validity status) work from the shipped CLI and MCP, not only from tests.
- **Falsifier**: A planted mismatch passes the adherence check, the key check reads the declared field, or a screen report omits detector or threshold.
- **Baselines and ablations**: Current test-only functions on the same planted fixtures.
- **Cost class**: offline (0 USD)
- **Why worth building**: Closes G2 (test-only capabilities) and makes the X-series experiments runnable by any user.
- **Results back to the paper**: Support: claims may say the checks are product features. Null: claims say test-harness only. Contrary: a check fails planted cases and the claim is narrowed.
- **Features**: R6-005 analyze --all --seeds, R6-006 Per-metric validity record, R6-007 Adherence instrument in CLI and MCP, R6-008 Originality screen as a product command, R6-011 Lab command surface for library-only capabilities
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

### T4 - Realiser and agent comparisons (mock first, capped)

- **Claims and reasons served**: C01-R1, C01-R2, C01-R3, C03-R1, C04-R1, C04-R3, C05-R1, C05-R4, C06-R1..R4, C02-R4, C11-R1, C12-R4
- **Hypothesis**: An LLM plan compiled by engines satisfies stacked constraints more often than checked direct notes (E18); roles beat one agent at matched budget (E19); tools improve fault localisation (E20); located repair beats resampling (E21).
- **Falsifier**: Per entry: A does not beat C (E18); roles not better (E19); tools not better (E20); repair not better (E21); spread > 0.2 (E22).
- **Baselines and ablations**: Checked direct-notes arm with best-of-k at matched calls; single agent with the same tools and budget; no-tools and precomputed-facts arms; resample and self-critique arms; offline parser plan.
- **Cost class**: mock arm 0 USD; paid arms capped (new owner cap); Qwen arm local-model (owner LM Studio approval)
- **Why worth building**: G1: no confirmatory experiment has an LLM arm; RQ01, RQ04, RQ05 and RQ11 are blocked. The red team's main counterargument (checking without a plan) is answered only by E18.
- **Results back to the paper**: Support: claims may cite the comparison for the pinned models. Null: claims say not distinguished at this n. Contrary: claims are revised (for example C01 credits checking rather than the plan).
- **Features**: R6-017 Brief-constraint re-check gate, R6-032 Mock LLM provider for dry runs, R6-034 Single-agent arm, R6-035 Direct-notes and checked-LLM arms, R6-036 Seeded-fault diagnosis harness, R6-037 Repair, resample and self-critique arms, R6-038 E18 RQ01 plan vs direct notes vs checked LLM (capped), R6-039 E19 RQ04 roles vs single agent (capped), R6-040 E20 RQ05 seeded-fault diagnosis (capped), R6-041 E21 repair vs resample vs self-critique (capped), R6-042 E22 local Qwen configuration spread
- **Experiments**: E18, E19, E20, E21, E22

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
- **Hypothesis**: Offline realisation is byte-identical across two toolchains and machines (E01), and recorded LLM plans re-realise exactly (E16).
- **Falsifier**: Any SMF mismatch between the two toolchains not explained by a recorded flag; any mismatch for a stored plan on its recording build.
- **Baselines and ablations**: Same-build repeat; /fp:fast probe build as ablation.
- **Cost class**: offline (0 USD); optional owner second machine
- **Why worth building**: G5: repeatability rests on one machine and one build; the compiler is not recorded.
- **Results back to the paper**: Support: C20 widens to the two recorded toolchains. Null: n/a (census). Contrary: C20 narrows to one build and names the engines.
- **Features**: R6-003 Build provenance in manifests and per-revision engine version, R6-009 Plan replay and reproduce for MGL songs, R6-022 E01 cross-compiler and cross-machine determinism, R6-023 Archive data-only renders and cross-version fixture, R6-024 E16 re-realisation of recorded LLM plans
- **Experiments**: E01, E16

### T7 - Plan-field realisation and seams

- **Claims and reasons served**: C17-R2, C17-R4, C02-R2, C02-R3, C15-R2, C03-R2, C16-R1, C16-R3, C17-R3, C13-R3
- **Hypothesis**: Declared plan fields (TENSION, CADENCE, recurrence ceiling) and parameters are realised or reported; parameters act monotonically (E03); boundary-aware engines improve seams (E17).
- **Falsifier**: Median Spearman rho < 0.9 or a dead zone (E03); no seam improvement (E17); any declared field silently ignored.
- **Baselines and ablations**: Current engines; shuffled pairing of set and measured values; within-section non-inferiority.
- **Cost class**: offline (0 USD)
- **Why worth building**: G6, G7, G11: fields are declared but not realised, and values are silently dropped.
- **Results back to the paper**: Support: C16/C17 cite realised fields. Null: fields listed as declared only. Contrary: parameter text corrected.
- **Features**: R6-012 Recurrence ceilings and guards on campaigns, R6-013 TENSION and CADENCE realisation, R6-014 Boundary-aware engines and seam metrics, R6-015 Parameter integrity: density, energy and integer checks, R6-016 Development detector, R6-054 E03 X3b parameter adherence, R6-055 E17 seam baseline
- **Experiments**: E03, E17

### T8 - Export fidelity

- **Claims and reasons served**: C08-R1, C08-R2, C08-R3, C08-R4
- **Hypothesis**: Every export difference is enumerated in a drop report and confirmed by two comparison methods (E07).
- **Falsifier**: Any difference found by the diff but absent from the drop report.
- **Baselines and ablations**: Exact event diff and onset/pitch F1; optional third-party reader arm (owner download approval).
- **Cost class**: offline (0 USD); optional download needs owner approval
- **Why worth building**: G7: silent drops on MusicXML and SMF paths; the preregistered roundtrip was never run.
- **Results back to the paper**: Support: C08 says differences are enumerable. Contrary: C08 narrowed.
- **Features**: R6-027 Package export fidelity report, R6-028 E07 MIDI roundtrip and optional third-party reader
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
- **Baselines and ablations**: Logging loopback mock; optional owner-run OS packet capture.
- **Cost class**: offline (0 USD); packet capture optional and owner-run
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
- **Hypothesis**: A shared album bible raises cross-track motif links over independent tracks, and the arc check beats a shuffled-order baseline (E12).
- **Falsifier**: Link rate not higher with the bible (p >= 0.05).
- **Baselines and ablations**: Independent tracks; shuffled track order.
- **Cost class**: offline (0 USD)
- **Why worth building**: The paper says no album layer exists, but one exists; its constraints are declared and not checked.
- **Results back to the paper**: Support: C18 cites offline coherence effects. Null: album layer described as declared constraints. Contrary: reported.
- **Features**: R6-056 Album checks: palette, signature, arc baseline and order profiles, R6-057 E12 RQ18 offline album experiment
- **Experiments**: E12

### T14 - Persistence measurement

- **Claims and reasons served**: C09-R1, C09-R2, C09-R3, C07-R2
- **Hypothesis**: No accepted revision is lost under abrupt process termination over real histories (E08).
- **Falsifier**: Any accepted revision lost or corrupted.
- **Baselines and ablations**: Kill points sampled uniformly over commit, autosave, promote and merge; optional owner power-cut arm.
- **Cost class**: offline (0 USD)
- **Why worth building**: Persistence is designed but not measured; promotion and merge cannot be scripted.
- **Results back to the paper**: Support: C09 cites recovery with interval (process kill, not power loss). Contrary: C09 corrected and a bug filed.
- **Features**: R6-025 CLI and MCP promote and merge, R6-026 E08 kill-and-recover over real histories
- **Experiments**: E08

## Phases and critical path

| Phase | Features |
|---|---|
| Round 6 bootstrap and experiment harness | R6-001, R6-002, R6-003, R6-004 |
| Round 6 research instruments | R6-005, R6-006, R6-007, R6-008, R6-009, R6-010, R6-011 |
| Round 6 plan fields and seams | R6-012, R6-013, R6-014, R6-015, R6-016, R6-017 |
| Round 6 detector and validator calibration | R6-018, R6-019, R6-020, R6-021 |
| Round 6 reproducibility and persistence | R6-022, R6-023, R6-024, R6-025, R6-026 |
| Round 6 export and edit contracts | R6-027, R6-028, R6-029, R6-030, R6-031 |
| Round 6 provider arms (mock first, capped) | R6-032, R6-033, R6-034, R6-035, R6-036, R6-037, R6-038, R6-039, R6-040, R6-041, R6-042 |
| Round 6 telemetry and privacy | R6-043, R6-044, R6-045, R6-046, R6-047, R6-048 |
| Round 6 metric and selection honesty | R6-049, R6-050, R6-051, R6-052 |
| Round 6 plan ablation and album | R6-053, R6-054, R6-055, R6-056, R6-057 |
| Round 6 integration | R6-058, R6-059, R6-060 |

Critical path (longest predecessor chain): R6-001 -> R6-004 -> R6-018 -> R6-036 -> R6-040 -> R6-060.

## Batch plan

At most 6 build or experiment features plus 2 research-only features per batch, no shared file area within a batch, and every predecessor in an earlier batch (checked by the validator). The lead refills slots as features merge, so batches are an order, not a schedule.

| Batch | Features |
|---|---|
| 1 | R6-001 (research-only) |
| 2 | R6-002 (build), R6-003 (build), R6-004 (research-only), R6-005 (build), R6-006 (build), R6-007 (build), R6-008 (build) |
| 3 | R6-009 (build), R6-010 (build), R6-011 (build), R6-012 (build), R6-013 (build), R6-015 (build), R6-058 (research-only) |
| 4 | R6-014 (build), R6-016 (build), R6-017 (build), R6-018 (build), R6-021 (experiment), R6-022 (experiment) |
| 5 | R6-019 (build), R6-023 (build), R6-024 (experiment), R6-025 (build), R6-027 (build), R6-029 (build) |
| 6 | R6-020 (experiment), R6-026 (experiment), R6-028 (experiment), R6-030 (build), R6-032 (build), R6-043 (build) |
| 7 | R6-031 (experiment), R6-033 (experiment), R6-034 (build), R6-035 (build), R6-036 (build), R6-037 (build) |
| 8 | R6-038 (experiment), R6-039 (experiment), R6-040 (experiment), R6-041 (experiment), R6-042 (experiment), R6-044 (build) |
| 9 | R6-045 (build), R6-046 (experiment), R6-047 (build), R6-049 (build), R6-050 (experiment), R6-051 (experiment) |
| 10 | R6-048 (experiment), R6-052 (experiment), R6-053 (experiment), R6-054 (experiment), R6-055 (experiment), R6-056 (build) |
| 11 | R6-057 (experiment), R6-059 (build) |
| 12 | R6-060 (build) |

## Owner-gated items and what runs without them

| Item | Features | Runs without the owner decision |
|---|---|---|
| Owner decision: a new spend cap for this experiment (the remaining Round 5 cap is not reused); the mock arm (0 USD) runs without it | R6-038 | mock arm (0 USD) and all instruments |
| Owner decision: a new spend cap for this experiment (the remaining Round 5 cap is not reused); the mock arm (0 USD) runs without it | R6-039 | mock arm (0 USD) and all instruments |
| Owner decision: a new spend cap for this experiment (the remaining Round 5 cap is not reused); the mock arm (0 USD) runs without it | R6-040 | mock arm (0 USD) and all instruments |
| Owner decision: a new spend cap for this experiment (the remaining Round 5 cap is not reused); the mock arm (0 USD) runs without it | R6-041 | mock arm (0 USD) and all instruments |
| Owner decision: LM Studio approval for each local Qwen run; the mock arm runs without it | R6-042 | mock arm (0 USD) and all instruments |
| Optional third-party reader download (E07) | R6-028 | default roundtrip with two in-house comparison methods |
| Optional second physical machine and power-cut arms (E01, E08) | R6-022, R6-026 | CI runner as second machine; process-kill arm |
| Optional OS packet capture (E15) | R6-048 | loopback mock and process audit |
| Starting Round 6 at all | R6-001 | nothing; this plan stays backlog |

## Coverage of the gapped inventory reasons

Every reason with a gap in `inventory.md` maps to at least one feature; reasons with no gap are listed as exclusions.

| Reason | Gap type | Features | Themes |
|---|---|---|---|
| C01-R1 | both | R6-035, R6-038 | T4 |
| C01-R2 | both | R6-021, R6-035, R6-038, R6-046 | T4, T5, T9 |
| C01-R3 | both | R6-007, R6-017, R6-038 | T2, T4 |
| C01-R4 | both | R6-007 | T2 |
| C02-R1 | experiment-missing | R6-053 | T3 |
| C02-R2 | both | R6-016 | T7 |
| C02-R3 | both | R6-013, R6-014, R6-055 | T7 |
| C02-R4 | both | R6-037, R6-041 | T4 |
| C03-R1 | experiment-missing | R6-035, R6-038 | T4 |
| C03-R2 | both | R6-015, R6-054 | T7 |
| C03-R3 | both | R6-005 | T2 |
| C03-R4 | both | R6-009, R6-022, R6-024 | T6 |
| C17-R1 | experiment-missing | R6-053 | T3 |
| C17-R2 | software-missing | R6-012 | T7 |
| C17-R3 | both | R6-007, R6-014, R6-055 | T2, T7 |
| C17-R4 | both | R6-013, R6-054 | T7 |
| C15-R1 | both | R6-049 | T12 |
| C15-R2 | both | R6-016, R6-020 | T5, T7 |
| C15-R3 | both | R6-049, R6-053 | T12, T3 |
| C15-R4 | experiment-missing (software for a planner missing) | R6-053 | T3 |
| C16-R1 | software-missing (partly) | R6-015, R6-054 | T7 |
| C16-R2 | experiment-missing | R6-049 | T12 |
| C16-R3 | both | R6-015, R6-054 | T7 |
| C16-R4 | software-missing (consistency) + experiment-missing | R6-049 | T12 |
| C18-R1 | both (paper statement stale) | R6-056, R6-057 | T13 |
| C18-R2 | experiment-missing (+ software for error reporting) | R6-019, R6-020, R6-057 | T13, T5 |
| C18-R3 | both | R6-056, R6-057 | T13 |
| C18-R4 | software-missing + experiment-missing | R6-056, R6-057 | T13 |
| C04-R1 | both | R6-034, R6-039 | T4 |
| C04-R2 | both | R6-007 | T2 |
| C04-R3 | experiment-missing | R6-034, R6-039 | T4 |
| C04-R4 | both | R6-030, R6-031 | T11 |
| C05-R1 | both | R6-036, R6-040 | T4 |
| C05-R2 | experiment-missing | R6-021 | T5 |
| C05-R3 | experiment-missing | R6-021 | T5 |
| C05-R4 | experiment-missing | R6-036, R6-040 | T4 |
| C06-R1 | both | R6-037, R6-041 | T4 |
| C06-R2 | both | R6-017 | T4 |
| C06-R3 | experiment-missing | R6-037, R6-041 | T4 |
| C06-R4 | both | R6-017, R6-037 | T4 |
| C07-R1 | both | R6-030, R6-031 | T11 |
| C07-R2 | experiment-missing (the software exists; only an owner hardware power cut is missing) | R6-026 | T14 |
| C07-R3 | both | R6-029 | T11 |
| C07-R4 | both | R6-029 | T11 |
| C08-R1 | experiment-missing (plus small software: surface import warnings and overlap edits) | R6-027, R6-028 | T8 |
| C08-R2 | experiment-missing | R6-028 | T8 |
| C08-R3 | both | R6-027 | T8 |
| C08-R4 | experiment-missing | R6-028 | T8 |
| C09-R1 | experiment-missing | R6-026 | T14 |
| C09-R2 | experiment-missing | R6-026 | T14 |
| C09-R3 | both | R6-025 | T14 |
| C09-R4 | both | R6-023 | T6 |
| C20-R1 | experiment-missing (plus a small manifest fix) | R6-003, R6-022 | T6 |
| C20-R2 | both | R6-005 | T2 |
| C20-R3 | experiment-missing (analysis) | R6-002, R6-022, R6-058 | T1, T6 |
| C20-R4 | both | R6-009, R6-024 | T6 |
| C10-R1 | both | R6-047, R6-048 | T10 |
| C10-R2 | both | R6-047 | T10 |
| C10-R3 | experiment-missing | R6-047, R6-048 | T10 |
| C10-R4 | experiment-missing (content census only) | R6-048 | T10 |
| C11-R1 | both | R6-042 | T4 |
| C11-R2 | software-missing | R6-044 | T9 |
| C11-R3 | software-missing | R6-043 | T9 |
| C11-R4 | experiment-missing (plus a small report tool) | R6-033, R6-043, R6-046 | T9 |
| C12-R1 | both | R6-045, R6-046 | T9 |
| C12-R2 | both | R6-045 | T9 |
| C12-R3 | both | R6-033, R6-045, R6-046 | T9 |
| C12-R4 | both | R6-017, R6-045 | T4, T9 |
| C13-R1 | both | R6-006, R6-050 | T12, T2 |
| C13-R2 | experiment-missing | R6-049 | T12 |
| C13-R3 | both | R6-012, R6-051 | T12, T7 |
| C13-R4 | both | R6-005, R6-050 | T12, T2 |
| C14-R1 | both | R6-010, R6-052 | T12 |
| C14-R2 | both | R6-010, R6-052 | T12 |
| C14-R3 | both | R6-011, R6-019, R6-020 | T2, T5 |
| C14-R4 | experiment-missing | R6-010, R6-052 | T12 |
| C19-R1 | both | R6-003 | T6 |
| C19-R2 | both | R6-008, R6-020 | T2, T5 |
| C19-R3 | software-missing | R6-008 | T2 |

## Exclusions and paper-side items

- C19-R4 (gap type none): no engineering work; the paper must keep R4 tied to 'not merit' only.
- G13 paper text vs code drift (C18 album layer exists, C12-R3 5xx retry, C11 newest Opus, C20 vs C09 recording, C16 hard tempo tolerance, C14 front ordering, C07 section-lock grain, C19 version grain, C10 tool-result redaction, C08 MusicXML drops and the scope items): handed to the research lead on 2026-12-03 as a paper fix; engineering features above change the code side only where the inventory found a defect.

## Honest limits

- No listening tests and no participants: every measure is a symbolic diagnostic, never a quality claim.
- Offline results hold for the recorded builds and machines only, unless E01 extends them.
- LLM results hold for the pinned model ids, prompts and dates of the run; capped arms are pilot-scale (power about 0.6-0.7 stated in each entry) and may end at the cap with partial n, which is reported.
- Detector error rates are against planted transforms from our own fixtures, not human-annotated corpora.
- Human-reference bands use published statistics with their own definitions; mismatched measures are refused, so some metrics will have no band.
- The plan assumes Round 5 merges as in tree; any Round 5 change after 2026-12-03 is a divergence to note.
