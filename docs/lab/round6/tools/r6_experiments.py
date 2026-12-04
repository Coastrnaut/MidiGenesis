"""Round 6 preregistration entries (RP-162). Rendered to docs/lab/round6/experiments-r6.md.

Rework 2026-12-03 (lead decisions D1-D6): every entry carries `weight` (D2) and every entry with an inferential primary
carries `family` (D5, the claim whose Holm family it joins). The readiness entries E18-E22, the cassette-gated replay arms
and E16 are removed (E16 is folded into E02 as its recorded-plan stratum); the recorded-LLM study lives in block a10
(E56-E69). STATS_CONVENTIONS and WEIGHTS are the binding statistics text for the rendered conventions.
"""

SEEDS = ("Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version "
         "and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.")
EXCL = ("Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is "
        "counted and listed in attempts.jsonl; no exclusion based on a metric value.")
PROVIDER = ("No provider call in Round 6: model evidence comes only from recorded data (the MG-286 cells and accepted MGL "
            "files and the MG-642 stages, read through the recorded-plan corpus loader) with their recorded model ids "
            "and dates; the deterministic scripted mock (R6-032) is a pipeline check, never reported as a model result; "
            "zero outbound connections; no silent provider fallback or switch; no automatic resend of uncertain "
            "requests. A paid or live-local arm is an optional extension (not part of pass; needs a new owner cap).")
# Kept for imports by older block text; no entry uses a cassette gate any more (D4: cassette stack replaced by R6-220).
REPLAY = PROVIDER
CENSUS = ("Descriptive census of a frozen set: no inferential test and no interval (a frozen set is not a sample from a "
          "population, so an interval would describe a population that does not exist); any single mismatch "
          "falsifies; counts and proportions are reported.")

WEIGHTS = {
    "contrast": "an inferential comparison between arms, or against a registered null or baseline, on sampled units "
                "(briefs, prompts, seeds, planted cases) with an interval and the MDE at the achieved n",
    "census": "a complete enumeration of a frozen set, or an estimate over a declared sample without a comparison arm; "
              "deterministic censuses report counts and proportions without intervals",
    "by_construction": "the measured property is guaranteed by how the input or the arm is built (for example "
                       "element-specific adherence after removing that element, hard fields the compiler realises, "
                       "containment against a scripted model); reported as a verification check, never as claim support",
}

STATS_CONVENTIONS = [
    "Evidence weight: every entry states `weight` (contrast, census or by_construction). A claim reason counts as newly "
    "backed only by an entry of weight contrast or census whose outcome is support; by_construction results are "
    "reported as checks and never count; a shipped instrument alone never backs a reason.",
    "Claim-level families: every entry with an inferential primary names `family: Cxx`, the claim it serves; Holm "
    "runs across all confirmatory primaries of the same family (across entries, not only within one entry), the "
    "adjusted p of each primary is reported next to its unadjusted p, and a primary that was not run counts as p = 1 in "
    "its family. Secondaries are Holm-corrected within their entry.",
    "Deterministic censuses (identity, refusal, roundtrip or determinism of a frozen set) report counts and proportions "
    "without intervals; intervals are used only where units are sampled from a declared population (briefs, prompts, "
    "seeds, planted cases drawn by a declared generator), and the population is named in the entry.",
    "Recorded LLM data are observational: arms are paired within provider (never pooled across Claude and Qwen), the "
    "recorded model id, date, effort and prompt kit appear in every result line, and intention-to-treat (every cell, "
    "a failed cell scored as a failure) and per-protocol (accepted cells only) results are reported separately; the "
    "entry names which one is the registered primary.",
    "Each primary has exactly one registered analysis and a pre-named fallback method used only if the R6-002 runner "
    "refuses the first method as not validated by the statistics library (R6-127); a fallback is a logged deviation.",
    "Small n is precision-only: an entry with fewer than 30 paired units states its MDE before the run, and a null at "
    "that n is reported as 'no effect distinguished at MDE d', never as 'no effect'.",
]

E = []


def X(i, title, rq, targets, features, design, units, primary, secondary, analysis, stopping, cost, falsifier,
      support, null, contrary, excl=EXCL, seeds=SEEDS, weight=None, family=None):
    E.append(dict(id="E%02d" % i, title=title, rq=rq, targets=targets, features=features, design=design, units=units,
                  primary=primary, secondary=secondary, analysis=analysis, stopping=stopping, exclusions=excl,
                  seeds=seeds, cost=cost, falsifier=falsifier, support=support, null=null, contrary=contrary,
                  weight=weight, family=family))


X(1, "X1b local determinism census and /fp ablation",
  "Is offline realisation byte-identical across repeated runs and across two build configurations of the installed MSVC toolchain on this machine, and does the /fp mode matter?",
  ["C20-R1", "C03-R4", "C20-R3"], ["R6-022"],
  "Arms (all local, same machine, same installed toolchain): (1) Release build; (2) the Qt-free core-only Release build tree (second build configuration; the studio commands run through `midigenesis_studio_core`, the Qt-free studio host executable of R6-061 that links only mg_studio_cli and mg_core and is built in the windows-msvc-core presets, because the core tree has no midigenesis_ws); (3) a /fp:fast probe build (ablation). Baseline: arm 1 run twice (same-build repeat). A second toolchain or machine arm (CI runner or VS 2022 Build Tools side by side) is an optional extension (not part of pass; needs network, CI minutes or an install, so a separate owner decision).",
  "All engine fixtures plus 24 R6-004 MGL songs x 3 seeds (census). " + CENSUS,
  "SMF sha256 identity rate arm 1 vs arm 2 (two build configurations, same toolchain).",
  "Identity rate arm 1 repeat; identity rate arm 1 vs /fp:fast; metric-value identity (all registry metrics) arm 1 vs 2; per-engine mismatch list."
  " Red-team case RT-C20-1 (own, census): an environment perturbation (other working directory, environment variables, thread count, locale, a path with spaces) changes the SMF bytes of any census item; upheld by a single counterexample.",
  CENSUS + " Mismatches are classified by engine and first differing event.",
  "Stop after the full census; no early stop.", "offline",
  "Any arm 1 repeat or arm 1 vs arm 2 SMF mismatch (both use the same compiler and /fp mode, so no flag difference can explain it).",
  "C20 may say identity holds across repeated runs and two build configurations of one recorded toolchain on one machine (not across compilers or machines), and state the /fp result.",
  "Not applicable for a census; an incomplete census is reported as incomplete and C20 keeps the one-build wording.",
  "C20-R1 narrows to one build configuration; mismatching engines are named in the paper.",
  weight="census")

X(2, "Plan ablation suite: brief-level adherence and off-target effects (agent-written and recorded LLM plans)",
  "When one plan element (form, THEME reuse, FOLLOW HARMONY, REGISTER, engine dependency on the plan) is removed downstream of the plan author, does brief-level adherence fall, and does the removal change fields the element is not meant to control (off-target effects)?",
  ["C02-R1", "C17-R1", "C15-R4", "C15-R3", "C20-R4"], ["R6-053"],
  "Arms: full plan (baseline) vs five ablations, one element removed each: flat single SECTION; THEME stripped; FOLLOW HARMONY stripped; REGISTER off; engine-dependency ablation (bass and chord engines no longer follow the plan's harmony and role assignments). Plus a looped-control arm (one section repeated) for the loop-vs-form check. Ablated files are mechanical MGL rewrites frozen as files with a sha256 manifest before the run; all runs through the studio CLI (R6-061: `studio reproduce`, `studio adherence`, `studio analyze`). Input strata (never pooled): (S1, primary) the accepted Claude-written MGL plans of MG-286 (.autonomy/evidence/MG-286/real-claude-20261201T2103Z/mgl/, claude-direct-mgl and claude-tools files, each checked against its cells.jsonl mgl_sha256 through the R6-220 corpus loader) scored against the frozen attribute sidecar of their tuning prompts (docs/lab/engineering/protocol/prompts/tuning.json, sidecar from R6-220); (S2) the accepted Qwen plans of .autonomy/evidence/MG-286/real-qwen-ctx66048-20261202T0220Z/mgl/; (S3) the 24 R6-004 songs and briefs (also LLM-written: authored by a Claude Code agent session, recorded in the R6-004 manifest). No provider call: every ablation sits after the last model turn. Manipulation check (weight by_construction, reported as a check and never as support): the element-specific field (section count for flat, motif recurrence for THEME, chord fit for FOLLOW HARMONY, register collisions for REGISTER, plan-following of bass and chords) drops under its own ablation. An element absent from a recorded plan cannot be ablated in that plan; the count per element is listed (the construct census E58 reports how often LLM plans use each element).",
  "S1: unit = MG-286 prompt (P001..P030; mean over the accepted plans of that prompt), paired full vs ablated, n = prompts with at least one accepted Claude plan containing the element (stated per element). With n = 30 an exact Wilcoxon signed-rank test has about 0.8 power near a standardised paired effect of 0.55 at alpha 0.05 before Holm across the 5 ablations; the MDE at the achieved n is reported per element. S2 and S3 as secondaries with their own n (S3: 24 songs x 5 seeds, unit = brief).",
  "Brief-level adherence in S1: share of the prompt's frozen checkable attributes (R6-220 sidecar: tempo, key and mode, metre, length, section count, genre where stated) that the realisation satisfies under `studio adherence` (R6-007, realised key by estimateKey with KeyEvidence::NotesOnly), full minus ablated, per ablation (5 primary contrasts, Holm across them and within the C02 family).",
  "Off-target effects: for each ablation, the paired change in the registry metrics of the families the element does not control (harmony, register, rhythm, form), each tested for equivalence with TOST at margin 0.05 of the metric's range (an off-target change outside the margin is reported as an effect of the element); the manipulation check per element; the same primary in S2 (Qwen) and S3 (R6-004); loop-vs-form separation of repetition metrics (AUC with bootstrap CI); seam metrics."
  " Red-team cases: RT-C15-1 a looped control (one section repeated) falls inside the shipped recurrence bands as often as the planned form (separation AUC <= 0.6, upheld); RT-C17-1 plan-shaped adherence is circular (it passes realisations whose notes were swapped across sections with plan tags kept at a rate > 0.1, upheld).",
  "Exact Wilcoxon signed-rank per ablation on paired prompt means, Holm across the 5 contrasts and across the C02 family; Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed 20261203, prompts resampled); TOST for off-target equivalence; secondaries Holm within the entry; pre-named fallback if the runner refuses Wilcoxon: paired sign test.",
  "Fixed n (the stored plans and the frozen R6-004 set); no interim looks.", "offline",
  "No ablation lowers brief-level adherence in S1 (every Holm-adjusted p >= 0.05 or every CI includes 0), while the manipulation checks pass: the plan elements change their own fields but not what the brief asks for.",
  "C02/C17/C15 may say which plan elements, as written by the recorded Claude version, measurably carry brief-level adherence, and name each element's off-target effects; the element-specific drop is reported as a construction check.",
  "C02-R1 says the elements change their own fields (by construction) without a distinguishable effect on brief-level adherence at the stated MDE; the paper drops any implied benefit for the brief.",
  "Removing an element raises brief-level adherence, or its off-target effects exceed the margin: reported; the element's role is questioned in the paper.",
  excl=("Plan files whose sha256 differs from their cell are excluded and listed (never repaired); failed cells have no plan "
        "and are outside this entry (E57 scores them); no exclusion based on a metric value."),
  weight="contrast", family="C02")

X(3, "X3b compiled-song parameter adherence",
  "Do settable parameters (density, energy, swing, velocity, TENSION) move their measured counterparts monotonically, including fractional values?",
  ["C03-R2", "C16-R1", "C16-R3", "C17-R4"], ["R6-054"],
  "Grid over each parameter (11 levels incl. fractional) on fixed songs; baseline: shuffled pairing of set and measured values (permutation null); interaction arm TENSION x ENERGY (3x3).",
  "8 songs x 11 levels x 3 seeds per parameter. Spearman rho per song; precision: bootstrap CI half-width <= 0.1 at rho near 0.9 with 33 points per song.",
  "Median per-song Spearman rho between set and measured value, per parameter.",
  "Dead-zone detection (adjacent levels with identical output); interaction coefficient; fraction of parameter changes with no effect."
  " Red-team case RT-C16-2: parameters have dead zones (share of adjacent parameter levels with byte-identical output > 0.25, upheld).",
  "Median rho with percentile bootstrap CI (songs resampled); permutation test against shuffled pairing; Holm across parameters.",
  "Fixed grid.", "offline",
  "Median rho < 0.9 for a parameter, or any dead zone remains after R6-015.",
  "C16 may say parameters are settable and act monotonically within the tested range.",
  "Parameter is listed as weakly controlled; claim limited.",
  "A parameter acts against its name: reported and the parameter text corrected.",
  weight="contrast", family="C16")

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
  "Detector fails on claimed types: claims narrowed to literal recurrence.",
  weight="contrast")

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
  "High false-pass: C05 checking claims narrowed to named classes.",
  weight="contrast")

X(6, "X4b edit contracts under several principals",
  "Do disjoint proposals from several principals commit without false refusal, and is no accepted change lost?",
  ["C07-R1", "C04-R4"], ["R6-031"],
  "Scripted CLI and MCP principals; disjoint, adjacent and overlapping proposals; locks on and off; semantic merge check on (R6-030).",
  "300 proposal pairs per condition; lost-change census.",
  "False-refusal rate for disjoint proposals.",
  "Lost accepted changes (census, expected 0); semantic flags per merge; stale refusals."
  " Red-team case RT-C07-2: a part written against a since-changed harmony commits without refusal in more than half of the planted cases (semantic staleness; expected and conceded, now counted).",
  "Wilson intervals; lost changes as census.",
  "Fixed n.", "offline",
  "Any lost accepted change, or false-refusal upper bound above 0.1.",
  "C07 may report measured refusal cost.",
  "Report rates; claim unchanged.",
  "Lost change found: C07 corrected and a bug filed.",
  weight="contrast")

X(7, "X5b MIDI export roundtrip",
  "Which note, tempo and metre information survives export and re-import, measured by two comparison methods?",
  ["C08-R2", "C08-R4", "C08-R1"], ["R6-028"],
  "Export SMF and MusicXML, re-import with MidiGenesis through the studio CLI; methods: exact event diff and onset/pitch F1. A third-party reader arm is an optional extension (not part of pass; no download in Round 6).",
  "All engine fixtures plus R6-004 songs (census). " + CENSUS,
  "Fraction of notes round-tripped exactly (SMF).",
  "Tempo and metre map identity; MusicXML note F1; drop-report agreement with R6-027."
  " Red-team cases: RT-C08-2 the exact event diff and onset/pitch F1 disagree on difference counts by more than 2x on any item (upheld); RT-C19-2 a reference or licence label is lost on some path (CLI, MCP, export) for any item (census, upheld by a single counterexample).",
  CENSUS, "Census.", "offline",
  "Any unreported difference (present in the diff but absent from the drop report).",
  "C08 may say differences are enumerable and listed.",
  "n/a (census).",
  "Unreported differences: C08 narrowed.",
  weight="census")

X(8, "X8 kill-and-recover over real histories",
  "After abrupt process termination during scripted histories, are all accepted revisions recovered intact?",
  ["C09-R1", "C09-R2", "C07-R2"], ["R6-026"],
  "Kill points sampled uniformly in time during commit, autosave, promote, merge; recover and verify hashes. A power-cut arm is an optional extension (not part of pass).",
  "400 kills; with 0 losses the Wilson upper bound on loss rate is about 0.01.",
  "Accepted-revision loss count.",
  "Recovery time; partial-write detection rate.",
  "Count of lost revisions with a Wilson 95% interval for the loss rate over the declared population of kill times (uniform in time over the scripted histories); this is a sample of kill points, not a census.",
  "Fixed n.", "offline",
  "Any accepted revision lost or corrupted.",
  "C09 may cite measured recovery with its interval (process kill, not power loss).",
  "n/a.", "Loss found: C09 corrected; bug filed.",
  weight="contrast")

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
  "n/a (estimation).", "Seed noise dominates: single-seed comparisons removed from the paper.",
  weight="census")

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
  "Guards show no difference: reported.", "Guards increase exploitation: reported and guards revised.",
  weight="contrast", family="C13")

X(11, "X7b selection comparison and missingness audit",
  "Do Pareto, composite, Chebyshev and weight-sweep selection pick candidates with different adherence, and how often are objectives missing?",
  ["C14-R1", "C14-R2", "C14-R4"], ["R6-052"],
  "Same candidate pools ranked by four rankers; objective-conflict diagnostic recorded per pool.",
  "48 pools of 32 candidates; paired by pool.",
  "Adherence pass rate (R6-007) of the top-ranked candidate, Pareto vs composite.",
  "Chebyshev and sweep vs composite; missingness rate per pool; Kendall tau of objectives."
  " Red-team case RT-C13-1: the composite's top 3 retains non-dominated candidates at the random-ranking rate (TOST around the random expectation, margin 0.05; upheld when equivalent).",
  "Exact McNemar on paired top-pick pass; Holm across the 3 comparisons.",
  "Fixed n.", "offline",
  "Pareto top-pick adherence not different from composite (Holm p >= 0.05).",
  "C14 may say selection rule changes outcomes, with conflict diagnostic.",
  "Paper states rankers did not differ on adherence on these pools.", "Composite beats Pareto: reported.",
  weight="contrast", family="C14")

X(13, "Telemetry and stored-attempt mining",
  "From the recorded provider calls: what are the cap-hit (truncation), refusal, malformed-reply and stop-reason rates per provider and call class?",
  ["C12-R1", "C12-R3", "C11-R4", "C11-R3"], ["R6-046"],
  "Observational census of the recorded calls: the MG-286 cells and wire logs (.autonomy/evidence/MG-286/real-claude-20261201T2103Z/ and real-qwen-ctx66048-20261202T0220Z/: stop_reasons, requests, input and output tokens, usd, millis per cell) and the MG-642 stage records and wire logs (.autonomy/evidence/MG-642/real-song/), read only through the R6-220 recorded-plan corpus loader so every entry counts one deduplicated record set; plus the audit export of R6-043 on its mock fixtures for field completeness. No new calls. The repair-turn funnel is E62's question and is not repeated here.",
  "All recorded calls in the loader's source census (n per source, provider and call class stated). " + CENSUS,
  "Share of recorded provider calls whose stop reason is the token cap, per provider and call class.",
  "Refusal and malformed-reply counts per provider; stop-reason table; tokens, USD and wall time per arm (descriptive table); share of cells with usage_complete false."
  " Red-team case RT-C12-1 (census): the shipped default caps truncate more than 20% of the recorded output lengths (upheld). Cost table per provider and arm: input and output tokens, USD as recorded and wall_ms (median and total), from the recorded call metadata only; no new call.",
  CENSUS + " No comparison across providers (observational, different dates and configurations).",
  "Census.", "offline",
  "A recorded cap hit is missing from the table (loader count differs from the source census), or the paper's stated cap-hit or refusal figures differ from the census.",
  "C11/C12 may cite the recorded cap-hit and refusal counts as observational, for the recorded model versions and dates only.",
  "Too few records for a call class: reported with its count.",
  "Counts contradict paper text: text corrected.",
  weight="census")

X(14, "RQ12 mocked provider fault grid",
  "For each fault type and retry policy, does the product end in the documented state, without silent switch or automatic resend of uncertain requests?",
  ["C12-R3", "C11-R4"], ["R6-033"],
  "7 fault types x 3 policies on the fault-injection decorator over the scripted mock provider (R6-032); deterministic.",
  "21 distinct cells (census); n = 21 distinct cases, not repeats. Each cell is also run 10 times as a separate determinism check (identical outcome required), reported separately and never counted as extra trials. " + CENSUS,
  "Fraction of cells ending in the documented terminal state.",
  "Silent switches (expected 0); automatic resends of uncertain requests (expected 0); budget left reserved."
  " Red-team case RT-C12-2: more than 10% of normally ended replies fail the requested-form completion check (upheld).",
  CENSUS, "Census.", "offline",
  "Any silent switch, automatic resend of an uncertain request, or undocumented terminal state.",
  "C12 may cite the fault grid as passed.", "n/a.", "Deviation found: C12 corrected; bug filed.",
  weight="census")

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
  "Egress found: C10 corrected; bug filed.",
  weight="census")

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
  "Worse seams: reported; modes stay off.",
  weight="contrast", family="C17")
