"""Round 6 theme narratives (RP-159). Rendered into docs/lab/round6/round6-plan.md."""

OFF = "offline (0 USD)"
T = {}


def th(t, claims, hyp, fals, base, cost, why, back):
    T[t] = dict(claims=claims, hyp=hyp, fals=fals, base=base, cost=cost, why=why, back=back)


th("T1", "All claims (method), C20-R3",
   "A single runner that freezes each entry, pins binaries and reports every outcome removes analysis choices after data are seen.",
   "A registered run whose analysis differs from the frozen entry without a logged deviation, or a result file lacking outcome, interval or MDE.",
   "Round 5 practice (per-experiment scripts) as the comparison point; runner self-test with planted null.",
   OFF, "Every other theme's evidence depends on it; it turns the paper's method section into a checked procedure.",
   "Support: the paper can say all Round 6 results were preregistered and frozen. Null/contrary: not applicable (infrastructure); any deviation is reported next to its result.")
th("T2", "C01-R3, C01-R4, C04-R2, C17-R3, C03-R3, C20-R2, C13-R1, C13-R4, C19-R2, C19-R3, C14-R3",
   "Capabilities the paper cites (adherence, screen, full registry, seed variance, validity status) work from the shipped CLI and MCP, not only from tests.",
   "A planted mismatch passes the adherence check, the key check reads the declared field, or a screen report omits detector or threshold.",
   "Current test-only functions on the same planted fixtures.",
   OFF, "Closes G2 (test-only capabilities) and makes the X-series experiments runnable by any user.",
   "Support: claims may say the checks are product features. Null: claims say test-harness only. Contrary: a check fails planted cases and the claim is narrowed.")
th("T3", "C02-R1, C17-R1, C15-R4, C15-R3",
   "Each plan element (form, THEME reuse, FOLLOW HARMONY, REGISTER, role context) measurably controls the field it is meant to control (E02).",
   "Removing an element does not lower its own adherence measure (Holm p >= 0.05 or CI includes 0).",
   "Full plan as baseline; five single-element ablations; looped-control arm.",
   OFF, "G4: the plan layer is the paper's central mechanism and has never been ablated.",
   "Support: name the elements that matter. Null: elements described as declared, benefit not shown. Contrary: removal helps; the element is questioned in the paper.")
th("T4", "C01-R1, C01-R2, C01-R3, C03-R1, C04-R1, C04-R3, C05-R1, C05-R4, C06-R1..R4, C02-R4, C11-R1, C12-R4",
   "An LLM plan compiled by engines satisfies stacked constraints more often than checked direct notes (E18); roles beat one agent at matched budget (E19); tools improve fault localisation (E20); located repair beats resampling (E21).",
   "Per entry: A does not beat C (E18); roles not better (E19); tools not better (E20); repair not better (E21); spread > 0.2 (E22).",
   "Checked direct-notes arm with best-of-k at matched calls; single agent with the same tools and budget; no-tools and precomputed-facts arms; resample and self-critique arms; offline parser plan.",
   "offline (0 USD): mock arm (pipeline check) and replay arm of stored redacted Round 5 responses (R6-106); paid or live-local arms are optional extensions (not part of pass; need a new owner cap)",
   "G1: no confirmatory experiment has an LLM arm; RQ01, RQ04, RQ05 and RQ11 were never run. The replay arm turns responses already paid for in Round 5 into preregistered evidence at 0 USD. The red team's main counterargument (checking without a plan) is answered only by E18.",
   "Support: claims may cite the comparison for the recorded model versions, prompts and dates only (replay evidence). Null: claims say not distinguished at the achieved n. Contrary: claims are revised (for example C01 credits checking rather than the plan).")
th("T5", "C15-R2, C18-R2, C19-R2, C14-R3, C05-R2, C05-R3, C01-R2",
   "Detectors and validators have recall and error rates that can be stated with intervals against labels from construction (E04, E05).",
   "Recall below 0.5 for a transform the paper says is detected; validator false-pass upper bound above 0.05.",
   "Labels from planted transforms and seeded edits; unrelated songs as negatives; calibration/test split.",
   OFF, "G3: no detector, checker or refusal has an error rate.",
   "Support: claims cite measured rates. Null: wide intervals reported. Contrary: claims narrowed to literal matches or named classes.")
th("T6", "C20-R1, C20-R4, C03-R4, C19-R1, C09-R4",
   "Offline realisation is byte-identical across two toolchains and machines (E01), and recorded LLM plans re-realise exactly (E16).",
   "Any SMF mismatch between the two toolchains not explained by a recorded flag; any mismatch for a stored plan on its recording build.",
   "Same-build repeat; /fp:fast probe build as ablation.",
   OFF + "; a further physical machine is an optional extension (not part of pass)",
   "G5: repeatability rests on one machine and one build; the compiler is not recorded.",
   "Support: C20 widens to the two recorded toolchains. Null: n/a (census). Contrary: C20 narrows to one build and names the engines.")
th("T7", "C17-R2, C17-R4, C02-R2, C02-R3, C15-R2, C03-R2, C16-R1, C16-R3, C17-R3, C13-R3",
   "Declared plan fields (TENSION, CADENCE, recurrence ceiling) and parameters are realised or reported; parameters act monotonically (E03); boundary-aware engines improve seams (E17).",
   "Median Spearman rho < 0.9 or a dead zone (E03); no seam improvement (E17); any declared field silently ignored.",
   "Current engines; shuffled pairing of set and measured values; within-section non-inferiority.",
   OFF, "G6, G7, G11: fields are declared but not realised, and values are silently dropped.",
   "Support: C16/C17 cite realised fields. Null: fields listed as declared only. Contrary: parameter text corrected.")
th("T8", "C08-R1, C08-R2, C08-R3, C08-R4",
   "Every export difference is enumerated in a drop report and confirmed by two comparison methods (E07).",
   "Any difference found by the diff but absent from the drop report.",
   "Exact event diff and onset/pitch F1; a third-party reader arm is an optional extension (not part of pass).",
   OFF,
   "G7: silent drops on MusicXML and SMF paths; the preregistered roundtrip was never run.",
   "Support: C08 says differences are enumerable. Contrary: C08 narrowed.")
th("T9", "C11-R2, C11-R3, C11-R4, C12-R1, C12-R2, C12-R3, C12-R4",
   "The product ends in the documented state for every fault type with no silent switch or automatic resend (E14); stored logs give cap-hit, refusal and repair rates (E13).",
   "Any silent switch, automatic resend of an uncertain request, or undocumented terminal state; repair recovers fewer than half of failures.",
   "Mock provider fault grid; observational census of existing logs.",
   OFF, "G8: telemetry exists but is never analysed; models float to the newest version.",
   "Support: C11/C12 cite the grid and rates. Null: too few records reported. Contrary: text corrected and a bug filed.")
th("T10", "C10-R1, C10-R2, C10-R3, C10-R4",
   "Full offline runs send nothing beyond loopback and tool results follow the redaction path (E15).",
   "Any outbound connection or canary outside loopback in an offline run; a planted secret in a tool result reaches a payload.",
   "Logging loopback mock and in-process socket audit; OS packet capture is an optional extension (not part of pass).",
   OFF,
   "G10: privacy is shown in-process only; tool results bypass redaction.",
   "Support: C10 cites measured offline behaviour with its scope. Contrary: C10 corrected and a bug filed.")
th("T11", "C07-R1, C07-R3, C07-R4, C04-R4",
   "Note-level locks and declared scope hold on every path; disjoint proposals commit without false refusal and no accepted change is lost (E06).",
   "Any lost accepted change, or false-refusal upper bound above 0.1.",
   "Locks off vs on; adjacent and overlapping proposals as harder conditions.",
   OFF, "X4 tested whole older scores with one principal; the paper concedes but never counts false refusals.",
   "Support: C07 reports the measured refusal cost. Contrary: C07 corrected and a bug filed.")
th("T12", "C13-R1..R4, C14-R1, C14-R2, C14-R4, C15-R1, C15-R3, C16-R2, C16-R4",
   "Seed noise is smaller than brief differences (E09); optimising the composite exploits it unless guarded (E10); the selection rule changes adherence of the chosen candidate (E11).",
   "Composite ICC < 0.5 (E09); no exploitation observed (E10); Pareto and composite top picks do not differ (E11).",
   "Random search at equal evaluations; four rankers on the same pools; guarded vs unguarded campaigns.",
   OFF, "G9: seed variance never reported, fixed weights, four unknown-value rules; metrics risk being read as quality.",
   "Support: C13/C14 cite variance shares and selection effects. Null: rankers reported as not differing. Contrary: single-seed comparisons removed.")
th("T13", "C18-R1, C18-R2, C18-R3, C18-R4",
   "A shared album bible raises cross-track motif links over independent tracks, and the arc check beats a shuffled-order baseline (E12).",
   "Link rate not higher with the bible (p >= 0.05).",
   "Independent tracks; shuffled track order.",
   OFF, "The paper says no album layer exists, but one exists; its constraints are declared and not checked.",
   "Support: C18 cites offline coherence effects. Null: album layer described as declared constraints. Contrary: reported.")
th("T14", "C09-R1, C09-R2, C09-R3, C07-R2",
   "No accepted revision is lost under abrupt process termination over real histories (E08).",
   "Any accepted revision lost or corrupted.",
   "Kill points sampled uniformly over commit, autosave, promote and merge; a power-cut arm is an optional extension (not part of pass).",
   OFF, "Persistence is designed but not measured; promotion and merge cannot be scripted.",
   "Support: C09 cites recovery with interval (process kill, not power loss). Contrary: C09 corrected and a bug filed.")
