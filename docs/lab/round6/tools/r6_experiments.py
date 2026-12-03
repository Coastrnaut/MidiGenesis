"""Round 6 preregistration entries (RP-162). Rendered to docs/lab/round6/experiments-r6.md."""

SEEDS = ("Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version "
         "and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.")
EXCL = ("Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; "
        "every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.")
PROVIDER = ("Arms: deterministic mock (R6-032, 0 USD, pipeline check only, never reported as a model result) and replay "
            "(R6-106/R6-107, 0 USD) of stored redacted Round 5 responses with their recorded model ids, gated on the E33 "
            "census; zero outbound connections; no silent provider fallback or switch; no automatic resend of uncertain "
            "requests; replay evidence covers the recorded model versions, prompts and dates only. A paid or live-local "
            "arm is an optional extension (not part of pass; needs a new owner cap).")
REPLAY = ("Readiness entry, not a confirmatory test. The mock arm (R6-032) runs every arm end to end through the studio CLI "
          "(R6-061) as a pipeline check and is never analysed as model evidence. The replay arm is coverage-gated on the "
          "E33 replay census (R6-112): it runs only on cells whose recordings are exact-bound (strict request hash, R6-107) "
          "and first reports the coverage table (arm x brief: exact-bound, rebuilt, uncovered). Round 5 stored only "
          "metadata (no reply bodies) for these arms and never ran them on the R6-004 briefs, so expected coverage is zero. "
          "An uncovered cell is missing, counted and listed, never filled by mock, by a rebuilt request or by a live call.")
GATED = ("Gate: the registered contrast runs only if E33 binds at least %d exact-bound paired units; otherwise the outcome is "
         "`not_estimable: no stored responses for this arm` with the coverage table as the reason (never null, never 'not "
         "distinguished'). If gated in, the MDE at the achieved n is computed with the runner's statistics package before "
         "the analysis and reported.")
NOT_EST = ("Not estimable: no stored responses for this arm (coverage n stated from the E33 census); %s keeps its current "
           "wording and names the comparison as untested; never reported as 'not distinguished' or as a null result.")

E = []


def X(i, title, rq, targets, features, design, units, primary, secondary, analysis, stopping, cost, falsifier,
      support, null, contrary, excl=EXCL, seeds=SEEDS):
    E.append(dict(id="E%02d" % i, title=title, rq=rq, targets=targets, features=features, design=design, units=units,
                  primary=primary, secondary=secondary, analysis=analysis, stopping=stopping, exclusions=excl,
                  seeds=seeds, cost=cost, falsifier=falsifier, support=support, null=null, contrary=contrary))


CENSUS = ("Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and "
          "Wilson 95% interval for the identity rate.")

X(1, "X1b local determinism census and /fp ablation",
  "Is offline realisation byte-identical across repeated runs and across two build configurations of the installed MSVC toolchain on this machine, and does the /fp mode matter?",
  ["C20-R1", "C03-R4", "C20-R3"], ["R6-022"],
  "Arms (all local, same machine, same installed toolchain): (1) Release build; (2) the Qt-free core-only Release build tree (second build configuration; the studio commands run through `midigenesis_studio_core`, the Qt-free studio host executable of R6-061 that links only mg_studio_cli and mg_core and is built in the windows-msvc-core presets, because the core tree has no midigenesis_ws); (3) a /fp:fast probe build (ablation). Baseline: arm 1 run twice (same-build repeat). A second toolchain or machine arm (CI runner or VS 2022 Build Tools side by side) is an optional extension (not part of pass; needs network, CI minutes or an install, so a separate owner decision).",
  "All engine fixtures plus 24 R6-004 MGL songs x 3 seeds (census). " + CENSUS,
  "SMF sha256 identity rate arm 1 vs arm 2 (two build configurations, same toolchain).",
  "Identity rate arm 1 repeat; identity rate arm 1 vs /fp:fast; metric-value identity (all registry metrics) arm 1 vs 2; per-engine mismatch list.",
  CENSUS + " Mismatches are classified by engine and first differing event.",
  "Stop after the full census; no early stop.", "offline",
  "Any arm 1 repeat or arm 1 vs arm 2 SMF mismatch (both use the same compiler and /fp mode, so no flag difference can explain it).",
  "C20 may say identity holds across repeated runs and two build configurations of one recorded toolchain on one machine (not across compilers or machines), and state the /fp result.",
  "Not applicable for a census; an incomplete census is reported as incomplete and C20 keeps the one-build wording.",
  "C20-R1 narrows to one build configuration; mismatching engines are named in the paper.")

X(2, "Plan ablation suite (offline)",
  "Does each plan element (form, THEME reuse, FOLLOW HARMONY, REGISTER, role context) improve the plan-adherence it is meant to control?",
  ["C02-R1", "C17-R1", "C15-R4", "C15-R3"], ["R6-053"],
  "Arms: full plan (baseline) vs five ablations, one element removed each: flat single SECTION; THEME stripped; FOLLOW HARMONY stripped; REGISTER off; engine-dependency ablation (bass and chord engines no longer follow the plan's harmony and role assignments; the offline path has no LLM role context, so 'role context' is defined on the engines). Plus a looped-control arm (one section repeated) for the loop-vs-form check. Ablated files are mechanical MGL rewrites frozen before the run; all runs through the studio CLI (R6-061).",
  "24 R6-004 songs/briefs x 5 seeds; unit = brief (seed mean). Paired design; with n=24 Wilcoxon signed-rank has about 0.8 power for a standardised paired effect of 0.75 at Holm-adjusted alpha 0.01 (5 contrasts).",
  "Element-specific adherence pass rate from R6-007 (per ablation the field the element controls: section structure, motif recurrence, chord fit, register collisions, plan-following of bass and chords), paired difference full minus ablated.",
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

X(4, "Within-song detector calibration against planted labels",
  "What are the recall and false-positive rates of the all-voices motif finder, the development detector and the originality screen on planted transforms?",
  ["C15-R2", "C18-R2", "C19-R2", "C14-R3"], ["R6-020"],
  "Planted transforms (R6-018) with labels from construction. Negatives from three sources so one author's style does not set the false-positive rate: (a) unrelated independent R6-004 songs, (b) engine-generated songs from other generator families, (c) the MG-286 stored MGL files (LLM-written, .autonomy/evidence/MG-286/*/mgl/). Calibration split (thresholds may be tuned) and test split (frozen) 50/50 by song, using the same frozen split and seed list as E32. Scope disjoint from E32: E04 owns the within-song detectors (R6-019 motif finder, R6-016 development detector, R6-008 screen); the album near-duplicate guard and its comparison detectors are calibrated only in E32.",
  "Test split of 12 songs x 7 transforms x 4 sizes = 336 positives; negatives per source reported separately (at least 112 per source, 336 in total); unit for intervals = planted case, clustered by song for bootstrap; Wilson half-width about 0.05 at rate 0.8.",
  "Recall at the shipped threshold on the test split, per detector (one primary per detector; detectors reported separately, Holm across detectors for comparisons to 0.8).",
  "False-positive rate per negative source; recall by transform type; ROC AUC; calibrated threshold from the calibration split.",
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

X(13, "Telemetry and stored-attempt mining",
  "From existing logs and stored attempts: what are cap-hit, refusal, malformed and repair-recovery rates per provider and call class?",
  ["C12-R1", "C12-R3", "C11-R4", "C01-R2"], ["R6-046"],
  "Observational census of existing redacted audit logs and MG-624 drafts; no new calls. Records are read only through the shared R6-108 census loader (scripts/r6/census/loader.py), the same loader E45 uses, so both entries count one deduplicated record set.",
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
  "7 fault types x 3 policies on the fault-injection decorator over the scripted mock provider (R6-032); deterministic.",
  "21 distinct cells (census); n = 21 distinct cases, not repeats. Each cell is also run 10 times as a separate determinism check (identical outcome required), reported separately and never counted as extra trials. " + CENSUS,
  "Fraction of cells ending in the documented terminal state.",
  "Silent switches (expected 0); automatic resends of uncertain requests (expected 0); budget left reserved.",
  CENSUS, "Census.", "offline",
  "Any silent switch, automatic resend of an uncertain request, or undocumented terminal state.",
  "C12 may cite the fault grid as passed.", "n/a.", "Deviation found: C12 corrected; bug filed.")

X(15, "Canary egress test",
  "During full offline runs, does any canary string leave the process, and do enabled-provider runs send only declared categories?",
  ["C10-R1", "C10-R3", "C10-R4"], ["R6-048"],
  "Offline runs with canaries in briefs and notes; mock-provider runs use the in-process deterministic mock (R6-032), because the studio CLI is Qt- and network-free and cannot reach a loopback server; the mock records the payload categories it receives. The primary checks the absence of any endpoint: no studio CLI process may own any TCP or UDP endpoint at all (loopback included) during an offline or mock run. Egress observation out of process and without administrator rights: the runner polls `Get-NetTCPConnection -OwningProcess <pid>` and `Get-NetUDPEndpoint -OwningProcess <pid>` every 100 ms for every studio CLI process and records every endpoint it sees; the in-process network counters (MG-292) are a secondary check, since they cannot see a connection the product does not know it makes. Polling can miss connections shorter than the interval (stated as a limit). An OS packet capture arm is an optional extension (not part of pass).",
  "24 briefs x full offline flow (census). " + CENSUS,
  "Count of endpoints of any kind (TCP or UDP, loopback included) owned by a studio CLI process, observed by out-of-process polling, plus canary occurrences outside the process in offline and mock runs.",
  "In-process network counter census; payload category census on mock runs; transcript content census.",
  CENSUS, "Census.", "offline",
  "Any endpoint owned by a studio CLI process, or any canary egress, in an offline or mock run.",
  "C10 may cite measured offline behaviour (out-of-process endpoint polling at 100 ms plus in-process counters; no OS-level capture in the pass).", "n/a.",
  "Egress found: C10 corrected; bug filed.")

X(16, "Plan-element perturbation on recorded LLM plans (MG-286 stored MGL)",
  "When the recorded LLM-written plans are held fixed and one plan element is removed downstream of the last model turn, does each element lower the adherence field it is meant to control?",
  ["C02-R1", "C17-R1", "C20-R4", "C03-R4"], ["R6-024"],
  "Inputs: the MG-286 accepted MGL files (.autonomy/evidence/MG-286/real-claude-20261201T2103Z/mgl/: claude-direct-mgl and claude-tools; .autonomy/evidence/MG-286/real-qwen-ctx66048-20261202T0220Z/mgl/: local-llm and local-llm-tools), each checked against its cells.jsonl mgl_sha256. Arms: recorded plan (baseline) vs the R6-110 frozen plan-element ablations applied to the plan text (strip THEME, FOLLOW HARMONY, REGISTER, SECTION structure), re-realised with the cell seed through the studio CLI and scored by R6-007. No provider call: every perturbation sits after the last model turn. Replay fidelity of provider sessions is E33's question and is not repeated here; E02 runs the same ablations on agent-written songs (disjoint inputs).",
  "Unit = MG-286 prompt (P001..P030; seed mean), paired recorded vs ablated, analysed per provider stratum (Claude files, Qwen files) and never pooled across providers; achieved n per stratum = prompts with at least one accepted plan, stated. With n=30 an exact Wilcoxon has about 0.8 power near a standardised paired effect of 0.55 at alpha 0.05; the MDE at the achieved n is reported per stratum.",
  "Element-specific adherence pass rate (R6-007 field the element controls), recorded minus ablated, Claude stratum.",
  "Same in the Qwen stratum; re-realisation identity of the unperturbed plan vs the recorded midi_sha256 (integrity check, reported as a census); count of elements absent from the recorded plan (cannot be ablated, listed).",
  "Exact Wilcoxon signed-rank per element, Holm across the 4 elements within the Claude stratum; Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed 20261203, prompts resampled); Qwen stratum Holm within itself; integrity census with Wilson interval.",
  "Fixed n (the stored files); no interim looks; no new calls.", "offline",
  "An element whose removal does not lower its own adherence field in the Claude stratum (Holm p >= 0.05 or CI includes 0).",
  "C02/C17 may say the named plan elements control their target fields in plans written by the recorded model versions (observational inputs, one prompt kit).",
  "The element is described as declared in LLM-written plans with no measured control at this n (MDE stated).",
  "Removing the element raises adherence: reported; the element's role in LLM-written plans is questioned.")

X(17, "Seam baseline",
  "Do the boundary-aware engines improve seam measures that were frozen before the engines were built and that the engines cannot see?",
  ["C02-R3", "C17-R3"], ["R6-055"],
  "Arms: current engines (baseline) vs boundary-aware melody (R6-200) and transition (R6-201) engines; same plans and seeds; runs through the studio CLI. Measures are held out: R6-014 froze the seam metric contract before R6-200/R6-201 started, and the engines may not call the seam metrics or R6-217's cadence checker (governance check).",
  "24 songs x 5 seeds; paired by song; same power argument as E02 for one contrast at alpha 0.05 (d about 0.6).",
  "Cadence-at-boundary rate on realised notes by R6-217's realised-notes cadence checker (notes-to-chord labeller in the R6-177 notes_only key, then theory::classifyCadence; authentic or half cadence at section ends), paired difference boundary-aware minus current.",
  "Pitch jump and density step at seams; harmonic continuity; within-section metrics unchanged (non-inferiority, margin 0.05).",
  "Wilcoxon signed-rank; Hodges-Lehmann CI; Holm for secondaries.",
  "Fixed n.", "offline",
  "No improvement on the held-out cadence measure (p >= 0.05).",
  "C02/C17 may cite a seam improvement on a held-out diagnostic.", "Seams described as unmeasured benefit.",
  "Worse seams: reported; modes stay off.")

X(18, "RQ01 readiness: plan vs direct notes vs checked LLM (mock; replay gated on E33)",
  "Can the comparison of an LLM writing an MGL plan compiled by engines (A) with the LLM writing notes directly (B) and with direct notes plus the same checks and best-of-k at matched calls (C) be executed end to end offline, and do stored recordings exist to estimate it?",
  ["C01-R1", "C03-R1", "C01-R2", "C01-R3"], ["R6-038", "R6-035"],
  "Arms: A plan+compile; B direct notes; C B plus lint, verifiers and best-of-k (matched calls). Baseline: offline parser plan from the same brief. " + REPLAY + " The recorded-arm comparison that does exist (MG-286 direct MGL vs MGL with tools vs A4) is E56, which is observational and is not RQ01.",
  "Coverage census over 24 R6-004 briefs x 3 arms x the providers present in exact-bound cassettes; expected coverage 0 (no stored responses for B or C, and none on R6-004 briefs). " + (GATED % 10),
  "Readiness: mock-arm completion of all three arms plus the coverage table. Conditional (only if gated in): brief-level stacked-constraint satisfaction (all R6-007 fields pass), A vs C.",
  "Conditional: A vs B; malformed/refusal rate per arm; plan-vs-brief field agreement vs offline parser; cost per satisfied brief.",
  "Readiness: completion census and coverage table. Conditional: exact McNemar A vs C (primary), Holm for secondaries; Wilson intervals per arm.",
  "Single pass over the frozen E33 census; no new calls; no re-run to change n.", "offline",
  "Readiness falsifier: any arm fails to complete on the mock through the studio CLI, the coverage table is missing, or an uncovered cell is filled. Conditional (only if gated in): A does not beat C (p >= 0.05 or C higher).",
  "Pipeline ready and coverage stated; if gated in and supported, C01 may say the plan layer adds adherence beyond checking, for the recorded model versions and prompts only.",
  NOT_EST % "C01",
  "Gated-in contrast shows C beats A: C01 revised to credit checking, not the plan. A mock-arm failure is a bug, fixed and re-run as a logged deviation.", seeds=SEEDS + " " + PROVIDER)

X(19, "RQ04 readiness: roles vs single agent (mock; replay gated on E33)",
  "Can the matched-budget comparison of specialised roles with one agent using the same tools be executed end to end offline, and do stored recordings exist to estimate it?",
  ["C04-R1", "C04-R3"], ["R6-039", "R6-034"],
  "Arms: role team vs single agent (R6-034, tool list frozen in docs/round6/contracts/single-agent-tools.json); same partition, tools, budget. " + REPLAY + " The single-agent arm is new in Round 6, so no stored response can exist for it.",
  "Coverage census over 24 R6-004 briefs x 2 arms; expected coverage 0 for the single-agent arm. " + (GATED % 10),
  "Readiness: mock-arm completion of both arms plus the coverage table. Conditional: brief-level adherence pass (R6-007), roles vs single.",
  "Conditional: cost; critic flags; role-plan adherence per track.",
  "Readiness: completion census and coverage table. Conditional: exact McNemar; Holm for secondaries.",
  "Single pass over the frozen E33 census; no new calls.", "offline",
  "Readiness falsifier: an arm fails on the mock, the coverage table is missing, or an uncovered cell is filled. Conditional: roles not better (p >= 0.05).",
  "Pipeline ready and coverage stated; if gated in and supported, C04 may say roles add adherence at matched budget, for the recorded model versions only.",
  NOT_EST % "C04",
  "Gated-in contrast shows the single agent better: C04 revised.", seeds=SEEDS + " " + PROVIDER)

X(20, "RQ05 readiness: seeded-fault diagnosis (mock; replay gated on E33)",
  "Can the comparison of tool calls, precomputed facts and no tools for localising seeded musical faults be executed and scored end to end offline, and do stored recordings exist to estimate it?",
  ["C05-R1", "C05-R4"], ["R6-040", "R6-036"],
  "Arms: no tools; precomputed facts; tool calls. Labelled seeded faults (R6-036, planting classes in R6-018's library). " + REPLAY + " The R6-036 fault songs are new, so no stored response can exist for any arm on them.",
  "Coverage census over up to 60 faulted songs x 3 arms; expected coverage 0. " + (GATED % 20),
  "Readiness: mock-arm completion and exact scoring of the known answer key, plus the coverage table. Conditional: correct localisation rate, tool calls vs no tools.",
  "Conditional: facts vs no tools; classification accuracy; tool-trace failure classes.",
  "Readiness: completion census and scoring check. Conditional: Cochran Q then exact McNemar pairs with Holm.",
  "Single pass over the frozen E33 census; no new calls.", "offline",
  "Readiness falsifier: the mock arm fails, mis-scores the answer key, or an uncovered cell is filled. Conditional: tool calls not better than no tools.",
  "Pipeline ready and coverage stated; if gated in and supported, C05 may say tools improve diagnosis, for the recorded model versions only.",
  NOT_EST % "C05",
  "Gated-in contrast shows no tools better: reported.", seeds=SEEDS + " " + PROVIDER)

X(21, "Repair vs resample vs self-critique readiness (mock; replay gated on E33)",
  "Can the matched-budget comparison of located repair, resampling and self-critique after a failed constraint be executed end to end offline, and do stored recordings exist to estimate it?",
  ["C06-R1", "C06-R3", "C02-R4"], ["R6-041", "R6-037"],
  "Arms: located repair; resample; self-critique (R6-037); rounds 1..4. " + REPLAY + " Round 5 recorded plan-repair turns only as metadata (the refused stage .autonomy/evidence/MG-642/real-song/stages/S1.turn1.refused.json and the pre-repair fixtures tests/fixtures/round5/pre-repair/, pre_repair.json plus two MGL files), and resample and self-critique as defined by R6-037 were never recorded.",
  "Coverage census over up to 48 failed-constraint cases x 3 arms; expected coverage 0 for resample and self-critique. " + (GATED % 10),
  "Readiness: mock-arm completion with per-round curves plus the coverage table. Conditional: constraint restored without breaking others (R6-017 re-check) by round 2, repair vs resample.",
  "Conditional: per-round curves; self-critique vs repair; cost.",
  "Readiness: completion census and coverage table. Conditional: exact McNemar; Holm across secondaries; curves descriptive.",
  "Single pass over the frozen E33 census; no new calls.", "offline",
  "Readiness falsifier: an arm fails on the mock, the coverage table is missing, or an uncovered cell is filled. Conditional: repair not better than resample.",
  "Pipeline ready and coverage stated; if gated in and supported, C06 may cite located repair benefit, for the recorded model versions only.",
  NOT_EST % "C06",
  "Gated-in contrast shows resample better: C06 revised.", seeds=SEEDS + " " + PROVIDER)

X(22, "Local Qwen configuration spread readiness (mock; replay gated on E33)",
  "Can the spread of adherence and refusal rates across prompt wordings and repeated runs for one local configuration be computed end to end offline, and do stored recordings with at least two wordings exist?",
  ["C11-R1"], ["R6-042"],
  "One local Qwen configuration as recorded (runtime and quantisation from the audit); wordings x repeats. " + REPLAY + " MG-286 recorded one prompt kit (one wording) for its Qwen configuration, so the wording spread is expected to be not estimable; the recorded seed-to-seed spread of that configuration is reported descriptively by E56. No LM Studio use.",
  "Coverage census over briefs x wordings x repeats; fewer than 2 recorded wordings for one configuration means not estimable. " + (GATED % 10),
  "Readiness: mock-arm completion of the wording x repeat grid plus the coverage table. Conditional: range (max minus min) of brief-level adherence pass rate across wordings.",
  "Conditional: refusal rate spread; latency distribution.",
  "Readiness: completion census and coverage table. Conditional: descriptive with bootstrap CI over briefs.",
  "Single pass over the frozen E33 census; no LM Studio run.", "offline",
  "Readiness falsifier: the mock grid fails, the coverage table is missing, or an uncovered cell is filled. Conditional: spread > 0.2 (single-wording results not representative).",
  "Pipeline ready and coverage stated; if gated in, C11 may report measured spread for the recorded configuration only.",
  NOT_EST % "C11",
  "Gated-in spread is large: paper requires multiple wordings.", seeds=SEEDS + " " + PROVIDER)

X(56, "Observational re-analysis of the MG-286 recorded arms (P001..P030)",
  "On the 30 MG-286 benchmark prompts, how do the recorded Claude arms (direct MGL, MGL with two read-only tools, A4 = direct MGL plan plus the offline MG-281 refinement) and the recorded local Qwen arms (direct MGL, MGL with tools) compare on accepted-plan validity and on the adherence of their stored accepted plans, re-realised offline through the studio CLI?",
  ["C05-R1", "C01-R2", "C02-R4", "C11-R1"], ["R6-198"],
  "Observational, recorded data only, no new provider call. Data (committed, read-only): .autonomy/evidence/MG-286/real-claude-20261201T2103Z/ (cells.jsonl: 56 claude-direct-mgl, 55 claude-tools and 54 A4 cells, model claude-opus-5-5, seeds 2026 and 7; mgl/: 54 claude-direct-mgl and 55 claude-tools accepted MGL files; wire.jsonl, result.json) and .autonomy/evidence/MG-286/real-qwen-ctx66048-20261202T0220Z/ (cells.jsonl: 59 local-llm and 59 local-llm-tools cells, seeds 2026, 7 and 99; mgl/: 46 local-llm and 28 local-llm-tools accepted MGL files; wire.jsonl, result.json), real-comparative-report-20261202.json and real-run-meta.json (matched budget: same system prompt and user text, max_tokens 8192, up to 2 repair turns, up to 6 tool iterations), prompts from docs/benchmarks/round2-comparative-tuning.json. Definitions (fixed before the run): an accepted plan is a cell with `status == ok` and a non-empty `mgl_sha256` (the cells' `accepted` field counts accepted refinement proposals, is 0 for every claude-direct-mgl and claude-tools cell, and is never used); engine drift rule: every accepted MGL file is re-realised on the pinned current build, the primary and all adherence values use these current-build realisations, and the identity of the recorded midi_sha256 (made by tests/tools/real_validation.cpp at the MG-286 commit) with the current-build midi_sha256 is reported per arm as a secondary drift census, never as an exclusion; A4 shares its mgl_sha256 with the claude-direct-mgl cell of the same prompt and seed in all 54 cells, so plan-level A4 vs direct adherence is identical by construction (stated in the result) and the A4 contrast is scored only on the score-level adherence fields of the re-derived refined score. Steps through the studio CLI: verify each MGL file against its cell's mgl_sha256; re-realise with the cell seed on the current build (R6-009) and record the drift census against the recorded midi_sha256; re-derive the A4 refined score offline (R6-011) from the claude-direct-mgl plan of the same prompt and seed; score every accepted plan's current-build realisation with R6-007 against the prompt's checkable fields. Comparisons: claude-tools vs claude-direct-mgl (primary), A4 vs claude-direct-mgl, local-llm-tools vs local-llm; Claude vs Qwen descriptive only.",
  "Unit = prompt (mean over the seeds present), n = 30 prompts paired within provider; achieved n per contrast (prompts with at least one cell in both arms) stated. With n=30 an exact Wilcoxon signed-rank has about 0.8 power near a standardised paired effect of 0.55 at alpha 0.05; the MDE at the achieved n is reported. Limits stated in the result: observational recorded runs (one model version per provider, one date each, effort low, one prompt kit, uneven Qwen seeds), not RQ01 (no direct-notes arm), not a new sample, Claude and Qwen runs differ in date and configuration.",
  "Prompt-level R6-007 adherence pass rate of the accepted plans, claude-tools minus claude-direct-mgl (a cell without an accepted plan, i.e. not `status == ok` with a non-empty mgl_sha256, scores 0; adherence is scored on the current-build realisation).",
  "Accepted-plan rate per arm (Wilson); repair-turn count per accepted plan per arm; A4 vs claude-direct-mgl on the score-level adherence fields of the refined score only (plan-level adherence identical by construction); local-llm-tools vs local-llm adherence; integrity census (mgl_sha256 matches); engine drift census (recorded vs current-build midi_sha256 identity per arm, and A4 re-derived vs recorded midi_sha256); Claude vs Qwen descriptive table; Qwen seed-to-seed spread of adherence per prompt (descriptive).",
  "Exact Wilcoxon signed-rank on paired prompt means, Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed 20261203, prompts resampled); Holm across the secondary contrasts; Wilson intervals for rates; no test across providers.",
  "Fixed n (the stored cells); single pass; no new calls.", "offline",
  "claude-tools not higher than claude-direct-mgl on the primary (p >= 0.05 or CI includes 0). Integrity: any MGL file whose sha256 differs from its cell is excluded and listed (never repaired).",
  "C05-R1 may cite a recorded-arm adherence difference for tools vs direct MGL, observational, for claude-opus-5-5 with the MG-286 prompt kit only (n=30 prompts).",
  "C05-R1 says the recorded tool arm did not differ from direct MGL at n=30 prompts (MDE stated), for that model and prompt kit only; observational.",
  "Direct MGL scores higher than tools: C05-R1 says tool observations did not help in the recorded runs.",
  excl=("Failed cells are not excluded: they count as 0 on the primary and in the accepted-plan rate. Only MGL files with a "
        "hash mismatch are excluded, each listed in attempts.jsonl; no exclusion based on a metric value."),
  seeds=("Recorded seeds as stored in cells.jsonl (Claude 2026 and 7; Qwen 2026, 7 and 99); binaries pinned by sha256 with "
         "compiler full version and flags (R6-003); evidence files pinned by sha256 in the manifest; entry hash checked by "
         "the R6-002 runner. No provider call: the recorded model ids are data, not a new sample."))
