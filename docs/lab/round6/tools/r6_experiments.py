"""Round 6 preregistration entries (RP-162). Rendered to docs/lab/round6/experiments-r6.md."""

SEEDS = ("Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version "
         "and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.")
EXCL = ("Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; "
        "every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.")
PROVIDER = ("Arms: deterministic mock (R6-032, 0 USD, pipeline check only, never reported as a model result) and replay "
            "(R6-106, 0 USD) of stored redacted Round 5 responses with their recorded model ids; zero outbound "
            "connections; no silent provider fallback or switch; no automatic resend of uncertain requests; replay "
            "evidence covers the recorded model versions, prompts and dates only. A paid or live-local arm is an "
            "optional extension (not part of pass; needs a new owner cap).")
REPLAY = ("Replay arm: stored redacted Round 5 responses (R6-106) re-executed through the studio CLI (R6-061); a cell with no "
          "stored response is a missing cell, counted and listed, never synthesised; the mock arm runs the same pipeline "
          "as a check and is not analysed as model evidence.")

E = []


def X(i, title, rq, targets, features, design, units, primary, secondary, analysis, stopping, cost, falsifier,
      support, null, contrary, excl=EXCL, seeds=SEEDS):
    E.append(dict(id="E%02d" % i, title=title, rq=rq, targets=targets, features=features, design=design, units=units,
                  primary=primary, secondary=secondary, analysis=analysis, stopping=stopping, exclusions=excl,
                  seeds=seeds, cost=cost, falsifier=falsifier, support=support, null=null, contrary=contrary))


CENSUS = ("Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and "
          "Wilson 95% interval for the identity rate.")

X(1, "X1b cross-compiler and cross-machine determinism",
  "Is offline realisation byte-identical across MSVC VS 2022 (CI) and VS 2026 (local) builds and two machines, and does /fp mode matter?",
  ["C20-R1", "C03-R4", "C20-R3"], ["R6-022"],
  "Arms: (1) local VS 2026 Release; (2) CI VS 2022 Release; (3) local with /fp:fast probe build (ablation). Baseline: arm 1 run twice (same-build repeat).",
  "All engine fixtures plus 24 R6-004 MGL songs x 3 seeds (census). " + CENSUS,
  "SMF sha256 identity rate arm 1 vs arm 2.",
  "Identity rate arm 1 vs /fp:fast; metric-value identity (all registry metrics) arm 1 vs 2; per-engine mismatch list.",
  CENSUS + " Mismatches are classified by engine and first differing event.",
  "Stop after the full census; no early stop.", "offline",
  "Any arm 1 vs arm 2 SMF mismatch not attributable to a recorded flag difference.",
  "C20 may say identity holds across the two recorded toolchains and machines (not across all compilers).",
  "Not applicable for a census; an incomplete census is reported as incomplete and C20 keeps the one-build wording.",
  "C20-R1 narrows to one build; mismatching engines are named in the paper.")

X(2, "Plan ablation suite (offline)",
  "Does each plan element (form, THEME reuse, FOLLOW HARMONY, REGISTER, role context) improve the plan-adherence it is meant to control?",
  ["C02-R1", "C17-R1", "C15-R4", "C15-R3"], ["R6-053"],
  "Arms: full plan (baseline) vs five ablations, one element removed each: flat single SECTION; THEME stripped; FOLLOW HARMONY stripped; REGISTER off; independent role context. Plus a looped-control arm (one section repeated) for the loop-vs-form check.",
  "24 R6-004 songs/briefs x 5 seeds; unit = brief (seed mean). Paired design; with n=24 Wilcoxon signed-rank has about 0.8 power for a standardised paired effect of 0.75 at Holm-adjusted alpha 0.01 (5 contrasts).",
  "Element-specific adherence pass rate from R6-007 (per ablation the field the element controls: section structure, motif recurrence, chord fit, register collisions, role-plan adherence), paired difference full minus ablated.",
  "Seam metrics, motif_recurrence, chord_tone_ratio, register_collisions, crossings; loop-vs-form separation of repetition metrics (AUC with bootstrap CI).",
  "Wilcoxon signed-rank per contrast, Holm across the 5 contrasts at alpha 0.05; Hodges-Lehmann shift with bootstrap 95% CI (10,000, seed 20261203). Secondaries Holm within family.",
  "Fixed n; no interim looks.", "offline",
  "An element whose removal does not lower its own adherence measure (Holm p >= 0.05 or CI includes 0).",
  "C02/C17/C15 may cite which plan elements measurably control their target fields offline.",
  "The element is described as declared but not shown to matter; the paper drops any implied benefit.",
  "Removing the element improves adherence: the paper reports it and the element's role is questioned.")

X(3, "X3b compiled-song parameter adherence",
  "Do settable parameters (density, energy, swing, velocity, TENSION) move their measured counterparts monotonically, including fractional values?",
  ["C03-R2", "C16-R1", "C16-R3", "C17-R4"], ["R6-054"],
  "Grid over each parameter (11 levels incl. fractional) on fixed songs; baseline: shuffled pairing of set and measured values (permutation null); interaction arm TENSION x ENERGY (3x3).",
  "8 songs x 11 levels x 3 seeds per parameter. Spearman rho per song; precision: bootstrap CI half-width <= 0.1 at rho near 0.9 with 33 points per song.",
  "Median per-song Spearman rho between set and measured value, per parameter.",
  "Dead-zone detection (adjacent levels with identical output); interaction coefficient; fraction of parameter changes with no effect.",
  "Median rho with percentile bootstrap CI (songs resampled); permutation test against shuffled pairing; Holm across parameters.",
  "Fixed grid.", "offline",
  "Median rho < 0.9 for a parameter, or any dead zone remains after R6-015.",
  "C16 may say parameters are settable and act monotonically within the tested range.",
  "Parameter is listed as weakly controlled; claim limited.",
  "A parameter acts against its name: reported and the parameter text corrected.")

X(4, "Detector calibration against planted labels",
  "What are the recall and false-positive rates of the motif finder, development detector, originality screen and near-duplicate threshold on planted transforms?",
  ["C15-R2", "C18-R2", "C19-R2", "C14-R3"], ["R6-020"],
  "Planted transforms (R6-018) with labels from construction; negatives = unrelated independent songs. Calibration split (thresholds may be tuned) and test split (frozen) 50/50 by song.",
  "Test split of 12 songs x 7 transforms x 4 sizes = 336 positives plus 336 negatives; Wilson half-width about 0.05 at rate 0.8.",
  "Recall at the shipped threshold on the test split, per detector (one primary per detector; detectors reported separately, Holm across detectors for comparisons to 0.8).",
  "False-positive rate; recall by transform type; ROC AUC; calibrated threshold from the calibration split.",
  "Wilson 95% intervals; AUC with bootstrap CI; threshold chosen on calibration split only.",
  "Fixed sets.", "offline",
  "Recall below 0.5 for any transform type the paper says is detected.",
  "C15/C18/C19 may state measured recall and FP rates with intervals.",
  "Rates reported with wide intervals; claim says detection rate unknown beyond literal matches.",
  "Detector fails on claimed types: claims narrowed to literal recurrence.")

X(5, "Validator error rates",
  "How often do parse, semantic and lint checks pass invalid MGL or reject valid MGL, and are malformed patches visible on the patch path?",
  ["C05-R2", "C05-R3", "C01-R2"], ["R6-021"],
  "Seeded edits of known-valid songs: 12 invalid classes and 6 valid-but-unusual classes; labels from construction.",
  "50 items per class (900 total); Wilson half-width <= 0.14 per class, <= 0.03 overall.",
  "Overall false-pass rate on invalid items.",
  "False-reject rate on valid items; per-class rates; patch-path visibility rate.",
  "Wilson intervals; per-class rates listed without testing.",
  "Fixed set.", "offline",
  "False-pass rate upper Wilson bound above 0.05.",
  "C05 may cite measured validator error rates.",
  "n/a for estimation; report as measured.",
  "High false-pass: C05 checking claims narrowed to named classes.")

X(6, "X4b edit contracts under several principals",
  "Do disjoint proposals from several principals commit without false refusal, and is no accepted change lost?",
  ["C07-R1", "C04-R4"], ["R6-031"],
  "Scripted CLI and MCP principals; disjoint, adjacent and overlapping proposals; locks on and off; semantic merge check on (R6-030).",
  "300 proposal pairs per condition; lost-change census.",
  "False-refusal rate for disjoint proposals.",
  "Lost accepted changes (census, expected 0); semantic flags per merge; stale refusals.",
  "Wilson intervals; lost changes as census.",
  "Fixed n.", "offline",
  "Any lost accepted change, or false-refusal upper bound above 0.1.",
  "C07 may report measured refusal cost.",
  "Report rates; claim unchanged.",
  "Lost change found: C07 corrected and a bug filed.")

X(7, "X5b MIDI export roundtrip",
  "Which note, tempo and metre information survives export and re-import, measured by two comparison methods?",
  ["C08-R2", "C08-R4", "C08-R1"], ["R6-028"],
  "Export SMF and MusicXML, re-import with MidiGenesis through the studio CLI; methods: exact event diff and onset/pitch F1. A third-party reader arm is an optional extension (not part of pass; no download in Round 6).",
  "All engine fixtures plus R6-004 songs (census). " + CENSUS,
  "Fraction of notes round-tripped exactly (SMF).",
  "Tempo and metre map identity; MusicXML note F1; drop-report agreement with R6-027.",
  CENSUS, "Census.", "offline",
  "Any unreported difference (present in the diff but absent from the drop report).",
  "C08 may say differences are enumerable and listed.",
  "n/a (census).",
  "Unreported differences: C08 narrowed.")

X(8, "X8 kill-and-recover over real histories",
  "After abrupt process termination during scripted histories, are all accepted revisions recovered intact?",
  ["C09-R1", "C09-R2", "C07-R2"], ["R6-026"],
  "Kill points sampled uniformly in time during commit, autosave, promote, merge; recover and verify hashes. A power-cut arm is an optional extension (not part of pass).",
  "400 kills; with 0 losses the Wilson upper bound on loss rate is about 0.01.",
  "Accepted-revision loss count.",
  "Recovery time; partial-write detection rate.",
  "Census count with Wilson interval.",
  "Fixed n.", "offline",
  "Any accepted revision lost or corrupted.",
  "C09 may cite measured recovery with its interval (process kill, not power loss).",
  "n/a.", "Loss found: C09 corrected; bug filed.")

X(9, "Seed variance of metrics and composite",
  "How large is seed-to-seed variance relative to between-brief variance for each metric and the composite?",
  ["C13-R4", "C13-R1"], ["R6-050"],
  "Same generator spec, 20 seeds per brief; no arms.",
  "24 briefs x 20 seeds; ICC precision: bootstrap CI half-width about 0.1.",
  "ICC(1) of the composite (between-brief share of variance).",
  "Per-metric ICC; per-metric seed SD.",
  "One-way random-effects ICC with brief-cluster bootstrap CI.",
  "Fixed n.", "offline",
  "Composite ICC < 0.5 (seed noise dominates brief differences).",
  "C13 may report the variance share and require seed intervals.",
  "n/a (estimation).", "Seed noise dominates: single-seed comparisons removed from the paper.")

X(10, "Composite exploitation probe",
  "Does optimising the composite raise it while adherence or guard metrics degrade, with and without guards?",
  ["C13-R3"], ["R6-051"],
  "Campaign arms: unguarded vs guarded (R6-012); baseline: random search with equal evaluations.",
  "24 songs x 3 seeds per arm; paired by song.",
  "Fraction of runs where composite rises while R6-007 adherence pass rate falls (unguarded arm).",
  "Same in guarded arm; difference guarded minus unguarded.",
  "Wilson interval for the primary; paired difference with McNemar exact test.",
  "Fixed n.", "offline",
  "Primary fraction is 0 with upper bound < 0.05 (no exploitation observed).",
  "C13 may cite exploitation as observed and guards as reducing it (if paired test supports).",
  "Guards show no difference: reported.", "Guards increase exploitation: reported and guards revised.")

X(11, "X7b selection comparison and missingness audit",
  "Do Pareto, composite, Chebyshev and weight-sweep selection pick candidates with different adherence, and how often are objectives missing?",
  ["C14-R1", "C14-R2", "C14-R4"], ["R6-052"],
  "Same candidate pools ranked by four rankers; objective-conflict diagnostic recorded per pool.",
  "48 pools of 32 candidates; paired by pool.",
  "Adherence pass rate (R6-007) of the top-ranked candidate, Pareto vs composite.",
  "Chebyshev and sweep vs composite; missingness rate per pool; Kendall tau of objectives.",
  "Exact McNemar on paired top-pick pass; Holm across the 3 comparisons.",
  "Fixed n.", "offline",
  "Pareto top-pick adherence not different from composite (Holm p >= 0.05).",
  "C14 may say selection rule changes outcomes, with conflict diagnostic.",
  "Paper states rankers did not differ on adherence on these pools.", "Composite beats Pareto: reported.")

X(12, "RQ18 offline album structure",
  "Does a shared album bible raise cross-track coherence measures over independent tracks, and is the arc check better than a shuffled-order baseline?",
  ["C18-R1", "C18-R2", "C18-R3", "C18-R4"], ["R6-057"],
  "Arms: shared bible vs independent tracks vs shared bible with shuffled order (baseline for arc).",
  "12 albums x 6 tracks per arm; unit = album.",
  "Cross-track motif link rate (R6-019), shared vs independent.",
  "Palette conformity; arc percentile vs shuffle; duplication screen hits.",
  "Mann-Whitney U across albums; Hodges-Lehmann shift with bootstrap CI; Holm for secondaries.",
  "Fixed n.", "offline",
  "Link rate not higher with the bible (p >= 0.05).",
  "C18 may cite offline album coherence effects.",
  "Album layer described as declared constraints without a measured effect.", "Independent tracks link more: reported.")

X(13, "Telemetry and stored-attempt mining",
  "From existing logs and stored attempts: what are cap-hit, refusal, malformed and repair-recovery rates per provider and call class?",
  ["C12-R1", "C12-R3", "C11-R4", "C01-R2"], ["R6-046"],
  "Observational census of existing redacted audit logs and MG-624 drafts; no new calls.",
  "All existing records (census); rates with Wilson intervals; n reported per cell.",
  "Repair-turn recovery rate of malformed or inadmissible plans.",
  "Cap-hit rate per call class; refusal rate per provider; stop-reason table.",
  "Wilson intervals; no inferential comparison across providers (observational).",
  "Census.", "offline",
  "Repair recovers fewer than half of failures.",
  "C01/C12 may cite observed rates as observational.", "Too few records: reported as such.",
  "Rates contradict paper text: text corrected.")

X(14, "RQ12 mocked provider fault grid",
  "For each fault type and retry policy, does the product end in the documented state, without silent switch or automatic resend of uncertain requests?",
  ["C12-R3", "C11-R4"], ["R6-033"],
  "7 fault types x 3 policies on the mock provider; deterministic.",
  "21 cells x 10 repeats (census). " + CENSUS,
  "Fraction of cells ending in the documented terminal state.",
  "Silent switches (expected 0); automatic resends of uncertain requests (expected 0); budget left reserved.",
  CENSUS, "Census.", "offline",
  "Any silent switch, automatic resend of an uncertain request, or undocumented terminal state.",
  "C12 may cite the fault grid as passed.", "n/a.", "Deviation found: C12 corrected; bug filed.")

X(15, "Canary egress test",
  "During full offline runs, does any canary string leave the process, and do enabled-provider runs send only declared categories?",
  ["C10-R1", "C10-R3", "C10-R4"], ["R6-048"],
  "Offline runs with canaries in briefs and notes; mock-provider runs through a logging loopback mock; in-process socket audit of every studio CLI process. An OS packet capture arm is an optional extension (not part of pass).",
  "24 briefs x full offline flow (census). " + CENSUS,
  "Count of outbound connections and canary occurrences outside loopback in offline runs.",
  "Payload category census on mock runs; transcript content census.",
  CENSUS, "Census.", "offline",
  "Any outbound connection or canary egress in an offline run.",
  "C10 may cite measured offline behaviour (process scope; no OS-level capture in the pass).", "n/a.",
  "Egress found: C10 corrected; bug filed.")

X(16, "Re-realisation of recorded LLM plans",
  "Do stored LLM-written plans re-realise to their recorded outputs on the recording build?",
  ["C20-R4", "C03-R4"], ["R6-024"],
  "All stored plans; same build vs current build.",
  "All stored plans (census). " + CENSUS,
  "SMF identity rate on the recording build.",
  "Identity rate on the current build; mismatch classes.",
  CENSUS, "Census.", "offline",
  "Any mismatch on the recording build.",
  "C20 may say recorded LLM plans are re-executable offline.", "n/a.", "Mismatch: C20 narrowed.")

X(17, "Seam baseline",
  "Do boundary-aware engines improve seam metrics over current engines?",
  ["C02-R3", "C17-R3"], ["R6-055"],
  "Arms: current engines (baseline) vs boundary-aware (R6-014); same plans and seeds.",
  "24 songs x 5 seeds; paired by song; same power argument as E02 for one contrast at alpha 0.05 (d about 0.6).",
  "Cadence-at-boundary rate (R6-014 seam metric), paired difference.",
  "Pitch jump and density step at seams; within-section metrics unchanged (non-inferiority, margin 0.05).",
  "Wilcoxon signed-rank; Hodges-Lehmann CI; Holm for secondaries.",
  "Fixed n.", "offline",
  "No improvement (p >= 0.05).",
  "C02/C17 may cite a seam improvement as diagnostic.", "Seams described as unmeasured benefit.",
  "Worse seams: reported; mode stays off.")

X(18, "RQ01 plan vs direct notes vs checked LLM (mock and replay)",
  "On the same briefs, does an LLM writing an MGL plan compiled by engines meet stacked explicit constraints more often than the LLM writing notes directly, and than direct notes plus the same checks and best-of-k at matched calls?",
  ["C01-R1", "C03-R1", "C01-R2", "C01-R3"], ["R6-038", "R6-035"],
  "Arms: A plan+compile; B direct notes; C B plus lint, verifiers and best-of-k (matched calls). Baseline: offline parser plan from the same brief. Each arm runs as mock (pipeline check) and replay (stored Round 5 responses, analysed). " + REPLAY,
  "Up to 24 briefs x the providers present in the store (Claude and local Qwen as recorded) x the replicates stored; unit = brief. The achieved n of paired A/C briefs is fixed by the store before the run and stated; with 24 paired briefs and discordance 30%, McNemar has about 0.7 power for 20 points, less at smaller n; the MDE at the achieved n is reported. Below 10 paired briefs the primary is not estimable and reported as null with the MDE.",
  "Brief-level stacked-constraint satisfaction (all R6-007 fields pass), A vs C.",
  "A vs B; malformed/refusal rate per arm; plan-vs-brief field agreement vs offline parser; cost per satisfied brief.",
  "Exact McNemar A vs C (primary), Holm for secondaries; Wilson intervals per arm.",
  "Single pass over the frozen replay index; no new calls; no re-run to change n.", "offline",
  "A does not beat C (p >= 0.05 or C higher).",
  "C01 may say the plan layer adds adherence beyond checking, for the recorded model versions and prompts only.",
  "C01 states plan vs checked direct generation is not distinguished at this n.",
  "C beats A: C01 revised to credit checking, not the plan.", seeds=SEEDS + " " + PROVIDER)

X(19, "RQ04 roles vs single agent (mock and replay)",
  "At matched token budget, do specialised roles produce higher plan adherence than one agent with the same tools?",
  ["C04-R1", "C04-R3"], ["R6-039", "R6-034"],
  "Arms: role team vs single agent (R6-034); same partition, tools, budget; mock (pipeline check) and replay (analysed). " + REPLAY,
  "Briefs with stored responses for both arms (at most 24) x the replicates stored; paired by brief; achieved n fixed by the store and stated; power about 0.6 for a 20-point difference at 24 pairs and lower below; MDE at the achieved n reported.",
  "Brief-level adherence pass (R6-007), roles vs single.",
  "Cost; critic flags; role-plan adherence per track.",
  "Exact McNemar; Holm for secondaries.",
  "Single pass over the frozen replay index; no new calls.", "offline",
  "Roles not better (p >= 0.05).",
  "C04 may say roles add adherence at matched budget, for the recorded model versions only.", "C04 says no difference detected at this n.",
  "Single agent better: C04 revised.", seeds=SEEDS + " " + PROVIDER)

X(20, "RQ05 seeded-fault diagnosis (mock and replay)",
  "Do tool calls or precomputed facts improve an LLM's localisation of seeded musical faults over no tools?",
  ["C05-R1", "C05-R4"], ["R6-040", "R6-036"],
  "Arms: no tools; precomputed facts; tool calls. Labelled seeded faults (R6-036); mock (pipeline check) and replay (analysed). " + REPLAY,
  "Faulted songs with stored responses in all three arms (at most 60); paired by song; achieved n fixed by the store and stated; Wilson half-width about 0.12 at 60 and wider below.",
  "Correct localisation rate, tool calls vs no tools.",
  "Facts vs no tools; classification accuracy; tool-trace failure classes.",
  "Cochran Q then exact McNemar pairs with Holm.",
  "Single pass over the frozen replay index; no new calls.", "offline",
  "Tool calls not better than no tools.",
  "C05 may say tools improve diagnosis, for the recorded model versions only.", "C05 says not shown.", "No tools better: reported.",
  seeds=SEEDS + " " + PROVIDER)

X(21, "Repair vs resample vs self-critique (mock and replay)",
  "When a constraint fails, does located repair restore it more often than resampling or self-critique at matched budget, and how does it change with rounds?",
  ["C06-R1", "C06-R3", "C02-R4"], ["R6-041", "R6-037"],
  "Arms: located repair; resample; self-critique; rounds 1..4 as recorded; mock (pipeline check) and replay (analysed). " + REPLAY,
  "Failed-constraint cases with stored responses in the compared arms (at most 48); paired by case; achieved n fixed by the store and stated with the MDE.",
  "Constraint restored without breaking others (R6-017 re-check) by round 2, repair vs resample.",
  "Per-round curves; self-critique vs repair; cost.",
  "Exact McNemar; Holm across secondaries; curves descriptive.",
  "Single pass over the frozen replay index; no new calls.", "offline",
  "Repair not better than resample.",
  "C06 may cite located repair benefit, for the recorded model versions only.", "C06 says not shown.", "Resample better: C06 revised.",
  seeds=SEEDS + " " + PROVIDER)

X(22, "Local Qwen configuration spread (mock and replay)",
  "How much do adherence and refusal rates vary across prompt wordings and repeated runs for one local configuration?",
  ["C11-R1"], ["R6-042"],
  "One local Qwen configuration as recorded (runtime and quantisation from the audit); the prompt wordings and repeats present in the store; mock (pipeline check) and replay (analysed). " + REPLAY,
  "Briefs x wordings x repeats present in the store (at most 24 x 3 x 5); descriptive spread; cell counts stated; fewer than 2 wordings means not estimable.",
  "Range (max minus min) of brief-level adherence pass rate across wordings.",
  "Refusal rate spread; latency distribution.",
  "Descriptive with bootstrap CI over briefs.",
  "Single pass over the frozen replay index; no LM Studio run.", "offline",
  "Spread > 0.2 (single-wording results not representative).",
  "C11 may report measured spread for the recorded configuration only.", "Spread small: single-wording comparisons allowed with caveat.",
  "Large spread: paper requires multiple wordings.",
  seeds=SEEDS + " " + PROVIDER)
