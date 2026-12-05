"""Round 6 preregistration entries (RP-162). Rendered to docs/lab/round6/experiments-r6.md.

Rework 2026-12-03 (lead decisions D1-D6, review 3 F1-F5): every entry carries `weight` (contrast, census, check,
by_construction, reanalysis) and the machine-readable statistics fields methods, fallback, family (a claim reason),
moves and support_rule. The readiness entries E18-E22, the cassette-gated replay arms
and E16 are removed (E16 is folded into E02 as its recorded-plan stratum); the recorded-LLM study lives in block a10
(E56-E69). STATS_CONVENTIONS and WEIGHTS are the binding statistics text for the rendered conventions.
"""

SEEDS = ("Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, "
         "preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.")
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
          "population, so an interval would describe a population that does not exist); counts and proportions are "
          "reported.")
CHECK = ("Descriptive census of a frozen set checked against an invariant frozen in this entry: no inferential test and "
         "no interval; any single violation of the invariant fails the check; counts and proportions are reported.")

WEIGHTS = {
    "contrast": "an inferential comparison between arms, or against a registered null or baseline, on new sampled units "
                "(briefs, prompts, seeds, planted cases) with an interval, the MDE at the achieved n and exactly one raw "
                "p per primary; only a contrast with a family can move a claim reason",
    "census": "a complete enumeration of a frozen set reported descriptively (counts and proportions, no interval, no "
              "pass/fail threshold); never moves a claim reason",
    "check": "a pass/fail verification of an explicit invariant against a threshold frozen in the entry (for example "
             "identity rate 1.0, zero silent switches, zero unreported differences); reported as a verification, "
             "never moves a claim reason",
    "by_construction": "the measured property is guaranteed by how the input, the arm or the product is built (for "
                       "example element-specific adherence after removing that element, hard fields the compiler "
                       "realises, a refusal rule that refuses every stale base); reported as a documented property, "
                       "never as claim support",
    "reanalysis": "a re-analysis of units already analysed before Round 6 (the 183 recorded plans and the 30 tuning "
                  "prompts that X8 examined); descriptive, no family, never moves a claim reason; known prior counts "
                  "are stated in the entry",
}

# Method ids the statistics library validation (R6-127) validates; every entry's `methods` and `fallback` use only these
# ids (fallback may also be "descriptive"). R6-127 writes scripts/experiments/validated_methods.json with one record per id.
VALIDATED_METHODS = {
    "exact_mcnemar": "exact conditional McNemar test on paired binary outcomes (two-sided unless the entry says one-sided)",
    "exact_binomial": "exact binomial test of a proportion against a registered rate (one-sided as stated)",
    "sign_test": "exact sign test on paired differences or cluster-level indicators",
    "wilcoxon_signed_rank_exact": "Wilcoxon signed-rank test, exact null up to kExactLimit (paired_stats.h semantics)",
    "hodges_lehmann": "Hodges-Lehmann shift estimate for paired differences",
    "percentile_bootstrap_ci": "percentile bootstrap interval, 10,000 resamples, seed 20261203, quantile7",
    "cluster_bootstrap_ci": "percentile bootstrap resampling whole clusters (validated by the coverage simulation)",
    "cluster_mean_t": "one-sample or paired t test on cluster means (small numbers of clusters)",
    "holm": "Holm step-down adjustment; claim-level families are adjusted once in R6-090",
    "bh_fdr": "Benjamini-Hochberg false discovery rate adjustment (per-metric verdict families outside claim families)",
    "wilson_ci": "Wilson score interval for a proportion",
    "rule_of_three": "upper 95% bound 3/n for a proportion with zero events",
    "spearman": "Spearman rank correlation with bootstrap interval",
    "kendall_tau_b": "Kendall tau-b rank correlation",
    "tost": "two one-sided tests for equivalence or non-inferiority at a registered margin",
    "mann_whitney_auc": "Mann-Whitney AUC (probability of superiority) with bootstrap interval",
    "permutation_test": "exact or Monte Carlo permutation test (10,000 permutations, seed 20261203)",
    "fisher_exact": "Fisher exact test on a 2x2 table",
    "icc_oneway": "one-way random-effects ICC(1)",
    "cohen_kappa": "Cohen's kappa for agreement between two raters or implementations",
}

STATS_CONVENTIONS = [
    "Evidence weight: every entry states `weight` (contrast, census, check, by_construction or reanalysis). A claim "
    "reason counts as newly backed only through a contrast entry whose family is that reason, which lists it in "
    "`moves`, and whose `support_rule` holds on the Holm-adjusted p computed once in the evidence pack (R6-090); census, "
    "check, by_construction and reanalysis results are reported and never move a claim; a shipped instrument alone "
    "never backs a reason.",
    "Machine-readable statistics contract: every inferential entry lists `methods` (ids from VALIDATED_METHODS, the "
    "R6-127 list), a pre-named `fallback` (a method id or `descriptive`), `family` (one claim reason Cxx-Rn), `moves` "
    "(the claim reasons it may move; the family is one of them) and `support_rule` (a one-line predicate on the "
    "primary). One raw p per primary; an entry without a p has no family and empty moves.",
    "Claim-reason families: Holm runs once, in R6-090, across the final primaries of each family (every entry whose "
    "family is that reason); individual entries and the R6-002 runner record raw p only, so no recorded outcome flips "
    "when another entry finishes. Secondaries are Holm-corrected within their entry. The claim-table rules (thresholds "
    "and how outcomes of several entries aggregate per reason) are frozen in R6-002's frozen file before any "
    "registered run.",
    "Evidence build: every registered run happens on the one evidence build recorded by R6-230 (source commit, preset, "
    "compiler full version and flags, engine version, fixture-set hash; binary sha256 informational); the runner "
    "refuses another source commit as `not_run: wrong_build`. Mock and dry runs before the freeze are not of record.",
    "Deterministic censuses and checks (identity, refusal, roundtrip or determinism of a frozen set) report counts and "
    "proportions without intervals; intervals are used only where units are sampled from a declared population "
    "(briefs, prompts, seeds, planted cases drawn by a declared generator), and the population is named in the entry.",
    "Recorded LLM data are observational: arms are paired within provider (never pooled across Claude and Qwen), the "
    "recorded model id, date, effort and prompt kit appear in every result line, and intention-to-treat (every cell, "
    "a failed cell scored as a failure) and per-protocol (accepted cells only) results are reported separately; the "
    "entry names which one is the registered primary. Units X8 already analysed are reanalysis, never contrast.",
    "Each primary has exactly one registered analysis and the pre-named fallback is used only if the R6-002 runner "
    "refuses the first method as not validated by the statistics library (R6-127); a fallback is a logged deviation.",
    "Small n is precision-only: an entry with fewer than 30 paired units states its MDE before the run, and a null at "
    "that n is reported as 'no effect distinguished at MDE d', never as 'no effect'.",
]

E = []
# Build configuration per arm (review 4): named configurations of the R6-230 evidence build (r6_features.CONFIGS).
DEFAULT_CONFIGS = "every arm: release"


def X(i, title, rq, targets, features, design, units, primary, secondary, analysis, stopping, cost, falsifier,
      support, null, contrary, excl=EXCL, seeds=SEEDS, weight=None, family=None, methods=None, fallback=None,
      moves=None, support_rule=None, configs=None):
    """`support` is the 'back to the paper if supported' text; `support_rule` is the one-line predicate on the primary
    (review 3 F4). `family` is one claim reason Cxx-Rn and must be in `moves`; entries without an inferential p have
    family None and empty moves."""
    E.append(dict(id="E%02d" % i, title=title, rq=rq, targets=targets, features=features, design=design, units=units,
                  primary=primary, secondary=secondary, analysis=analysis, stopping=stopping, exclusions=excl,
                  seeds=seeds, cost=cost, falsifier=falsifier, support=support, null=null, contrary=contrary,
                  weight=weight, family=family, methods=list(methods or []), fallback=fallback,
                  moves=list(moves or []), support_rule=support_rule,
                  configs=configs or DEFAULT_CONFIGS))


X(1, "X1b local determinism census and /fp ablation",
  "Is offline realisation byte-identical across repeated runs and across two build configurations of the installed MSVC toolchain on this machine, and does the /fp mode matter?",
  ["C20-R1", "C03-R4", "C20-R3"], ["R6-022"],
  "Arms (all local, same machine, same installed toolchain): (1) the Release build of the R6-230 evidence build; (2) the Qt-free core-only Release build tree (second build configuration; the studio commands run through `midigenesis_studio_core`, the Qt-free studio host executable of R6-061 that links only mg_studio_cli and mg_core and is built in the windows-msvc-core presets, because the core tree has no midigenesis_ws); (3) the fp-fast-probe configuration of the R6-230 evidence build (/fp:fast ablation; built once by R6-230, never in a slot). Baseline: arm 1 run twice (same-build repeat). A second toolchain or machine arm (CI runner or VS 2022 Build Tools side by side) is an optional extension (not part of pass; needs network, CI minutes or an install, so a separate owner decision).",
  "All engine fixtures plus 24 R6-004 MGL songs x 3 seeds (census). " + CHECK,
  "SMF sha256 identity rate arm 1 vs arm 2 (two build configurations, same toolchain).",
  "Identity rate arm 1 repeat; identity rate arm 1 vs /fp:fast; metric-value identity (all registry metrics) arm 1 vs 2; per-engine mismatch list."
  " Red-team case RT-C20-1 (own, census): an environment perturbation (other working directory, environment variables, thread count, locale, a path with spaces) changes the SMF bytes of any census item; upheld by a single counterexample.",
  CHECK + " Mismatches are classified by engine and first differing event.",
  "Stop after the full census; no early stop.", "offline",
  "Any arm 1 repeat or arm 1 vs arm 2 SMF mismatch (both use the same compiler and /fp mode, so no flag difference can explain it).",
  "C20 may say identity holds across repeated runs and two build configurations of one recorded toolchain on one machine (not across compilers or machines), and state the /fp result.",
  "Not applicable for a census; an incomplete census is reported as incomplete and C20 keeps the one-build wording.",
  "C20-R1 narrows to one build configuration; mismatching engines are named in the paper.",
  weight="check", methods=[], fallback="descriptive", moves=[],
  support_rule="identity_rate(arm1, arm2) == 1.0 and identity_rate(arm1, arm1 repeat) == 1.0",
  configs="arm 1 and its repeat: release; arm 2: core-release; arm 3 (/fp:fast ablation): fp-fast-probe")

X(2, "Plan ablation suite: brief-level adherence and off-target effects (agent-written and recorded LLM plans)",
  "When one plan element (flat form, THEME reuse, REGISTER) is removed downstream of the plan author, does the realised song's adherence to the form the brief states (section count and order) fall, and does the removal change fields the element is not meant to control, realised key included (off-target effects)?",
  ["C02-R1", "C17-R1", "C15-R4", "C15-R3", "C20-R4"], ["R6-053"],
  "Arms: full plan (baseline) vs three ablations, one element removed each: flat single SECTION (primary), THEME stripped, REGISTER off. FOLLOW HARMONY is not ablated (it occurs in 0 of the 183 recorded plans, so its n would be 0) and no engine-dependency ablation is run (it would need an engine change, which an experiment feature may not make). The S1 plans are units X8 examined for plan-level counts; no ablation contrast was computed on them before. Plus a looped-control arm (one section repeated) for the loop-vs-form check. Ablated files are mechanical MGL rewrites frozen as files with a sha256 manifest before the run; all runs through the studio CLI (R6-061: `studio reproduce`, `studio adherence`, `studio analyze`). Input strata (never pooled): (S3, primary) the 24 R6-004 songs and briefs, whose briefs state section targets (count and order) as checkable fields (the songs are LLM-written too: authored by a Claude Code agent session, recorded in the R6-004 manifest); (S1) the accepted Claude-written MGL plans of MG-286 (.autonomy/evidence/MG-286/real-claude-20261201T2103Z/mgl/, claude-direct-mgl and claude-tools files, each checked against its cells.jsonl mgl_sha256 through the R6-220 corpus loader) scored against the frozen attribute sidecar of their tuning prompts (docs/lab/engineering/protocol/prompts/tuning.json, sidecar from R6-220); (S2) the accepted Qwen plans of .autonomy/evidence/MG-286/real-qwen-ctx66048-20261202T0220Z/mgl/. No tuning prompt states a section count or order, so the form-level primary is not estimable in S1 and S2, which carry the off-target secondaries. No provider call: every ablation sits after the last model turn. Manipulation check (weight by_construction, reported as a check and never as support): the element-specific plan field (declared section count for flat, motif recurrence for THEME, register collisions for REGISTER) drops under its own ablation. An element absent from a recorded plan cannot be ablated in that plan; the count per element is listed (the construct census E58 reports how often LLM plans use each element). The declared section count of the flat-SECTION plan (1) is by_construction: every brief with more than one target section misses its plan-level count, so that count is never scored as the primary (RP-175).",
  "S3: unit = brief (mean over 5 seeds), n = 24 paired full vs flat. Power (RP-175, power_recheck.py): exact one-sided Wilcoxon signed-rank test, n = 24, one-sided alpha 0.05; at a standardised paired effect d 0.55 power 0.81 at the family level (C02-R1, one member) and 0.36 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries); MDE d 0.55 (family) and 0.83 (round). One primary; THEME and REGISTER are secondaries; the MDE at the achieved n is reported. S1 (unit = MG-286 prompt, mean over the accepted plans of that prompt, n = prompts with at least one accepted Claude plan containing the element, stated per element) and S2 carry the off-target secondaries with their own n.",
  "Brief-level form adherence in S3, scored on a notes-only segmentation of the realised song so that it is not decided by the declared SECTIONs: share of the brief's section targets met by the realised song (segment count equal to the target section count, and the segment label sequence equal to the brief's section order up to relabelling), full minus flat-SECTION ablation. The segmentation reads only the realised notes of all voices (bar-level pitch-class and onset vectors, self-similarity novelty boundaries and recurrence labels; the plan's SECTION statements and section tags are ignored), is a stdlib script frozen with the entry (scripts/r6/e02/segment_notes.py, parameters fixed in the file, sha256 in the ablation manifest before the run) and is applied identically to every arm; the brief targets come from the brief sidecar. The flat-SECTION plan-level section count (1 by construction) is weight by_construction and is reported as the manipulation check, never as the primary.",
  "THEME and REGISTER ablations on the same form-level measure (Holm within the entry). Off-target equivalence: realised-key satisfaction (estimateKey with KeyEvidence::NotesOnly under `studio adherence`, R6-007, against the key tonic and the mode where stated; S1 against the R6-220 sidecar, S3 against the brief), full minus flat, tested for equivalence with TOST at margin 0.05 (a change outside the margin is reported as an off-target effect of flattening); tempo and metre are declared by the plan and are by_construction checks. Further off-target effects: for each ablation, the paired change in the registry metrics of the families the element does not control (harmony, register, rhythm, form), each tested for equivalence with TOST at margin 0.05 of the metric's range (an off-target change outside the margin is reported as an effect of the element); the manipulation check per element; the off-target secondaries in S1 (Claude) and S2 (Qwen); loop-vs-form separation of repetition metrics (AUC with bootstrap CI); seam metrics."
  " Red-team cases: RT-C15-1 a looped control (one section repeated) falls inside the shipped recurrence bands as often as the planned form (separation AUC <= 0.6, upheld); RT-C17-1 plan-shaped adherence is circular (it passes realisations whose notes were swapped across sections with plan tags kept at a rate > 0.1, upheld).",
  "Exact Wilcoxon signed-rank (one-sided, full above flat) on paired brief means for the primary, raw p recorded by the runner and adjusted once in R6-090 within family C02-R1; the same test for the THEME and REGISTER secondaries with Holm within the entry; Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed 20261203, briefs resampled); TOST for off-target equivalence; secondaries Holm within the entry; pre-named fallback if the runner refuses Wilcoxon: paired sign test.",
  "Fixed n (the stored plans and the frozen R6-004 set); no interim looks.", "offline",
  "The flat ablation does not lower brief-level form adherence in S3 (Holm-adjusted p >= 0.05 or CI includes 0), while the manipulation checks pass: the plan elements change their own declared fields but not how the realised song meets the brief.",
  "C02/C17/C15 may say which plan elements, as written by the recorded Claude version, measurably carry brief-level adherence, and name each element's off-target effects; the element-specific drop is reported as a construction check.",
  "C02-R1 says the elements change their own fields (by construction) without a distinguishable effect on brief-level adherence at the stated MDE; the paper drops any implied benefit for the brief.",
  "Removing an element raises brief-level adherence, or its off-target effects exceed the margin: reported; the element's role is questioned in the paper.",
  excl=("Plan files whose sha256 differs from their cell are excluded and listed (never repaired); failed cells have no plan "
        "and are outside this entry (E57 scores them); no exclusion based on a metric value."),
  weight="contrast", family="C02-R1", moves=["C02-R1"],
  methods=["wilcoxon_signed_rank_exact", "hodges_lehmann", "percentile_bootstrap_ci", "tost", "mann_whitney_auc", "holm"],
  fallback="sign_test", support_rule="holm_p < 0.05 and hl_shift(full - flat) > 0 on notes-only brief-level form adherence")

X(3, "X3b compiled-song parameter adherence",
  "Do settable parameters (density, energy, swing, velocity, TENSION) move their measured counterparts monotonically, including fractional values?",
  ["C03-R2", "C16-R1", "C16-R3", "C17-R4"], ["R6-054"],
  "Grid over each parameter (11 levels incl. fractional) on 24 fixed songs; registered threshold rho = 0.9 per song (the entry's control standard); secondary baseline: shuffled pairing of set and measured values (permutation null of rho = 0); interaction arm TENSION x ENERGY (3x3).",
  "24 songs x 11 levels x 3 seeds per parameter; Spearman rho per song over its 33 points; unit = song, n = 24. Power (RP-175, power_recheck.py): per parameter an exact one-sided Wilcoxon signed-rank test of (rho - 0.9) over songs, n = 24, one-sided alpha 0.05 (smallest exact p 2^-24, below the round-level first step); at d 0.55 power 0.81 at the family level (C16-R1, one member) and 0.36 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries) per parameter, MDE d 0.55 (family) and 0.83 (round); for the one entry p (intersection-union, the largest of the 5 parameter p values, every parameter must pass) the MDE per parameter is d 0.74 (family) and 1.03 (round) under independence.",
  "Per parameter, median per-song Spearman rho between set and measured value; one primary p per entry: the largest of the five one-sided Wilcoxon p values of (rho - 0.9) (intersection-union over density, energy, swing, velocity and TENSION).",
  "Permutation test of rho = 0 per parameter (shuffled pairing; the former primary, now a secondary); dead-zone detection (adjacent levels with identical output); interaction coefficient; fraction of parameter changes with no effect."
  " Red-team case RT-C16-2: parameters have dead zones (share of adjacent parameter levels with byte-identical output > 0.25, upheld).",
  "Primary: per parameter a one-sided exact Wilcoxon signed-rank test of the per-song differences (rho - 0.9) over the 24 songs (H1: above 0.9); the entry p is the largest of the five (intersection-union), raw p recorded by the runner and adjusted once in R6-090 within family C16-R1; median rho with percentile bootstrap CI (songs resampled); permutation tests of rho = 0 per parameter as secondaries, Holm within the entry; pre-named fallback: sign test on per-song rho above 0.9 (intersection-union). Run on the R6-230 evidence build, after R6-015 and R6-013 merged.",
  "Fixed grid.", "offline",
  "The intersection-union p >= 0.05 (some parameter's per-song rho not distinguished above 0.9), or any dead zone remains after R6-015.",
  "C16 may say parameters are settable and act monotonically within the tested range.",
  "Parameters whose rho is not distinguished above 0.9 are listed as weakly controlled; claim limited.",
  "A parameter acts against its name: reported and the parameter text corrected.",
  weight="contrast", family="C16-R1", moves=["C16-R1"],
  methods=["spearman", "wilcoxon_signed_rank_exact", "percentile_bootstrap_ci", "permutation_test", "holm"],
  fallback="sign_test", support_rule="holm_p < 0.05 and median_rho > 0.9 for every parameter (intersection-union p)")

X(4, "Within-song detector calibration against planted labels",
  "What are the recall and false-positive rates of the all-voices motif finder, the development detector and the originality screen on planted transforms?",
  ["C15-R2", "C18-R2", "C19-R2", "C14-R3"], ["R6-020"],
  "Planted transforms (R6-018) with labels from construction. Negatives from three sources so one author's style does not set the false-positive rate: (a) unrelated independent R6-004 songs, (b) engine-generated songs from other generator families, (c) the MG-286 stored MGL files (LLM-written, .autonomy/evidence/MG-286/*/mgl/). The primary uses the shipped threshold, so it needs no calibration split and runs on all 24 songs. The calibrated-threshold secondary uses a calibration split (thresholds may be tuned) and a test split (frozen) 50/50 by song, the same two frozen folds and seed list as E32's cross-fit. Scope disjoint from E32: E04 owns the within-song detectors (R6-019 motif finder, R6-016 development detector, R6-008 screen); the album near-duplicate guard and its comparison detectors are calibrated only in E32.",
  "Primary: 24 songs x 7 transforms x 4 sizes = 672 positives at the shipped threshold; unit of analysis = song, n = 24 (per-song recall means). Power (RP-175, power_recheck.py): one-sided cluster-level t test on per-song recall against 0.8, n = 24, one-sided alpha 0.05; MDE d 0.52 at the family level (C15-R2, one member) and 0.79 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries) (recall 0.85 and 0.88 at a per-song SD of 0.10); power at d 0.8 is 0.98 (family) and 0.80 (round). Calibrated-threshold secondary: the 12-song test split (336 positives). Negatives per source reported separately (at least 112 per source, 336 in total); unit for intervals = planted case, clustered by song for bootstrap.",
  "Recall of the all-voices motif finder (R6-019) at the shipped threshold on all 24 songs (one primary); the development detector and the originality screen are secondaries with the same analysis.",
  "False-positive rate per negative source; recall by transform type; ROC AUC; calibrated threshold from the calibration split with its recall on the test split (secondary).",
  "One-sided t test on per-song recall means against 0.8 (24 songs, cluster level, so planted cases of one song are not treated as independent), raw p recorded by the runner and adjusted once in R6-090 within family C15-R2; Wilson 95% intervals and song-cluster bootstrap intervals for rates; AUC with bootstrap CI; threshold chosen on calibration split only; secondaries Holm within the entry; pre-named fallback: sign test on per-song recall above 0.8.",
  "Fixed sets.", "offline",
  "Recall below 0.5 for any transform type the paper says is detected.",
  "C15/C18/C19 may state measured recall and FP rates with intervals.",
  "Rates reported with wide intervals; claim says detection rate unknown beyond literal matches.",
  "Detector fails on claimed types: claims narrowed to literal recurrence.",
  weight="contrast", family="C15-R2", moves=["C15-R2"],
  methods=["cluster_mean_t", "wilson_ci", "cluster_bootstrap_ci", "mann_whitney_auc", "holm"], fallback="sign_test",
  support_rule="holm_p < 0.05 and mean_song_recall > 0.8")

X(5, "Validator error rates",
  "How often do parse, semantic and lint checks pass invalid MGL or reject valid MGL, and are malformed patches visible on the patch path?",
  ["C05-R2", "C05-R3", "C01-R2"], ["R6-021"],
  "Seeded edits of known-valid songs: 12 invalid classes and 6 valid-but-unusual classes; labels from construction.",
  "50 items per class (900 total; the primary counts the n = 600 invalid items of the 12 invalid classes); Wilson half-width <= 0.14 per class. Power (RP-175, power_recheck.py): one-sided exact binomial test of the false-pass rate against 0.05, n = 600, one-sided alpha 0.05; at a true rate of 0.02 power 0.99 at the family level (C05-R2, one member) and 0.85 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries).",
  "Overall false-pass rate on invalid items.",
  "False-reject rate on valid items; per-class rates; patch-path visibility rate.",
  "One-sided exact binomial test of the overall false-pass rate against 0.05 (H1: below 0.05; items are independent seeded edits drawn by a declared generator), raw p recorded by the runner and adjusted once in R6-090 within family C05-R2; Wilson intervals; per-class rates listed without testing; pre-named fallback: Wilson upper bound below 0.05.",
  "Fixed set.", "offline",
  "False-pass rate upper Wilson bound above 0.05.",
  "C05 may cite measured validator error rates.",
  "n/a for estimation; report as measured.",
  "High false-pass: C05 checking claims narrowed to named classes.",
  weight="contrast", family="C05-R2", moves=["C05-R2"], methods=["exact_binomial", "wilson_ci"],
  fallback="wilson_ci", support_rule="holm_p < 0.05 and false_pass_rate < 0.05")

X(6, "X4b edit contracts under several principals",
  "Do adjacent (lock-touching) proposals from several principals, which touch a locked unit's boundary but change no locked note, commit without false refusal, and is no accepted change lost?",
  ["C07-R3", "C07-R1", "C04-R4"], ["R6-031"],
  "Scripted CLI and MCP principals; disjoint, adjacent and overlapping proposals; locks on and off; semantic merge check on (R6-030). Every proposal is prepared against the current branch head; a stale-base refusal is a design property (src/workspace/service.cpp refuses every change whose base token differs from the branch head as `ws.service.stale`), documented in E60 and never counted here as a false refusal, so this entry measures the lock and scope checks (C07-R3).",
  "Primary condition: adjacent (lock-touching) proposal pairs with locks on, both principals (CLI and MCP) pooled, n = 300 pairs (150 per principal, drawn by a declared generator of boundary-touching edits on the R6-004 songs). Power (RP-175, power_recheck.py): one-sided exact binomial test of the false-refusal rate against 0.10, n = 300, one-sided alpha 0.05; critical count 21 at the family level (C07-R3, one member) and 16 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries); power at a true rate of 0.05 is 0.95 (family) and 0.67 (round). Secondary conditions with 300 pairs each: locks off, and each principal separately; 300 disjoint pairs for the check; lost-change census.",
  "False-refusal rate for adjacent (lock-touching) proposals in the primary condition (locks on, both principals pooled, n = 300): refused by the lock or scope check although they change no locked note (the expected decision of every planted case is fixed in cases.json before the run).",
  "Check (invariant 0, frozen here): false refusals of proposals disjoint from every lock and every concurrent change; lost accepted changes (census, expected 0); semantic flags per merge; stale-base refusals counted separately as the design property of E60."
  " Red-team case RT-C07-2: a part written against a since-changed harmony commits without refusal in more than half of the planted cases (semantic staleness; expected and conceded, now counted).",
  "One-sided exact binomial test of the adjacent false-refusal rate in the primary condition (locks on, both principals pooled, n = 300) against 0.1 (H1: below 0.1; each pair runs in a fresh workspace, so pairs are independent); the other conditions are secondaries, Holm within the entry, raw p recorded by the runner and adjusted once in R6-090 within family C07-R3; Wilson intervals; disjoint false refusals and lost changes as census checks; pre-named fallback: Wilson upper bound below 0.1.",
  "Fixed n.", "offline",
  "Any lost accepted change or any false refusal of a disjoint proposal (the check), or an adjacent false-refusal upper bound above 0.1.",
  "C07 may report measured refusal cost.",
  "Report rates; claim unchanged.",
  "Lost change found: C07 corrected and a bug filed.",
  weight="contrast", family="C07-R3", moves=["C07-R3"], methods=["exact_binomial", "wilson_ci"],
  fallback="wilson_ci", support_rule="holm_p < 0.05 and adjacent_false_refusal_rate < 0.1")

X(7, "X5b MIDI export roundtrip",
  "Which note, tempo and metre information survives export and re-import, measured by two comparison methods, and does compile-decompile-compile keep every note event of the recorded plans after the lossless decompile fix?",
  ["C08-R2", "C08-R4", "C08-R1"], ["R6-028"],
  "Export SMF and MusicXML and re-import the SMF with MidiGenesis through the studio CLI (no MusicXML reader exists on main; the MusicXML note F1 secondary was dropped before the freeze as a logged deviation, RP-169 U1); methods: exact event diff and onset/pitch F1. Secondary checks (the former E66, X5 rerun): on the evidence build, which includes the lossless decompile fix R6-224, the accepted recorded plans (read through the R6-220 corpus loader with mgl_sha256 checked) and the R6-004 songs go through compile, decompile, compile (`studio reproduce`, R6-009) and through MIDI export with re-import, with the 2 plans that lost 8 notes in X8 listed first. A third-party reader arm is an optional extension (not part of pass; no download in Round 6).",
  "All engine fixtures plus R6-004 songs (census); for the secondary checks, the R6-004 songs plus all accepted recorded plans (census). " + CHECK,
  "Fraction of notes round-tripped exactly (SMF).",
  "Tempo and metre map identity; drop-report agreement with R6-027. Recorded plans (compile, decompile, compile; secondary check, invariant 0): count of items with a lost or added note event or a tempo or metre map difference, per path (decompile path, export path), onsets and pitches compared separately from durations and metre (C08-R2), the two X8 overlap plans by name."
  " Red-team cases: RT-C08-2 the exact event diff and onset/pitch F1 disagree on difference counts by more than 2x on any item (upheld); RT-C19-2 a reference or licence label is lost on some path (CLI, MCP, export) for any item (census, upheld by a single counterexample).",
  CHECK, "Census.", "offline",
  "Any unreported difference (present in the diff but absent from the drop report).",
  "C08 may say differences are enumerable and listed.",
  "n/a (census).",
  "Unreported differences: C08 narrowed.",
  weight="check", methods=[], fallback="descriptive", moves=[], support_rule="unreported_differences == 0")

X(8, "X8 kill-and-recover over real histories",
  "After abrupt process termination during scripted histories, are all accepted revisions recovered intact?",
  ["C09-R1", "C09-R2", "C07-R2"], ["R6-026"],
  "Kill points sampled uniformly in time during commit, autosave, promote, merge; recover and verify hashes. A power-cut arm is an optional extension (not part of pass).",
  "n = 1000 kills, one per independently scripted history run. Power (RP-175, power_recheck.py): one-sided exact binomial test of the loss rate against 0.01, n = 1000, one-sided alpha 0.05; with 0 losses p = 0.99^1000 = 4.3e-5, below the first step at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries) (at least 580 kills are needed for that); power at a true loss rate of 0.001 is 1.00 at the family level (C09-R1, one member) and 0.92 at the round level; support needs zero losses, matching the falsifier.",
  "Accepted-revision loss count.",
  "Recovery time; partial-write detection rate.",
  "One-sided exact binomial test of the loss rate against 0.01 (H1: below 0.01; one kill per independently scripted history run), raw p recorded by the runner and adjusted once in R6-090 within family C09-R1; rule of three when no loss occurs; count of lost revisions with a Wilson 95% interval for the loss rate over the declared population of kill times (uniform in time over the scripted histories); this is a sample of kill points, not a census; pre-named fallback: rule of three.",
  "Fixed n.", "offline",
  "Any accepted revision lost or corrupted.",
  "C09 may cite measured recovery with its interval (process kill, not power loss).",
  "n/a.", "Loss found: C09 corrected; bug filed.",
  weight="contrast", family="C09-R1", moves=["C09-R1"], methods=["exact_binomial", "wilson_ci", "rule_of_three"],
  fallback="rule_of_three", support_rule="holm_p < 0.05 and loss_count == 0")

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
  weight="check", methods=["icc_oneway", "cluster_bootstrap_ci"], fallback="descriptive", moves=[],
  support_rule="composite_icc >= 0.5")

X(10, "Composite exploitation probe",
  "Does optimising the composite raise it while adherence or guard metrics degrade, with and without guards?",
  ["C13-R3"], ["R6-051"],
  "Campaign arms: unguarded vs guarded (R6-012); baseline: random search with equal evaluations.",
  "24 songs x 3 seeds per arm; paired by song; unit = song, n = 24. Power (RP-175, power_recheck.py): one-sided exact Wilcoxon signed-rank test on the per-song share differences, n = 24, one-sided alpha 0.05; at d 0.55 power 0.81 at the family level (C13-R3, one member) and 0.36 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries); MDE d 0.55 (family) and 0.83 (round). Per-song shares move in steps of 1/3, so zero differences are dropped as the exact test prescribes and the number of non-zero differences is reported.",
  "Per-song exploit share minus its random-search share: the share of the 3 seeds in which the unguarded campaign raised the composite while the R6-007 adherence pass rate fell, minus the same share for random search with equal evaluations (unit = song, n = 24), so noise that random search also produces is not counted as exploitation.",
  "Guarded arm minus random search on the same measure; guarded minus unguarded (exact McNemar on per-seed exploit events, paired by song and seed).",
  "One-sided exact Wilcoxon signed-rank test on the per-song differences (unguarded minus random search; H1: above 0), raw p recorded by the runner and adjusted once in R6-090 within family C13-R3; Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, seed 20261203, songs resampled); secondaries Holm within the entry; pre-named fallback: paired sign test.",
  "Fixed n.", "offline",
  "The unguarded exploit share is not above the random-search share (Holm-adjusted p >= 0.05 or the CI includes 0): no exploitation distinguished from search noise.",
  "C13 may cite exploitation as observed and guards as reducing it (if paired test supports).",
  "Guards show no difference: reported.", "Guards increase exploitation: reported and guards revised.",
  weight="contrast", family="C13-R3", moves=["C13-R3"],
  methods=["wilcoxon_signed_rank_exact", "hodges_lehmann", "percentile_bootstrap_ci", "exact_mcnemar", "holm"],
  fallback="sign_test", support_rule="holm_p < 0.05 and hl_shift(unguarded_share - random_share) > 0")

X(11, "X7b selection comparison and missingness audit",
  "Do Pareto, composite, Chebyshev and weight-sweep selection pick candidates with different adherence, and how often are objectives missing?",
  ["C14-R1", "C14-R2", "C14-R4"], ["R6-052"],
  "Same candidate pools ranked by four rankers; objective-conflict diagnostic recorded per pool.",
  "48 pools of 32 candidates (n = 48 pools), all ranked by all four rankers. Weight census (RP-175): the pools are "
  "engine seeds of one plan, so the plan-level R6-007 pass value is the same for every candidate of a pool and a "
  "paired test of top-pick pass would have about 0 discordant pairs (p = 1 by construction); the entry therefore "
  "reports the frozen pools descriptively. " + CENSUS,
  "Adherence pass rate (R6-007) of the top-ranked candidate per ranker (Pareto, composite, Chebyshev, weight sweep), "
  "with the count of pools where the rankers' top picks differ in pass value.",
  "Missingness rate per pool; Kendall tau of objectives per pool; objective-conflict diagnostic per pool; share of "
  "the composite's top 3 that are non-dominated, beside the random-ranking expectation (RT-C13-1, reported as counts).",
  CENSUS + " No hypothesis test and no p: the top-pick pass values per ranker, the discordant-pool counts, "
  "missingness and Kendall tau are reported as counts, proportions and point values.",
  "Census of the frozen pools.", "offline",
  "Not applicable for a census; a missing pool or ranker output is reported as an incomplete census.",
  "C14 may describe how often the four rankers picked candidates with different pass values on these pools, with the "
  "conflict diagnostic; no claim status changes.",
  "Not applicable for a census.", "Rankers' picks contradict the paper's selection text: the text is corrected.",
  weight="census", methods=[], fallback="descriptive", moves=[])

X(13, "Telemetry and stored-attempt mining",
  "From the recorded provider calls: what are the cap-hit (truncation), refusal, malformed-reply and stop-reason rates per provider and call class?",
  ["C12-R1", "C12-R3", "C11-R4", "C11-R3"], ["R6-046"],
  "Observational census of the recorded calls: the MG-286 cells and wire logs (.autonomy/evidence/MG-286/real-claude-20261201T2103Z/ and real-qwen-ctx66048-20261202T0220Z/: stop_reasons, requests, input and output tokens, usd, millis per cell) and the MG-642 stage records and wire logs (.autonomy/evidence/MG-642/real-song/), read only through the R6-220 recorded-plan corpus loader so every entry counts one deduplicated record set; plus the audit export of R6-043 on its mock fixtures for field completeness. No new calls. The repair-turn funnel is E58 part 3 and is not repeated here.",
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
  weight="census", methods=[], fallback="descriptive", moves=[])

X(14, "RQ12 mocked provider fault grid",
  "For each fault type and retry policy, does the product end in the documented state, without silent switch or automatic resend of uncertain requests?",
  ["C12-R3", "C11-R4"], ["R6-033"],
  "7 fault types x 3 policies on the fault-injection decorator over the scripted mock provider (R6-032); deterministic.",
  "21 distinct cells (census); n = 21 distinct cases, not repeats. Each cell is also run 10 times as a separate determinism check (identical outcome required), reported separately and never counted as extra trials. " + CHECK,
  "Fraction of cells ending in the documented terminal state.",
  "Silent switches (expected 0); automatic resends of uncertain requests (expected 0); budget left reserved."
  " Red-team case RT-C12-2: more than 10% of normally ended replies fail the requested-form completion check (upheld).",
  CHECK, "Census.", "offline",
  "Any silent switch, automatic resend of an uncertain request, or undocumented terminal state.",
  "C12 may cite the fault grid as passed.", "n/a.", "Deviation found: C12 corrected; bug filed.",
  weight="check", methods=[], fallback="descriptive", moves=[],
  support_rule="documented_terminal_state_share == 1.0 and silent_switches == 0 and automatic_resends == 0")

X(15, "Canary egress test",
  "During full offline runs, does any canary string leave the process, and do enabled-provider runs send only declared categories?",
  ["C10-R1", "C10-R3", "C10-R4"], ["R6-048"],
  "Offline runs with canaries in briefs and notes; mock-provider runs use the in-process deterministic mock (R6-032), because the studio CLI is Qt- and network-free and cannot reach a loopback server; the mock records the payload categories it receives. The primary checks the absence of any endpoint: no studio CLI process may own any TCP or UDP endpoint at all (loopback included) during an offline or mock run. Egress observation out of process and without administrator rights: the runner polls `Get-NetTCPConnection -OwningProcess <pid>` and `Get-NetUDPEndpoint -OwningProcess <pid>` every 100 ms for every studio CLI process and records every endpoint it sees; the in-process network counters (MG-292) are a secondary check, since they cannot see a connection the product does not know it makes. Polling can miss connections shorter than the interval (stated as a limit). An OS packet capture arm is an optional extension (not part of pass).",
  "24 briefs x full offline flow (census). " + CHECK,
  "Count of endpoints of any kind (TCP or UDP, loopback included) owned by a studio CLI process, observed by out-of-process polling, plus canary occurrences outside the process in offline and mock runs.",
  "In-process network counter census; payload category census on mock runs; transcript content census.",
  CHECK, "Census.", "offline",
  "Any endpoint owned by a studio CLI process, or any canary egress, in an offline or mock run.",
  "C10 may cite measured offline behaviour (out-of-process endpoint polling at 100 ms plus in-process counters; no OS-level capture in the pass).", "n/a.",
  "Egress found: C10 corrected; bug filed.",
  weight="check", methods=[], fallback="descriptive", moves=[], support_rule="endpoints_owned == 0 and canary_egress == 0")

X(17, "Seam baseline",
  "Do the boundary-aware engines improve seam measures that were frozen before the engines were built and that the engines cannot see?",
  ["C02-R3", "C17-R3"], ["R6-055"],
  "Arms: current engines (baseline) vs boundary-aware melody (R6-200) and transition (R6-201) engines; same plans and seeds; runs through the studio CLI. Measures are held out: R6-014 froze the seam metric contract before R6-200/R6-201 started, and the engines may not call the seam metrics or R6-217's cadence checker (governance check).",
  "24 songs x 5 seeds; paired by song; unit = song (seed mean), n = 24. Power (RP-175, power_recheck.py): exact one-sided Wilcoxon signed-rank test, n = 24, one-sided alpha 0.05; at d 0.55 power 0.81 at the family level (C17-R3, one member) and 0.36 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries); MDE d 0.55 (family) and 0.83 (round).",
  "Cadence-at-boundary rate on realised notes by R6-217's realised-notes cadence checker (notes-to-chord labeller in the R6-177 notes_only key, then theory::classifyCadence; authentic or half cadence at section ends), paired difference boundary-aware minus current.",
  "Pitch jump and density step at seams; harmonic continuity; within-section metrics unchanged (non-inferiority, margin 0.05).",
  "Exact Wilcoxon signed-rank (one-sided, boundary-aware above current) on paired song means, raw p recorded by the runner and adjusted once in R6-090 within family C17-R3; Hodges-Lehmann shift with percentile bootstrap CI; TOST non-inferiority (margin 0.05) for within-section metrics; Holm for secondaries; pre-named fallback: paired sign test. Both arms run on the R6-230 evidence build (R6-200 and R6-201 merged before the freeze; modes switched by studio flags).",
  "Fixed n.", "offline",
  "No improvement on the held-out cadence measure (p >= 0.05).",
  "C02/C17 may cite a seam improvement on a held-out diagnostic.", "Seams described as unmeasured benefit.",
  "Worse seams: reported; modes stay off.",
  weight="contrast", family="C17-R3", moves=["C17-R3"],
  methods=["wilcoxon_signed_rank_exact", "hodges_lehmann", "percentile_bootstrap_ci", "tost", "holm"], fallback="sign_test",
  support_rule="holm_p < 0.05 and hl_shift(boundary-aware - current) > 0")
