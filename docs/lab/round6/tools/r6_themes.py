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
   "Capabilities the paper cites (adherence, screen, full registry, seed variance, validity status) work from the shipped studio CLI (`midigenesis_ws studio ...`) and MCP, not only from library calls or tests.",
   "A planted mismatch passes the adherence check, the key check reads the declared field, or a screen report omits detector or threshold.",
   "The current mg_core API without a CLI or MCP surface (adherence is public mg_core API; lab capabilities are reachable only from tests), on the same planted fixtures.",
   OFF, "Closes G2 (library- and test-only capabilities) and makes the X-series experiments runnable by any user through the one studio command table.",
   "Support: claims may say the checks are product features. Null: claims say library or test-harness only. Contrary: a check fails planted cases and the claim is narrowed.")
th("T3", "C02-R1, C17-R1, C15-R4, C15-R3",
   "Each plan element (form, THEME reuse, FOLLOW HARMONY, REGISTER, role context) measurably controls the field it is meant to control (E02).",
   "Removing an element does not lower its own adherence measure (Holm p >= 0.05 or CI includes 0).",
   "Full plan as baseline; five single-element ablations; looped-control arm.",
   OFF, "G4: the plan layer is the paper's central mechanism and has never been ablated.",
   "Support: name the elements that matter. Null: elements described as declared, benefit not shown. Contrary: removal helps; the element is questioned in the paper.")
th("T4", "C01-R1, C01-R2, C01-R3, C03-R1, C04-R1, C04-R3, C05-R1, C05-R4, C06-R1..R4, C02-R4, C11-R1, C12-R4",
   "The LLM comparisons RQ01, RQ04, RQ05, C06 and C11 (E18-E22) are executable end to end offline and report honestly whether stored recordings exist to estimate them; where recordings do exist (MG-286 P001..P030 cells), an observational re-analysis compares the recorded arms (E56).",
   "Per readiness entry (E18-E22): an arm fails on the mock pipeline, the coverage table is missing, or an uncovered cell is filled; the conditional contrasts apply only if the E33 census binds enough exact cells. E56: the recorded tool arm does not beat direct MGL.",
   "Checked direct-notes arm with best-of-k at matched calls; single agent with the same tools and budget; no-tools and precomputed-facts arms; resample and self-critique arms; offline parser plan; for E56 the recorded direct-MGL arm and the offline A4 refinement.",
   "offline (0 USD): mock arm (pipeline check), replay arm gated on the E33 census of stored Round 5 recordings (R6-106..R6-112), and observational re-analysis of stored MG-286 cells; paid or live-local arms are optional extensions (not part of pass; need a new owner cap)",
   "G1: no confirmatory experiment has an LLM arm, and Round 5 stored metadata, not reply bodies, for the RQ01/RQ04/RQ05 arms. Round 6 makes those comparisons executable and states their data gap instead of reporting empty nulls, and turns the MG-286 cells already paid for into a stated observational comparison at 0 USD.",
   "Support: E56 may be cited as observational recorded-arm evidence for the recorded model versions and prompt kit only; a gated-in E18-E22 contrast may be cited for the recorded versions only. Not estimable: the claim keeps its wording and names the comparison as untested (never 'not distinguished'). Null (E56): no difference at n=30 with the MDE. Contrary: claims are revised (for example C05 says tools did not help in the recorded runs).")
th("T5", "C15-R2, C18-R2, C19-R2, C14-R3, C05-R2, C05-R3, C01-R2",
   "Detectors and validators have recall and error rates that can be stated with intervals against labels from construction (E04, E05).",
   "Recall below 0.5 for a transform the paper says is detected; validator false-pass upper bound above 0.05.",
   "Labels from planted transforms and seeded edits; unrelated songs as negatives; calibration/test split.",
   OFF, "G3: no detector, checker or refusal has an error rate.",
   "Support: claims cite measured rates. Null: wide intervals reported. Contrary: claims narrowed to literal matches or named classes.")
th("T6", "C20-R1, C20-R4, C03-R4, C19-R1, C09-R4",
   "Offline realisation is byte-identical across repeated runs and two build configurations of the installed toolchain (E01); plan elements in recorded LLM-written plans control their target fields when perturbed downstream of the model (E16).",
   "Any SMF mismatch between the same-build repeat or the two build configurations (no flag difference can explain it); an element whose removal does not lower its own adherence field in recorded plans.",
   "Same-build repeat; core-only build configuration; /fp:fast probe build as ablation; recorded plan vs element-stripped plan.",
   OFF + "; a second toolchain or machine is an optional extension (not part of pass)",
   "G5: repeatability rests on one machine and one build; the compiler is not recorded.",
   "Support: C20 states identity across repeats and two build configurations of one recorded toolchain. Null: n/a (census). Contrary: C20 narrows to one build configuration and names the engines.")
th("T7", "C17-R2, C17-R4, C02-R2, C02-R3, C15-R2, C03-R2, C16-R1, C16-R3, C17-R3, C13-R3",
   "Declared plan fields (TENSION, CADENCE, recurrence ceiling) and parameters are realised or reported; parameters act monotonically (E03); boundary-aware engines improve held-out seam measures frozen before the engines were built (E17).",
   "Median Spearman rho < 0.9 or a dead zone (E03); no seam improvement (E17); any declared field silently ignored.",
   "Current engines; shuffled pairing of set and measured values; within-section non-inferiority; seam metrics frozen (R6-014) before the engine features (R6-200, R6-201).",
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
   "Album constraints (palette, harmonic signature, order under a named profile, duplication) become checked instruments (R6-056, R6-057); the shared-bible vs independent-songs contrast and the order percentiles are analysed once in E31 (theme T19).",
   "A declared album constraint is never checked, or an arc result is reported without a named profile.",
   "Independent songs (E31 arm C); all 720 orders of the same songs under a named order profile.",
   OFF, "The paper says no album layer exists, but one exists; its constraints are declared and not checked.",
   "Support: C18 cites offline coherence effects. Null: album layer described as declared constraints. Contrary: reported.")
th("T14", "C09-R1, C09-R2, C09-R3, C07-R2",
   "No accepted revision is lost under abrupt process termination over real histories (E08).",
   "Any accepted revision lost or corrupted.",
   "Kill points sampled uniformly over commit, autosave, promote and merge; a power-cut arm is an optional extension (not part of pass).",
   OFF, "Persistence is designed but not measured; promotion and merge cannot be scripted.",
   "Support: C09 cites recovery with interval (process kill, not power loss). Contrary: C09 corrected and a bug filed.")
