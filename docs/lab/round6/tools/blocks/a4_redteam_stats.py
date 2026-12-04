"""Round 6 block A4: statistical honesty (R6-121..R6-128, E39).

Statistical honesty: a priori power and minimum detectable effect, equivalence tests (TOST) so nulls can be stated as
"equivalent within a margin", one multiplicity registry with claim-level families declared before any run (lead
decision D5: every confirmatory entry names `family: Cxx`, Holm across all confirmatory primaries of the same claim),
effect sizes with (cluster) bootstrap intervals, an automatic preregistration-deviation report, and a statistics library
validation (unit tests against reference values plus one cluster-bootstrap coverage simulation; the runner refuses a
method that is not validated). E39 is narrowed to a specification curve over the headline primaries only.
Rework 2026-12-03 (lead decision D4): the executable red-team battery (former R6-129..R6-134, E37) and the joint-
entailment analysis (former R6-135, E38) are cut. Each red-team `own` case becomes a registered secondary of the entry
that owns its data (one registered analysis per question, no second analysis of the same data under a new name); the
counterargument-to-entry map is kept in the claim table of R6-090. Former E40 (calibration by simulation of textbook
methods as a gate on every confirmatory entry) becomes the build feature R6-127 with no experiment entry.

Research basis (each DOI verified through the Crossref API on 2026-12-03):
  Lakens 2017, Soc Psychol Personal Sci, doi:10.1177/1948550617697177 (equivalence tests, TOST)
  Lakens, Scheel and Isager 2018, AMPPS, doi:10.1177/2515245918770963 (equivalence testing tutorial, SESOI)
  Steegen, Tuerlinckx, Gelman and Vanpaemel 2016, Perspect Psychol Sci, doi:10.1177/1745691616658637 (multiverse)
  Simonsohn, Simmons and Nelson 2020, Nat Hum Behav, doi:10.1038/s41562-020-0912-z (specification curve)
  Nosek et al. 2018, PNAS, doi:10.1073/pnas.1708274114 (preregistration; deviations reported transparently)
  Benjamini and Hochberg 1995, JRSS B, doi:10.1111/j.2517-6161.1995.tb02031.x (false discovery rate)
  Simmons, Nelson and Simonsohn 2011, Psychol Sci, doi:10.1177/0956797611417632 (undisclosed analytic flexibility)
  Silberzahn et al. 2018, AMPPS, doi:10.1177/2515245917747646 (many analysts, one data set)
  Faul et al. 2007, Behav Res Methods, doi:10.3758/BF03193146 (a priori and sensitivity power analysis)
  Gelman and Carlin 2014, Perspect Psychol Sci, doi:10.1177/1745691614551642 (type S and type M errors)
  Efron 1979, Ann Stat, doi:10.1214/aos/1176344552 (bootstrap)
  Efron 1987, JASA, doi:10.1080/01621459.1987.10478410 (BCa intervals)
  DiCiccio and Efron 1996, Stat Sci, doi:10.1214/ss/1032280214 (bootstrap confidence intervals)
  Newcombe 1998, Stat Med, doi:10.1002/(SICI)1097-0258(19980430)17:8<873::AID-SIM779>3.0.CO;2-I (difference of
    independent proportions)
  Newcombe 1998, Stat Med, doi:10.1002/(SICI)1097-0258(19981130)17:22<2635::AID-SIM954>3.0.CO;2-C (paired proportions)
  Obels et al. 2020, AMPPS, doi:10.1177/2515245920918872 (computational reproducibility of registered reports)
"""
from r6_features import F, PH, THEMES, R, FIX
from r6_themes import th, OFF
from r6_experiments import X, VALIDATED_METHODS

VM_LIST = ", ".join("`%s`" % m for m in VALIDATED_METHODS)

PH.update({"V": "Round 6 statistical honesty"})
THEMES.update({"T23": "Statistical honesty tooling"})

LAK17 = "Lakens 2017, doi:10.1177/1948550617697177"
LAK18 = "Lakens et al. 2018, doi:10.1177/2515245918770963"
STE = "Steegen et al. 2016, doi:10.1177/1745691616658637"
SCA = "Simonsohn et al. 2020, doi:10.1038/s41562-020-0912-z"
NOS = "Nosek et al. 2018, doi:10.1073/pnas.1708274114"
BH = "Benjamini and Hochberg 1995, doi:10.1111/j.2517-6161.1995.tb02031.x"
SIMM = "Simmons et al. 2011, doi:10.1177/0956797611417632"
SILB = "Silberzahn et al. 2018, doi:10.1177/2515245917747646"
FAUL = "Faul et al. 2007, doi:10.3758/BF03193146"
GC = "Gelman and Carlin 2014, doi:10.1177/1745691614551642"
EF79 = "Efron 1979, doi:10.1214/aos/1176344552"
EF87 = "Efron 1987, doi:10.1080/01621459.1987.10478410"
DCE = "DiCiccio and Efron 1996, doi:10.1214/ss/1032280214"
NEWI = "Newcombe 1998, doi:10.1002/(SICI)1097-0258(19980430)17:8<873::AID-SIM779>3.0.CO;2-I"
NEWP = "Newcombe 1998, doi:10.1002/(SICI)1097-0258(19981130)17:22<2635::AID-SIM954>3.0.CO;2-C"
OBE = "Obels et al. 2020, doi:10.1177/2515245920918872"

PYONLY = ("Python 3 standard library only, run with `python -I` (no numpy, no third-party package); no C++ or CMake "
          "change except ctest registration lines; mg_core (src/core, midi, theory, generators, analysis, evolution, "
          "export) is untouched and stays Qt-free; scripts reach the product only through the shipped studio CLI "
          "and the R6-002 runner, never by linking or importing product code; at most 4 helper processes at once; "
          "statistics come only from the one package scripts/r6/stats/ created by R6-002 (no second Holm, BH, Wilcoxon "
          "or bootstrap), imported after an explicit sys.path insert because `python -I` leaves the script directory "
          "off sys.path.")
STATS_ONLY = ("Pure functions over JSON tables; no CLI call, no file outside the feature's own paths is written; "
              "random draws use `random.Random(20261203)` passed explicitly, never the global generator.")
# ---------------------------------------------------------------- themes
th("T23", "C20-R3, C13-R4, C13-R2, C14-R1, C14-R4 (and the statistics of every Round 6 result)",
   "Every Round 6 result is sized a priori with its minimum detectable effect, states a null as 'equivalent within a "
   "declared margin' or 'inconclusive', is corrected within claim-reason multiplicity families declared before any run "
   "(Holm across all confirmatory primaries serving the same claim reason, computed once in R6-090), carries an effect size with a (cluster) bootstrap "
   "interval where units are sampled and plain counts where a frozen set is censused, has an automatically generated "
   "deviation report, and uses only statistical methods the library validation (R6-127) passed; the final confirmatory primaries "
   "carry a specification curve (E39).",
   "A method used by a confirmatory entry that R6-127 did not validate; a validated method whose reference test fails; "
   "cluster-bootstrap coverage below 0.93 at the cluster counts Round 6 uses; a planted deviation class missed; or an "
   "inferential primary without a claim-reason family. (E39's fragile labels are descriptive and qualify results; "
   "they are not a falsifier of the tooling.)",
   "Round 5 practice (paper exp/stats.py: Wilson, exact Wilcoxon and McNemar, Holm, Spearman, percentile bootstrap; "
   "no Newcombe interval, no clustered interval, no equivalence test, no claim-level families) as the comparison point; "
   "the adversarial review's ten undisclosed deviations D1-D10 as planted classes; reference values from published "
   "worked examples and one simulation with known truth for the cluster bootstrap.",
   OFF,
   "The Round 5 review found the promised Newcombe intervals never computed (D3), Wilson intervals over 80 cases that "
   "cluster in 8 workspaces (clustered lower bound 0.68, not 0.95; D4), analysis values from unlogged runs (D7) and "
   "nulls at n = 24 with no stated detectable effect; Holm ran only within entries, so about one or two false supports "
   "were expected across the round. Basis: " + LAK17 + "; " + FAUL + "; " + EF87 + "; " + STE + "; " + SCA + "; " +
   NOS + ". Shared, tested tooling makes every theme's statistics honest once instead of per script.",
   "Support: the method section states power, margins, claim families and validated methods per result, and the "
   "final confirmatory primaries carry a robustness label. Null: not applicable (tooling). Contrary: a method that fails "
   "validation is never used; the entry names its pre-declared fallback method; fragile primaries are reported as "
   "fragile next to their result.")

# ---------------------------------------------------------------- V statistical honesty (build)
F(121, "Power and MDE calculator in the one stats package", "V", [R + "002"], "T23", "build",
  "offline", ["C20-R3", "C13-R4"], [],
  ["scripts/r6/stats/power.py", "scripts/r6/stats/size_entry.py", "scripts/r6/stats/tests/test_power.py"],
  "Add power.py to the one statistics package scripts/r6/stats/ that R6-002 creates (review finding 5: a package, no "
  "scripts/r6/stats.py module beside it, and no second Holm, BH, Wilcoxon or bootstrap anywhere in Round 6; the "
  "R6-002 package mirrors include/midigenesis/analysis/paired_stats.h: Wilcoxon signed-rank with zero differences dropped, "
  "mid-ranks for ties and exact p up to the same limit, Holm with not-run members at p = 1, matched-pairs "
  "rank-biserial, percentile bootstrap with quantile7 (the paired_stats quantile7 definition, R type 7)): power and "
  "MDE for the Round 6 designs (paired Wilcoxon signed-rank and sign test by seeded simulation under a location shift, "
  "exact McNemar by enumeration over discordant counts, Wilson and Newcombe interval precision, TOST power for a "
  "declared margin, Spearman interval half-width, and the cluster design effect 1+(m-1)ICC); `python -I "
  "scripts/r6/stats/size_entry.py E-NN` prints the n needed for power 0.8 at the entry's family-adjusted alpha and "
  "declared effect of interest, and the MDE at the frozen n; the runner writes the MDE and, for every significant "
  "result, the type S and type M error estimates at the achieved n into result.json. Parity with paired_stats.h is "
  "R6-002's check (governance.r6_stats_parity); power simulations call the package's Wilcoxon and sign tests, so "
  "they inherit that parity and no second parity harness is added; the package's zero rule (zero differences "
  "dropped for the test, counted beside the effect) and quantile7 bootstrap convention apply throughout",
  ["governance.r6_stats_power"],
  "Power values match reference values within 0.01 (exact cases: values produced by a separate closed-form "
  "enumeration script or taken from published worked examples, never typed in by hand, as R6-002 requires) or the "
  "simulation's Monte "
  "Carlo error (simulated cases); power.py calls the package's statistical tests and defines none of its own; an entry "
  "whose frozen n gives power below 0.8 is refused at freeze unless it is "
  "labelled `precision-only` with a target interval half-width",
  ["scripts/r6/stats/tests/power_reference.json", ".autonomy/evidence/<MG>/power-selftest.json"],
  "Behaviour: every Round 6 entry states before the run what effect it could detect and every result states its MDE "
  "and type S/M risk (C20-R3: negatives delimit only what the test could detect), from one statistics implementation "
  "checked against the shipped C++ one. Basis: " + FAUL + "; " + GC + ".",
  "A computed power differs from its reference beyond tolerance, power.py re-implements a package test, or an "
  "underpowered entry freezes without the precision-only label.",
  "Reference tables for the tests (exact McNemar and Wilson cases from a closed-form enumeration script committed "
  "beside them, plus published worked examples; seeded simulations).",
  [("Simulation size?", "10,000 replications with seed 20261203 for simulated power; Monte Carlo SE printed beside "
    "every simulated value."),
   ("Effect metric for Wilcoxon power?", "Standardised paired shift (mean difference / SD of differences) and, "
    "equivalently, the probability of a positive difference; both printed."),
   ("Clustered units?", "Design effect from the entry's declared ICC (default 0.3 when none is declared, a "
    "conservative value) applied to the number of units; the entry records which ICC was used."),
   ("Imports under `python -I`?", "`-I` leaves the script directory off sys.path, so every Round 6 script inserts "
    "scripts/r6/ explicitly (`sys.path.insert(0, <its own scripts/r6 directory>)`) before `from stats import ...`, as "
    "existing repository scripts do; the governance test runs each entry point with `python -I` to prove it."),
   ("Who calls size_entry?", "The feature agent of each experiment, before freeze; the runner refuses a frozen entry "
    "without an `mde` field.")],
  PYONLY + " " + STATS_ONLY)

F(122, "Equivalence testing (TOST) and null-result wording guard", "V", [R + "121"], "T23", "build", "offline",
  ["C20-R3", "C13-R4"], [],
  ["scripts/r6/stats/tost.py", "scripts/r6/stats/wording.py", "scripts/r6/stats/tests/test_tost.py",
   "scripts/r6/stats/tests/test_wording.py"],
  "Two one-sided tests against a smallest effect size of interest declared in the frozen entry: paired location "
  "(Wilcoxon-based TOST and Hodges-Lehmann 90% interval inclusion), paired proportions (Newcombe paired score interval), "
  "independent proportions (Newcombe hybrid score interval), and correlations (Fisher z); every result gets one of "
  "`difference`, `equivalent within +/-margin`, `difference but within margin`, `inconclusive`. A wording guard scans "
  "result.md files: `no effect`, `no difference`, `did not change`, `same as` are allowed only next to an "
  "`equivalent` outcome, `significant` only with a family-adjusted p from the multiplicity registry, and every null names "
  "its margin and MDE",
  ["governance.r6_stats_tost", "governance.r6_null_wording"],
  "TOST p-values and intervals match hand-computed values; a planted result.md that says 'no effect' with an "
  "inconclusive outcome fails the guard, the corrected wording passes; an entry with a null branch but no margin is "
  "refused at freeze",
  ["scripts/r6/stats/tests/tost_reference.json", "scripts/r6/stats/tests/wording_cases/"],
  "Behaviour: a Round 6 null can be stated as equivalence within a declared margin only when the data show it, and "
  "never as 'no effect' otherwise (C20-R3). Basis: " + LAK17 + "; " + LAK18 + "; " + NEWP + "; " + NEWI + ".",
  "A planted 'no effect' sentence over an inconclusive result passes the guard, or a TOST value differs from its "
  "reference.",
  "Synthetic paired and unpaired tables with known equivalence status; planted result.md files.",
  [("Who sets the margin?", "The experiment's frozen entry; defaults when an entry gives none: 0.10 for proportions, "
    "0.3 SD of the between-unit SD for continuous metrics, 0.1 for correlations; the default used is recorded."),
   ("Alpha for TOST?", "0.05 per one-sided test (90% interval), family-adjusted when the entry places the equivalence "
    "test in a Holm family."),
   ("Scope of the wording guard?", "docs/lab/engineering/rounds/round6/results/*/result.md and the generated table rows; the paper itself is "
    "read-only and is checked by the research lead."),
   ("Language?", "English patterns in a JSON list beside the script, extendable without code change.")],
  PYONLY + " " + STATS_ONLY)

F(123, "Multiplicity registry with claim-reason families declared before any run", "V", [R + "121"], "T23", "build",
  "offline", ["C20-R3", "C14-R1"], [],
  ["scripts/r6/stats/fdr.py", "scripts/r6/stats/registry/build_registry.py", "scripts/r6/stats/registry/multiplicity.json",
   "scripts/r6/stats/tests/test_multiplicity.py"],
  "Build one registry of every hypothesis test of every Round 6 entry from the frozen experiments-r6.md (lead decision "
  "D5, review 3 F4): the registry reads the machine-readable entry fields `methods`, `fallback`, `family`, `moves` "
  "and `support_rule`; each inferential contrast entry names `family: Cxx-Rn`, the one claim reason its primary "
  "serves, which is also one of its `moves`; every confirmatory primary carries exactly one directional p-value; the "
  "registry forms one confirmatory family per claim reason holding every primary of every entry that names that "
  "reason; entries record raw p only, and Holm step-down across each whole family is computed once, in R6-090, over "
  "the family's final primaries (no outcome is recorded from a partial family, so no recorded outcome can flip); a "
  "contrast entry without a family and every census, check, by_construction or reanalysis entry has no p in any family "
  "and moves no reason; secondaries form one exploratory family per entry (Benjamini-Hochberg at q 0.05, labelled "
  "exploratory, never used to back a reason; E43's per-metric verdicts sit there); adjustments call the "
  "package's Holm (R6-002, mirroring paired_stats.h holm) and the package's one Benjamini-Hochberg function, which "
  "this feature adds as scripts/r6/stats/fdr.py (paired_stats.h has no BH); nothing else implements either; the "
  "registry is frozen with its sha256 beside the entry hashes and checked by the runner; R6-090 computes the "
  "adjusted p-values once, after every family member has reported on the frozen evidence build, and a member that "
  "did not run counts as p = 1 and is listed; any p-value in a result file without a registry key is refused; adding or moving a test after freeze requires a "
  "deviation entry",
  ["governance.r6_multiplicity_registry", "governance.r6_multiplicity_unregistered_refused",
   "governance.r6_multiplicity_claim_families"],
  "Every confirmatory primary appears in exactly one claim-reason family named by its entry's `family` field, which is "
  "one of its `moves`; an inferential entry without a family, a family that is not a Cxx-Rn reason id, a family on an "
  "entry without an inferential p, and a primary with more than one p are refused at freeze; Holm and BH adjustments "
  "match reference values; a planted unregistered p-value and a planted post-freeze family edit are refused; a planted "
  "reason family with two entries is adjusted across both, not per entry; an entry result file that writes an "
  "adjusted p or an outcome derived from one is refused (only R6-090 writes them)",
  ["scripts/r6/stats/registry/multiplicity.json", ".autonomy/evidence/<MG>/registry-hash.txt"],
  "Behaviour: the multiplicity families of the whole round are declared per claim reason before any data and cannot "
  "change silently, so the number of false supports per reason is controlled (C20-R3; C14-R1's per-pair conflict tests sit in "
  "one family). Basis: " + BH + "; " + SIMM + ".",
  "A result reports an adjusted p from a family not in the frozen registry, a confirmatory primary is adjusted only "
  "within its entry, an entry writes its own adjusted p, or the registry changes after freeze without a deviation "
  "entry.",
  "The frozen experiments-r6.md entries; planted result files.",
  [("Entries added by later blocks?", "The registry is rebuilt and refrozen only before the first registered run; after "
    "that, a new confirmatory entry joins its claim family with a logged deviation and the family is re-adjusted."),
   ("Why Holm per claim reason?", "A reason is marked supported in the claim table only through an inferential "
    "contrast whose family is that reason; per-reason family-wise control keeps the chance of a false support per "
    "reason at 0.05 (review 3 F4), which per-entry Holm did not, and families per reason keep one entry from spending "
    "another reason's alpha."),
   ("When are adjusted p computed?", "Once, in R6-090, over each family's final primaries; entries record raw p only, "
    "so no outcome recorded earlier changes later."),
   ("Census entries?", "Descriptive censuses (`census`), threshold checks (`check`), by_construction checks and "
    "re-analyses of already analysed units (`reanalysis`) carry no p in any family and move no reason; they are "
    "registered with their weight."),
   ("Red-team cases?", "None as a separate family: each former red-team `own` case is a registered secondary of the "
    "entry that owns its data and sits in that entry's exploratory family."),
   ("Format?", "JSON: entry id, test id, family id (Cxx-Rn for confirmatory, Enn-secondary for exploratory), method "
    "(an R6-127 id), fallback, alpha or q, role (primary, secondary), weight (contrast, census, check, by_construction, "
    "reanalysis), moves and support_rule.")],
  PYONLY + " " + STATS_ONLY)

F(124, "Effect sizes with cluster bootstrap, BCa and Newcombe intervals", "V", [R + "121"], "T23", "build", "offline",
  ["C13-R4", "C14-R1", "C20-R3"], [],
  ["scripts/r6/stats/effects.py", "scripts/r6/stats/tests/test_effects.py"],
  "Effect sizes every result row carries: Hodges-Lehmann shift, matched-pairs rank-biserial with the count of zero "
  "differences beside it, paired and unpaired risk differences with Newcombe intervals, conditional odds ratio for "
  "McNemar with an exact interval, Spearman and Kendall tau-b with bootstrap intervals, and seed-vs-brief variance "
  "components (ICC(1)) for seed-variance claims; intervals by cluster bootstrap that resamples the declared cluster "
  "(brief, song, workspace, album) and then its units, built on the package's one resampling routine (R6-002; quantile7 "
  "convention and the paired_stats zero rule: zero differences dropped for the test, counted beside the effect), "
  "percentile intervals (`percentile_bootstrap_ci`, `cluster_bootstrap_ci`; BCa is implemented for sensitivity only "
  "and, like the Newcombe intervals, is not a VALIDATED_METHODS id, so no entry reports it as its result); 10,000 resamples, seed 20261203; every row "
  "states n units, n clusters, zeros and method",
  ["governance.r6_stats_effects"],
  "Values match hand-computed tables; a clustered planted table (8 clusters x 10 identical cases) gives the wider "
  "clustered interval, not the case-level one; the zero count appears next to every rank-biserial value",
  ["scripts/r6/stats/tests/effects_reference.json"],
  "Behaviour: every Round 6 result states an effect size with an interval at the declared unit, so no result is "
  "reported as a bare p-value and no clustered design gets a case-level interval (C13-R4, C14-R1). Basis: " + EF79 +
  "; " + EF87 + "; " + DCE + "; " + NEWI + "; " + NEWP + ".",
  "A clustered table receives a case-level interval, or a rank-biserial value is printed without its zero count.",
  "Synthetic tables written for the tests, including the Round 5 D4 shape (80 cases in 8 workspaces).",
  [("Overlap with R6-146?", "None in code: R6-146 owns AUC, Cliff's delta and MTMM; this feature owns paired and "
    "clustered effects; both import resampling and Holm from the one package (R6-002) and R6-146 depends on this "
    "feature, so it never builds against an older module."),
   ("Why BCa?", "Better coverage for skewed statistics at n about 24; BCa and the Newcombe intervals are not in the "
    "VALIDATED_METHODS list (review 3 F4), so the package may contain them but no Round 6 entry uses them and the "
    "runner refuses them; entries use `percentile_bootstrap_ci` or `cluster_bootstrap_ci`."),
   ("Kendall or Spearman for objective conflict?", "Both, Kendall tau-b primary (ties are common in metric values)."),
   ("Zero differences?", "Wilcoxon convention (dropped) for the test, Pratt variant reported as a sensitivity "
    "specification (R6-125).")],
  PYONLY + " " + STATS_ONLY)

F(125, "Multiverse and specification-curve engine", "V", [R + "124", R + "123"], "T23", "build", "offline",
  ["C20-R3", "C14-R4", "C13-R2"], [],
  ["scripts/r6/stats/multiverse.py", "scripts/r6/stats/tests/test_multiverse.py"],
  "An entry (or the sensitivity entry E39) declares analysis-choice dimensions with their options and marks the "
  "preregistered option; the engine enumerates the full factorial (above 512 specifications a seeded stratified "
  "sample of 512), re-runs only the analysis over the stored raw data of the run (never new CLI runs), and writes a "
  "specification curve (JSON table plus an SVG drawn with the standard library): effect and interval per "
  "specification, share agreeing in sign with the frozen primary and share significant; each primary is labelled "
  "`robust` (at least 90% same sign), `fragile` (under 50% same sign) or `mixed`; no joint test is computed (a "
  "descriptive sensitivity analysis adds no p-value to any claim family); the frozen primary stays the reported "
  "result",
  ["governance.r6_multiverse"],
  "A planted robust table is labelled robust, a planted fragile one (effect present under one unknown-value policy "
  "only) fragile; the engine never changes the primary result or writes outside the entry's results folder",
  ["scripts/r6/stats/tests/multiverse_reference.json"],
  "Behaviour: every final confirmatory Round 6 primary can be shown with how much it depends on analysis choices, including the "
  "unknown-value policy (C14-R4) and the reference used (C13-R2). Basis: " + STE + "; " + SCA + "; " + SILB + ".",
  "A planted fragile result is labelled robust, or the engine alters the frozen primary.",
  "Synthetic raw tables with known robustness.",
  [("Allowed dimensions?", "Unit aggregation (seed mean, seed median), zero handling (drop, Pratt), exclusions (as "
    "registered, technical failures counted as failures), unknown-value policy (exclude, pessimistic, incomparable), "
    "test (Wilcoxon, sign test, permutation of the mean), interval (BCa, percentile); an entry may declare fewer."),
   ("Is a multiverse a second primary?", "No: it is a sensitivity analysis; the paper reports the frozen primary and "
    "its robustness label."),
   ("Plot?", "SVG written by the script (no plotting library); the JSON table is the source of truth.")],
  PYONLY + " " + STATS_ONLY)

F(126, "Automatic preregistration-deviation report", "V", [R + "002"], "T23", "build", "offline",
  ["C20-R3", "C20-R4"], [],
  ["scripts/r6/stats/deviation.py", "scripts/r6/stats/tests/test_deviation.py",
   "scripts/r6/stats/tests/planted_deviations/"],
  "Compare each frozen entry with what the run did, from the run manifest, attempts.jsonl, the runner's log of "
  "statistics calls and result.json: planned vs achieved n per arm; arms declared vs run; primary and secondary "
  "metrics declared vs computed; analysis functions declared vs called; exclusions outside the declared rules; "
  "stopping rule; seeds; fixture and binary hashes changed mid-run; CLI invocations that bypassed the runner's logged "
  "wrapper; analysis scripts committed after the first attempt (`git log` read-only); promised effect sizes or "
  "intervals missing; unit of analysis vs interval unit; set vs effective parameter values. Each finding is classed "
  "none / minor / major and written to the entry's deviations.md (generated section, hand notes kept) plus a round "
  "summary; the internal nature of the registry (repository hash and time, no third-party registry) is stated",
  ["governance.r6_deviation_report", "governance.r6_deviation_planted"],
  "Each of ten planted classes modelled on the Round 5 review (D1 comparison not run, D2 truncated diagnostics, D3 "
  "promised interval missing, D4 clustered unit with case-level interval, D5 fault-class construct shift, D6 harness "
  "committed after the run, D7 unlogged analysis run, D8 impossible predicted direction, D9 set value differs from "
  "effective value, D10 internal-only registration) is reported with the right class; a clean synthetic run reports "
  "none",
  ["scripts/r6/stats/tests/planted_deviations/", ".autonomy/evidence/<MG>/deviation-selftest.json"],
  "Behaviour: no Round 6 deviation from a frozen entry can stay undisclosed, unlike D1-D10 in Round 5 (C20-R3, "
  "C20-R4). Basis: " + NOS + "; " + OBE + ".",
  "A planted deviation class is missed, or a clean run reports a deviation.",
  "Synthetic manifests and attempt logs for the ten classes plus a clean run.",
  [("D5 and D8 are semantic; how are they automated?", "Entries declare fault classes and predicted directions as "
    "fields; the report flags a class whose generated cases fail its declared predicate, and a predicted direction "
    "on a metric whose declared invariance makes it impossible."),
   ("Who writes the deviations.md prose?", "The tool writes the generated section; an agent may add explanations "
    "below it, never delete generated findings."),
   ("Does a major deviation fail the experiment?", "No: it is reported with the result; the experiment still "
    "completes, and the evidence bridge shows the deviation beside the number.")],
  PYONLY)

# ---------------------------------------------------------------- V validation (build) and E39
F(127, "Statistics library validation", "V",
  [R + "002", R + "121", R + "122", R + "123", R + "124", R + "125", R + "126"], "T23", "build", "offline",
  ["C20-R3", "C13-R4"], [],
  ["scripts/r6/stats/validate/", "scripts/r6/stats/validated_methods.json", "scripts/r6/stats/tests/test_reference_values.py",
   "scripts/r6/stats/tests/sim_cluster_bootstrap.py"],
  "Validate the one statistics package (scripts/r6/stats/) before any confirmatory analysis uses it, as a build feature "
  "with no experiment entry (lead decision D4: the former calibration entry is reshaped; simulating the coverage of "
  "textbook methods adds no evidence). The method list is exactly the VALIDATED_METHODS ids of the Round 6 tables, "
  "which every entry's machine-readable `methods` and `fallback` fields draw from (review 3 F4): " + VM_LIST + ". "
  "(1) Unit tests against reference values for each of these ids (one reference test file per id), plus the R6-121 "
  "power calculator and the R6-125 specification-curve labels; functions the package also contains that are not in "
  "this list (BCa, Newcombe intervals, Fisher-z TOST, the participation ratio) are not validated, and the runner "
  "refuses them as an entry method; "
  "reference values come from published worked examples or from a separate closed-form enumeration script committed "
  "beside them, never typed in by hand. (2) One simulation, the only open question of Round 5 (D4: Wilson over 80 cases "
  "in 8 clusters): coverage of the cluster bootstrap (R6-124) for a proportion and a paired location shift with k = 8, "
  "12, 16 and 24 clusters, ICC 0.1 and 0.3, 1,000 replications x 999 resamples, seed 20261203, at most 4 worker "
  "processes. (3) The result is scripts/r6/stats/validated_methods.json, written by this feature: exactly one row per "
  "VALIDATED_METHODS id (no other id), with its reference-test status and, for the cluster bootstrap, the smallest "
  "cluster count at which coverage is at least 0.93. The R6-002 runner reads this file and refuses any analysis whose "
  "entry `methods` or `fallback` names an id that is absent from the file or not passed (`not_run: "
  "method_not_validated`, method named), any statistics call outside the listed ids, and a cluster bootstrap below its "
  "validated cluster count; every entry names its pre-declared fallback id (or `descriptive`), used only if its first "
  "choice fails validation, so no method is chosen after data are seen. The R6-002 runner's former calibration-file "
  "reference is replaced by this file (edge kept: R6-127 precedes the experiment features that list methods)",
  ["governance.r6_stats_reference_values", "governance.r6_stats_cluster_bootstrap_sim",
   "governance.r6_runner_refuses_unvalidated_method"],
  "Every VALIDATED_METHODS id passes its reference test within tolerance (closed-form values within 1e-6, simulated "
  "power within 0.01); the ids in validated_methods.json equal the VALIDATED_METHODS list exactly (a test compares "
  "the two sets); the cluster-bootstrap simulation reports coverage with Monte Carlo SE per (k, ICC) cell and writes "
  "the smallest validated k; validated_methods.json is generated, never hand-edited; a planted entry using an "
  "unlisted method id is refused as `not_run: method_not_validated`, and a planted miscalibrated method "
  "(case-level Wilson on the D4 shape) is flagged; tests named here pass",
  ["scripts/r6/stats/validated_methods.json", ".autonomy/evidence/<MG>/stats-validation.json",
   ".autonomy/evidence/<MG>/cluster-bootstrap-coverage.json"],
  "Behaviour: no Round 6 number is computed by a statistics function whose output was not checked against a reference, "
  "and clustered intervals are used only at cluster counts where they keep their coverage (C20-R3, C13-R4). Basis: " +
  EF87 + "; " + DCE + "; " + NEWI + "; " + NEWP + "; " + FAUL + ".",
  "A method fails its reference test and is still used, the runner accepts an unvalidated method, or the cluster "
  "bootstrap is used below its validated cluster count.",
  "Published worked examples and closed-form enumeration tables for the reference tests; simulated clustered data "
  "with known truth (seed 20261203) for the one coverage simulation; planted entries for the refusal test.",
  [("Is this an experiment?", "No: it validates tooling; no preregistered entry, no outcome word; it is a build "
    "feature whose tests fail the gate."),
   ("Runtime?", "Reference tests run in seconds; the cluster-bootstrap simulation is about 16 cells x 1,000 "
    "replications x 999 resamples, a few core-hours at 4 workers, run once and cached by input hash."),
   ("What if a method fails?", "It is not listed as validated; entries using it switch to their pre-declared "
    "fallback, recorded as a deviation; no method is chosen after the data are seen."),
   ("C++ paired_stats.h in scope?", "Only through R6-002's parity check (governance.r6_stats_parity); this feature "
    "validates the Python package the runner uses.")],
  PYONLY + " " + STATS_ONLY)

F(128, "E39 specification curve over the final confirmatory primaries", "V",
  [R + "002", R + "061", R + "123", R + "125", R + "127"], "T23", "experiment", "offline",
  ["C20-R3", "C14-R4", "C13-R4", "C13-R2"], ["E39"], ["tests/r6/e39/", "docs/lab/engineering/rounds/round6/results/E-39/"],
  "Run E39 after the R6-230 evidence build and after every experiment feature whose entry has a claim family has "
  "recorded its registered run: descriptive specification curves for the final confirmatory primaries, that is every "
  "primary in a claim-reason family of the frozen R6-123 registry, over the analysis choices frozen in E39, from "
  "stored raw data only; reanalysis, census, check and by_construction entries are not included; weight census "
  "(descriptive), no family, no p-value, moves no claim reason",
  ["research.r6_e39"], "Registered analysis ran; result recorded (including null or contrary) with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-39/result.md", "docs/lab/engineering/rounds/round6/results/E-39/curves/", "docs/lab/engineering/rounds/round6/results/E-39/manifest.json"],
  "See E39. Basis: " + STE + "; " + SCA + "; " + SILB + ".", "See E39 null rule.",
  "Stored raw data of every final confirmatory primary under docs/lab/engineering/rounds/round6/results/ (hash-checked against their "
  "manifests, each produced on the R6-230 evidence build).",
  [("New runs?", "None: only re-analysis of stored raw data; a missing raw file makes that primary `not_run` in E39."),
   ("Which primaries?", "Exactly the primaries listed in the frozen R6-123 registry's claim-reason families (the final "
    "family table); the list is read from the registry, never chosen after results are seen."),
   ("Why only the confirmatory primaries?", "A multiverse over censuses is meaningless and over every entry multiplies "
    "analyses; the specification curve is kept for the inferential primaries the paper leads with (D4)."),
   ("Does a fragile label change the entry's outcome?", "No: the frozen outcome and R6-090's Holm adjustment stand; the "
    "label is reported beside them and never adds a p-value to any family.")],
  "Architecture: the R6-002 runner reads the frozen entry E39 (hash-checked) and drives only "
  "scripts/r6/stats/multiverse.py over stored raw data of the final confirmatory primaries listed in the R6-123 "
  "registry (hash-checked against their manifests); no product binary is run; the experiment adds only `python -I` "
  "scripts and frozen inputs under tests/r6/e39/ and writes results to docs/lab/engineering/rounds/round6/results/E-39/ with manifest, "
  "attempts and deviations. Qt-free boundary: no product source, CMake or link change; the scripts insert scripts/r6/ "
  "into sys.path explicitly and import the one stats package. Tests: research.r6_e39 first runs the runner self-check "
  "and a dry run on planted robust and fragile tables (labels must come out robust and fragile), then the registered "
  "run.")

# ---------------------------------------------------------------- preregistration entries
SIMSEEDS = ("Seed 20261203 for every simulation stream (one `random.Random` per cell, seeded from the cell id); "
            "scripts pinned by sha256 in the manifest; the multiplicity registry hash (R6-123) recorded; no CLI run, no "
            "provider, no network.")

X(39, "Specification curve over the final confirmatory primaries",
  "How much do the final confirmatory primaries of Round 6 depend on defensible analysis choices that were not the "
  "preregistered ones? Descriptive.",
  ["C20-R3", "C14-R4", "C13-R4", "C13-R2"], [R + "128"],
  "Specification curves over the frozen choice dimensions: unit aggregation (seed mean, seed median, first seed only), "
  "zero handling (drop, Pratt), exclusions (as registered; technical failures counted as failures, which for recorded "
  "LLM data is the intention-to-treat vs per-protocol split), unknown-value policy (exclude, pessimistic, "
  "incomparable), test (Wilcoxon, sign test, permutation of the mean), interval (percentile, cluster percentile); a dimension that "
  "does not apply to a primary is skipped and listed. Primaries: every primary in a claim-reason family of the frozen "
  "R6-123 registry (the final family table), each produced on the R6-230 evidence build; reanalysis, census, check and "
  "by_construction entries are excluded. Runs after the evidence build and after every listed primary has recorded "
  "its registered run. Baseline: the frozen primary specification. Positive controls: a planted robust and a planted "
  "fragile table.",
  "Every specification of the full factorial (at most 3 x 2 x 2 x 3 x 3 x 2 = 216 per primary; above 512 a seeded "
  "stratified sample of 512) over the stored raw data; no new CLI run; descriptive sensitivity analysis.",
  "Share of specifications agreeing in sign with the frozen primary result, per primary (robust >= 0.9; fragile < 0.5).",
  "Share of specifications with raw p < 0.05; median effect and its range; the single choice dimension that moves the "
  "effect most; outcome label changes (support/null/contrary) across specifications.",
  "Descriptive specification curves only (weight census): no p-value is reported as a result here, none enters any "
  "claim family, and the entry moves no claim reason. The frozen primary outcome and R6-090's Holm adjustment are "
  "never replaced; the robustness label is reported beside them.",
  "Stop after every listed primary is analysed; no early stop.", "offline",
  "None as a claim test (descriptive); the run is void if a planted control is mislabelled.",
  "The paper may state, beside each confirmatory result, whether it is robust, mixed or fragile across the declared "
  "analysis choices, citing the share; the label qualifies the owning entry's result and never backs a claim reason "
  "(descriptive census, no family).",
  "Not applicable (descriptive); mixed labels are reported per primary with the choice dimension that moves the "
  "effect.",
  "Fragile primaries are reported as fragile beside their frozen outcome, and claims citing them are proposed for "
  "narrowing by the research lead; E39 itself moves nothing.",
  excl="No exclusion beyond those of the source entries; a source entry whose raw data are missing or fail their "
       "manifest hash is `not_run` in E39 and listed; no exclusion based on a metric value.",
  seeds=SIMSEEDS.replace("no CLI run", "re-analysis of stored raw data only (hash-checked against each source "
                         "manifest), no CLI run"),
  weight="census", methods=["percentile_bootstrap_ci", "cluster_bootstrap_ci", "wilcoxon_signed_rank_exact",
                            "sign_test", "permutation_test"],
  fallback="descriptive", moves=[],
  support_rule="descriptive: robustness label per primary (robust if same-sign share >= 0.9, fragile if < 0.5); never moves a claim")
