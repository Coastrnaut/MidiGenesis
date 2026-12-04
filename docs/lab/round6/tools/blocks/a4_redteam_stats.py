"""Round 6 block A4: executable red team, joint entailment and statistical honesty (R6-121..R6-135, E37..E40).

Executable red team: each claim's strongest counterargument (argument-nodes/C##.md) and its main red-team concessions
(redteam-register.md, counterarguments.md, adversarial-review.md) become an automated case that PASSES when the
counterargument is right ("upheld"), with planted fixtures proving that every case can both pass and fail. Joint
entailment: each Warrant's "Jointly" clause is encoded as a conjunction and tested on the same units, not reason by
reason. Statistical honesty: a priori power and minimum detectable effect, equivalence tests (TOST) so nulls can be
stated as "equivalent within a margin", one multiplicity registry for all Round 6 experiments declared before any run,
effect sizes with (cluster) bootstrap intervals, multiverse / specification-curve sensitivity, and an automatic
preregistration-deviation report; the tooling's own error rates are measured by simulation.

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
  DeMillo, Lipton and Sayward 1978, IEEE Computer, doi:10.1109/C-M.1978.218136 (mutation analysis: a test counts
    only if it can detect a planted fault)
  Mellers, Hertwig and Kahneman 2001, Psychol Sci, doi:10.1111/1467-9280.00350 (adversarial collaboration: opponents
    fix the decisive test in advance)
  Berger 1982, Technometrics, doi:10.1080/00401706.1982.10487790 (intersection-union tests for joint hypotheses)
"""
from r6_features import F, PH, THEMES, R, FIX
from r6_themes import th, OFF
from r6_experiments import X, CENSUS

PH.update({"U": "Round 6 executable red team", "V": "Round 6 statistical honesty"})
THEMES.update({"T22": "Executable red team and joint entailment", "T23": "Statistical honesty tooling"})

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
DEM = "DeMillo et al. 1978, doi:10.1109/C-M.1978.218136"
MEL = "Mellers et al. 2001, doi:10.1111/1467-9280.00350"
BER = "Berger 1982, doi:10.1080/00401706.1982.10487790"

PYONLY = ("Python 3 standard library only, run with `python -I` (no numpy, no third-party package); no C++ or CMake "
          "change except ctest registration lines; mg_core (src/core, midi, theory, generators, analysis, evolution, "
          "export) is untouched and stays Qt-free; scripts reach the product only through the shipped studio CLI "
          "and the R6-002 runner, never by linking or importing product code; at most 4 helper processes at once; "
          "statistics come only from the one package scripts/r6/stats/ created by R6-002 (no second Holm, BH, Wilcoxon "
          "or bootstrap), imported after an explicit sys.path insert because `python -I` leaves the script directory "
          "off sys.path.")
STATS_ONLY = ("Pure functions over JSON tables; no CLI call, no file outside the feature's own paths is written; "
              "random draws use `random.Random(20261203)` passed explicitly, never the global generator.")
PAPER_RO = ("docs/lab/paper/ is read-only for every Round 6 feature: upheld counterarguments and fragile results are "
            "written as proposals under docs/round6/results/, never applied to the paper.")
ARMS = ("LLM-dependent cases run on the replay arm (R6-106, stored redacted Round 5 responses, 0 USD) and count only "
        "there; the mock arm (R6-032) is a pipeline check and is never reported as a model result; cells without a "
        "stored response are missing, never synthesised. Optional extension (not part of pass; needs a new owner cap): "
        "the same cases on a live Claude or local Qwen arm.")
VERDICT = ("Verdict vocabulary: `upheld` (the counterargument's predicted outcome is established at its declared margin "
           "and family-adjusted alpha), `rejected` (the opposite is established), `inconclusive` (neither; the MDE at the "
           "achieved n is reported); census cases: `upheld` on any single counterexample.")

# ---------------------------------------------------------------- themes
th("T22", "Strongest counterargument of every claim C01..C20; Jointly clauses of C01, C02, C06, C07, C13..C18, C20 "
   "(C01-R3, C02-R2, C06-R2, C07-R4, C13-R4, C14-R1, C15-R4, C16-R3, C17-R4, C18-R3, C20-R4 and the case reasons below)",
   "Each claim's strongest counterargument, written as an executable case that passes when the counterargument is "
   "right, is rejected or inconclusive on the frozen Round 6 fixtures (E37); and each claim's reasons hold together on "
   "the same units, with no unit where every reason holds but the claim-level outcome fails (E38).",
   "A case upheld at its declared margin; or a claim whose reasons each pass separately but whose intersection-union "
   "test fails, or whose entailment gap (all reasons pass, claim outcome fails) has an upper 95% bound above 0.10.",
   "Planted fixtures per case: one where the counterargument holds by construction (must be upheld) and one where it "
   "fails (must be rejected), following mutation analysis; per-reason marginal rates and the product of marginals as "
   "the independence baseline for joint entailment; the mock arm as pipeline check only.",
   OFF,
   "The paper answers its red team in prose only: on C01 alone the register lists 126 red-team answers, 69 of them "
   "stated concessions, and every Warrant ends with a 'Jointly' clause that no X experiment checks. Executable cases "
   "fix the decisive test before the data, as in adversarial collaboration (" + MEL + "); a test counts only if it can "
   "fail on a planted fault (" + DEM + "); joint claims need an intersection-union test, not separate passes (" + BER +
   "). The cases rerun at every gate, so a code change that makes a counterargument true is caught.",
   "Support: each claim cites which counterarguments were rejected, at which margin, and its joint pass rate. Null: "
   "inconclusive cases are listed with their MDE and the paper keeps the concession. Contrary: an upheld "
   "counterargument or a joint failure becomes a generated concession or narrowing proposal for the research lead "
   "(never applied automatically).")

th("T23", "C20-R3, C13-R4, C13-R2, C14-R1, C14-R4 (and the statistics of every Round 6 result)",
   "Every Round 6 result is sized a priori with its minimum detectable effect, states a null as 'equivalent within a "
   "declared margin' or 'inconclusive', is corrected within multiplicity families declared before any run, carries an "
   "effect size with a (cluster) bootstrap interval, is labelled robust or fragile across declared alternative "
   "analyses, and has an automatically generated deviation report; the tooling's own error rates are measured by "
   "simulation (E40) and its robustness verdicts are applied to the offline Round 6 primaries (E39).",
   "A default interval's coverage below 0.93, TOST type I error above 0.055, Holm family-wise error above 0.055, power "
   "estimates off by more than 0.03, a planted deviation class missed; or a Round 6 primary for which fewer than half "
   "of the declared specifications agree in sign with it.",
   "Round 5 practice (paper exp/stats.py: Wilson, exact Wilcoxon and McNemar, Holm, Spearman, percentile bootstrap; "
   "no Newcombe interval, no clustered interval, no equivalence test, no multiverse) as the comparison point; the "
   "adversarial review's ten undisclosed deviations D1-D10 as planted classes; simulation with known truth.",
   OFF,
   "The Round 5 review found the promised Newcombe intervals never computed (D3), Wilson intervals over 80 cases that "
   "cluster in 8 workspaces (clustered lower bound 0.68, not 0.95; D4), analysis values from unlogged runs (D7) and "
   "nulls at n = 24 with no stated detectable effect. Basis: " + LAK17 + "; " + FAUL + "; " + BH + "; " + EF87 + "; " +
   STE + "; " + SCA + "; " + NOS + ". Shared, tested tooling makes every theme's evidence honest by construction "
   "instead of per script.",
   "Support: the method section states power, margins, families and robustness per result. Null: not applicable "
   "(tooling). Contrary: a method that fails calibration is replaced before any confirmatory analysis and the switch is "
   "a logged deviation; fragile primaries are reported as fragile next to their result.")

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
   ("Scope of the wording guard?", "docs/round6/results/*/result.md and the generated table rows; the paper itself is "
    "read-only and is checked by the research lead."),
   ("Language?", "English patterns in a JSON list beside the script, extendable without code change.")],
  PYONLY + " " + STATS_ONLY)

F(123, "Multiplicity registry declared before any run", "V", [R + "121"], "T23", "build", "offline",
  ["C20-R3", "C14-R1"], [],
  ["scripts/r6/stats/fdr.py", "scripts/r6/stats/registry/build_registry.py", "scripts/r6/stats/registry/multiplicity.json",
   "scripts/r6/stats/tests/test_multiplicity.py"],
  "Build one registry of every hypothesis test of every Round 6 entry from the frozen experiments-r6.md: per entry a "
  "confirmatory family (Holm step-down over its primary contrasts, as each entry's analysis plan states), a secondary "
  "family (Benjamini-Hochberg at q 0.05, labelled exploratory), and one round-level family of all primary outcomes "
  "(BH at q 0.05) for the paper's which-reasons-held table; adjustments call the package's Holm (R6-002, mirroring "
  "paired_stats.h holm) and the package's one Benjamini-Hochberg function, which this feature adds as "
  "scripts/r6/stats/fdr.py (paired_stats.h has no BH); nothing else implements either; the registry is frozen with its sha256 beside the entry "
  "hashes and checked by the runner; adjusted p-values are final only when every family member has reported, and a "
  "member that did not run counts as p = 1 and is listed; any p-value in a result file without a registry key is "
  "refused; adding or moving a test after freeze requires a deviation entry",
  ["governance.r6_multiplicity_registry", "governance.r6_multiplicity_unregistered_refused"],
  "Every registered entry's tests appear in exactly one family; Holm and BH adjustments match hand-computed values; a "
  "planted unregistered p-value and a planted post-freeze family edit are refused",
  ["scripts/r6/stats/registry/multiplicity.json", ".autonomy/evidence/<MG>/registry-hash.txt"],
  "Behaviour: the multiplicity families of the whole round are declared before any data and cannot change silently "
  "(C20-R3; C14-R1's per-pair conflict tests are one family). Basis: " + BH + "; " + SIMM + ".",
  "A result reports an adjusted p from a family not in the frozen registry, or the registry changes after freeze "
  "without a deviation entry.",
  "The frozen experiments-r6.md entries; planted result files.",
  [("Entries added by later blocks?", "The registry is rebuilt and refrozen only before the first registered run; after "
    "that, a new entry gets its own new family and the round-level family is extended with a logged deviation."),
   ("Why BH round-wide and Holm within entries?", "Within an entry the contrasts are confirmatory (family-wise "
    "control); across about 40 entries the paper reports a discovery table, where false discovery rate control fits."),
   ("Census entries?", "Deterministic censuses carry no p-value and are registered as `census` (no adjustment)."),
   ("Red-team cases?", "Only E37's own cases (counterarguments that are not a primary or secondary of another entry) "
    "get test ids; cases that cite another entry's frozen outcome are registered as `cited` with the owning test id, "
    "so no p-value is counted twice."),
   ("Format?", "JSON: entry id, test id, family id, method, alpha or q, role (primary, secondary, red-team case).")],
  PYONLY + " " + STATS_ONLY)

F(124, "Effect sizes with cluster bootstrap, BCa and Newcombe intervals", "V", [R + "121"], "T23", "build", "offline",
  ["C13-R4", "C14-R1", "C20-R3"], [],
  ["scripts/r6/stats/effects.py", "scripts/r6/stats/tests/test_effects.py"],
  "Effect sizes every result row carries: Hodges-Lehmann shift, matched-pairs rank-biserial with the count of zero "
  "differences beside it, paired and unpaired risk differences with Newcombe intervals, conditional odds ratio for "
  "McNemar with an exact interval, Spearman and Kendall tau-b with bootstrap intervals, and seed-vs-brief variance "
  "components (ICC(1)) for seed-variance claims; intervals by cluster bootstrap that resamples the declared cluster "
  "(brief, song, workspace, album) and then its units, built on the package's one resampling routine (R6-002; quantile7 "
  "convention and the paired_stats zero rule: zero differences dropped for the test, counted beside the effect), BCa "
  "by default with percentile fallback when the acceleration is undefined; 10,000 resamples, seed 20261203; every row "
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
   ("Why BCa?", "Better coverage for skewed statistics at n about 24; E40 measures it and the runner switches to "
    "percentile with a logged deviation if BCa fails calibration."),
   ("Kendall or Spearman for objective conflict?", "Both, Kendall tau-b primary (ties are common in metric values)."),
   ("Zero differences?", "Wilcoxon convention (dropped) for the test, Pratt variant reported as a sensitivity "
    "specification (R6-125).")],
  PYONLY + " " + STATS_ONLY)

F(125, "Multiverse and specification-curve engine", "V", [R + "124", R + "123"], "T23", "build", "offline",
  ["C20-R3", "C14-R4", "C13-R2"], [],
  ["scripts/r6/stats/multiverse.py", "scripts/r6/stats/tests/test_multiverse.py"],
  "An entry (or a sensitivity entry such as E39) declares analysis-choice dimensions with their options and marks the "
  "preregistered option; the engine enumerates the full factorial (above 512 specifications a seeded stratified "
  "sample of 512), re-runs only the analysis over the stored raw data of the run (never new CLI runs), and writes a "
  "specification curve (JSON table plus an SVG drawn with the standard library): effect and interval per "
  "specification, share agreeing in sign with the frozen primary, share significant, and a joint permutation test "
  "(sign-flip of paired differences or label permutation, 2,000 draws, seed 20261203); each primary is labelled "
  "`robust` (at least 90% same sign and joint p < 0.05), `fragile` (under 50% same sign) or `mixed`; the frozen "
  "primary stays the reported result",
  ["governance.r6_multiverse"],
  "A planted robust table is labelled robust, a planted fragile one (effect present under one unknown-value policy "
  "only) fragile; the engine never changes the primary result or writes outside the entry's results folder",
  ["scripts/r6/stats/tests/multiverse_reference.json"],
  "Behaviour: every offline Round 6 primary can be shown with how much it depends on analysis choices, including the "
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

# ---------------------------------------------------------------- V experiments
F(127, "E40 statistics tooling calibration by simulation", "V",
  [R + "002", R + "061", R + "121", R + "122", R + "123", R + "124", R + "125", R + "126"], "T23", "experiment", "offline",
  ["C20-R3", "C13-R4"], ["E40"], ["tests/r6/e40/", "docs/round6/results/E-40/"],
  "Run E40: simulate known-truth data at the Round 6 sample sizes and measure interval coverage, TOST type I error, "
  "Holm and BH error control on the frozen registry's family structure, power-calculator accuracy, multiverse "
  "labelling and deviation-report recall. E40 must finish before any confirmatory Round 6 analysis uses a method, and "
  "this is enforced, not only stated: the R6-002 runner refuses a confirmatory analysis when "
  "docs/round6/results/E-40/calibration.json is absent or marks a method it uses as failed (exit 0 with outcome "
  "`not_run: calibration_missing` or `not_run: method_failed`), and the proposal's dependency edges put R6-127 "
  "before the confirmatory experiment features and R6-090 (review finding N5)",
  ["research.r6_e40"], "Registered analysis ran; result recorded (including null or contrary) with manifest",
  ["docs/round6/results/E-40/result.md", "docs/round6/results/E-40/calibration.json",
   "docs/round6/results/E-40/manifest.json"],
  "See E40. Basis: " + EF87 + "; " + LAK17 + "; " + BH + "; " + FAUL + ".", "See E40 null rule.",
  "Simulated data only (no music, no CLI run); planted deviation runs from R6-126.",
  [("Runtime?", "Capped: bootstrap cells use 1,000 replications x 999 resamples and run only at the Round 6 sizes (n = 24 "
    "and 120 in 24 clusters); n = 12 and 48 use closed-form methods only; Hodges-Lehmann uses an O(n log n) "
    "selection of the Walsh-average median, not the O(n^2) list; closed-form cells 20,000 replications; at most 4 worker "
    "processes. Expected CPU time about 12 to 16 core-hours (about 3 to 4 hours wall at 4 workers); a one-cell pilot "
    "projects the total first, and if it exceeds 24 hours wall the bootstrap cells drop to 500 x 999 (coverage Monte "
    "Carlo SE about 0.01) as a logged deviation; recorded wall time."),
   ("C++ paired_stats.h in scope?", "Only through R6-002's parity check (governance.r6_stats_parity: the Python "
    "package equals paired_stats.h on shared inputs; R6-121 adds no second parity harness); E40 simulates the Python "
    "package, which the runner uses."),
   ("What if a method fails?", "The runner default switches (for example BCa to percentile, or more clusters "
    "required) before confirmatory analyses, recorded as a deviation; E40 itself completes with outcome contrary."),
   ("Is this a music result?", "No: it validates the statistics tooling only; the paper cites it in the method section.")],
  "Architecture: simulation code under tests/r6/e40/ draws known-truth data at the Round 6 sizes and runs each "
  "method of the one package scripts/r6/stats/ through the R6-002 runner, writing calibration.json with one "
  "verdict per method that the runner later checks before any confirmatory analysis. Qt-free boundary: pure "
  "`python -I` standard library, no CLI run, no product binary, no C++ or CMake. Tests: research.r6_e40 runs a "
  "one-cell pilot (runtime projection, coverage on a planted miscalibrated method must be flagged) before the full "
  "grid.")

F(128, "E39 multiverse re-analysis of the offline Round 6 primaries", "V",
  [R + "002", R + "125", R + "053", R + "054", R + "050", R + "052"], "T23", "experiment", "offline",
  ["C20-R3", "C14-R4", "C13-R4", "C13-R2"], ["E39"], ["tests/r6/e39/", "docs/round6/results/E-39/"],
  "Run E39: specification curves for the primaries of E02, E03, E09 and E11 (and every other offline entry whose raw "
  "data exist at run time) over the analysis choices frozen in E39, from stored raw data only",
  ["research.r6_e39"], "Registered analysis ran; result recorded (including null or contrary) with manifest",
  ["docs/round6/results/E-39/result.md", "docs/round6/results/E-39/curves/", "docs/round6/results/E-39/manifest.json"],
  "See E39. Basis: " + STE + "; " + SCA + "; " + SILB + ".", "See E39 null rule.",
  "Stored raw data of E02, E03, E09, E11 under docs/round6/results/ (hash-checked against their manifests).",
  [("New runs?", "None: only re-analysis of stored raw data; a missing raw file makes that entry `not_run` in E39."),
   ("Entries added later?", "Included only if their raw data exist when E39 runs; the list is recorded in the manifest."),
   ("Does a fragile label change the entry's outcome?", "No: the frozen outcome stands; the label is reported beside it.")],
  "Architecture: the R6-002 runner reads the frozen entry E39 (hash-checked) and drives only "
  "scripts/r6/stats/multiverse.py over stored raw data of the offline entries (hash-checked against their "
  "manifests); no product binary is run; the experiment adds only `python -I` scripts and frozen inputs under "
  "tests/r6/e39/ and writes results to docs/round6/results/E-39/ with manifest, attempts and deviations. Qt-free "
  "boundary: no product source, CMake or link change; the scripts insert scripts/r6/ into sys.path explicitly and "
  "import the one stats package, and every product action goes through the shipped Release binaries named in the "
  "manifest. Tests: research.r6_e39 first runs the runner self-check and a dry run on a two-unit subset with the "
  "mock provider (manifest complete, outcome field present), then the full registered run.")

# ---------------------------------------------------------------- U executable red team (build)
F(129, "Executable red-team harness and verdict ledger", "U",
  [R + "002", R + "061", R + "122", R + "123", R + "032", R + "106"], "T22",
  "build", "offline", ["C20-R3"], [],
  ["scripts/r6/redteam/run_redteam.py", "scripts/r6/redteam/case_schema.json", "scripts/r6/redteam/verdicts.py",
   "tests/r6/redteam/selftest/"],
  "A case format and runner for counterarguments as tests: each case (JSON) names its claim and reasons, its source "
  "(argument-node or red-team register entry with the quoted sentence's sha256), the counterargument in one sentence, "
  "a machine predicate (metric, comparison, margin, direction, unit, cluster), the studio CLI calls that produce the "
  "data (through the R6-002 runner only), the decision rule (one-sided test, TOST equivalence or census) and its "
  "multiplicity key, and two planted fixtures: one where the counterargument holds by construction and one where it "
  "fails. Each case has one of two types (review finding 11): `own` (the counterargument is not a primary or "
  "secondary of any other frozen entry; the case produces its own data through the CLI on fixtures drawn from a seed "
  "stream disjoint from every entry's) or `cited` (the counterargument is the primary of another entry E-NN; the "
  "confirmatory verdict is only a mapping of that entry's frozen outcome: contrary -> upheld, support -> rejected, "
  "null or not_estimable -> inconclusive, with no new test, no new p-value and no second multiplicity family; at gates "
  "its smoke run exercises the shared instrument at small n as a labelled regression check only). "
  "`python -I scripts/r6/redteam/run_redteam.py --case <id> [--smoke]` returns a verdict; " + VERDICT + " "
  "Smoke mode (small n) runs at every gate as regression; a verdict that changes from the last recorded one is "
  "reported as a red-team flip; every upheld verdict writes a concession proposal keyed to the claim reason. " + PAPER_RO,
  ["governance.r6_redteam_harness", "governance.r6_redteam_selftest"],
  "Every case in the self-test returns `upheld` on its counterargument-true fixture and `rejected` on its "
  "counterargument-false fixture; a case that cannot fail (same verdict on both fixtures) is refused; a case without "
  "a source hash, margin or multiplicity key is refused; a `cited` case without an owning entry id, or an `own` case "
  "whose contrast matches a registered primary of another entry, is refused",
  ["tests/r6/redteam/selftest/report.json", ".autonomy/evidence/<MG>/redteam-selftest.json"],
  "Behaviour: a counterargument becomes a test that passes when the counterargument is right and can be shown to fail "
  "when it is wrong, rerun at every gate (C20-R3). Basis: " + DEM + "; " + MEL + ".",
  "A case passes its self-test while returning the same verdict on both planted fixtures, or a verdict is written "
  "without its evidence.",
  "Synthetic self-test cases with a stub data source; real cases come in R6-130..R6-132.",
  [("Does an upheld verdict fail ctest?", "No: the smoke ctest fails only when the harness cannot compute a verdict "
    "or a planted fixture gives the wrong verdict; upheld verdicts are findings, reported and proposed as concessions."),
   ("Where do verdicts live?", "Smoke: out/r6/redteam/ (gitignored); confirmatory: docs/round6/results/E-37/ via E37."),
   ("Source drift?", "If the quoted counterargument sentence changes in the paper, the hash check marks the case "
    "`source-changed` for the research lead; the case still runs."),
   ("Model-dependent cases?", ARMS)],
  PYONLY)

F(130, "Red-team cases: plan and realiser claims (C01, C02, C03, C15, C16, C17)", "U",
  [R + "129", R + "004", R + "005", R + "007", R + "018", R + "035", R + "106"], "T22", "build", "offline",
  ["C01-R1", "C01-R2", "C01-R4", "C02-R1", "C03-R3", "C15-R1", "C15-R3", "C16-R2", "C16-R1", "C17-R1", "C17-R3"], [],
  ["tests/r6/redteam/cases/plan/", "scripts/r6/redteam/adapters/plan.py"],
  "Ten executable cases, each passing when its counterargument is right: RT-C01-1 checked direct notes (best-of-k at "
  "matched calls) meet the stacked explicit fields (tempo, key, metre, length, section count) at least as often as "
  "the plan route (TOST margin 0.10 or direct notes better; ComposerX, verifier training); RT-C01-2 plan-route "
  "validity is not higher than direct-notes validity (margin 0.05); RT-C02-1 a flat single-SECTION plan matches the "
  "full hierarchical plan on seam and boundary diagnostics (margin 0.3 SD, offline engines); RT-C03-1 the same "
  "R6-007 checker reranking k = 8 direct-notes candidates reaches plan-route adherence (checkability belongs to "
  "constraints, not engines); RT-C15-1 a looped control (one section repeated) falls inside the shipped recurrence "
  "bands as often as planned form (separation AUC <= 0.6); RT-C15-2 the self-calibrated bands accept graded planted "
  "degradations (acceptance > 0.5 at the middle strength); RT-C16-1 cross-part metrics barely beat shuffled pairings "
  "(standardised difference within 0.2); RT-C16-2 parameters have dead zones (share of adjacent levels with "
  "byte-identical output > 0.25); RT-C17-1 plan-shaped adherence is circular (it passes realisations whose notes were "
  "swapped across sections with plan tags kept, rate > 0.1); RT-C17-2 a THEME-stripped plan matches the full plan on "
  "full-song structure diagnostics (TOMI; margin 0.3 SD). Case types (R6-129): cited - RT-C01-1, RT-C01-2 and "
  "RT-C03-1 (E18), RT-C02-1 and RT-C17-2 (E02); own - RT-C15-1, RT-C15-2, RT-C16-1, RT-C16-2, RT-C17-1. " + ARMS,
  ["research.r6_redteam_plan"],
  "All ten cases pass the R6-129 self-test (upheld on their true fixture, rejected on their false fixture) and "
  "produce a smoke verdict from the studio CLI on the frozen fixtures",
  ["tests/r6/redteam/cases/plan/*.json", "out/r6/redteam/plan-smoke.json"],
  "Behaviour: the plan-side counterarguments of C01, C02, C03, C15, C16 and C17 are executable and rerun at every gate. "
  "Basis: " + MEL + "; " + LAK17 + ".",
  "A case cannot be upheld on its true fixture or cannot be rejected on its false fixture.",
  FIX + "; planted fixtures per case built from them (labels from construction); replay cells from R6-106.",
  [("Source sentences?", "argument-nodes/C01, C02, C03, C15, C16, C17 'Strongest counterargument' lines plus the "
    "conceded items in counterarguments.md; each case stores the quoted sentence's hash."),
   ("Margins?", "As listed in the scope; frozen in the E37 entry; the R6-121 calculator reports the MDE at the "
    "smoke and confirmatory n."),
   ("Graded degradations?", "Pitch shuffle within bar, transposition of one section, and rhythm displacement at three "
    "strengths, generated by the R6-018 transform code where it exists, else by the adapter; labels from construction."),
   ("Which arm counts for RT-C01 and RT-C03?", "Replay only; the offline parser plan is the plan-route baseline when "
    "no stored plan exists, and that substitution is labelled.")],
  PYONLY)

F(131, "Red-team cases: agents, tools, revision, providers, budget and selection (C04, C05, C06, C11, C12, C13, C14)",
  "U", [R + "129", R + "032", R + "106", R + "034", R + "036", R + "037", R + "045", R + "010"], "T22", "build",
  "offline",
  ["C04-R1", "C05-R1", "C05-R4", "C06-R1", "C06-R3", "C11-R1", "C12-R1", "C12-R4", "C13-R1", "C13-R3", "C14-R2"], [],
  ["tests/r6/redteam/cases/agents/", "scripts/r6/redteam/adapters/agents.py"],
  "Eleven executable cases: RT-C04-1 one agent with the same role partition and tools at matched call budget is not "
  "worse than the role team (CooperBench; TOST margin 0.10 or single agent better); RT-C05-1 the deterministic "
  "diagnosis tool points away from the seeded fault in more than 25% of seeded faults (own runs misled on 2 of 4 "
  "songs; fully offline); RT-C05-2 the no-tools arm localises seeded faults as well as the tools arm (margin 0.10); "
  "RT-C06-1 resampling at matched budget restores failed constraints as often as located repair (Olausson; margin "
  "0.10 or resample better); RT-C06-2 rounds 2-4 add no restored constraints beyond round 1 (gain within 0.05); "
  "RT-C11-1 the spread of adherence across stored wordings and repeats of one configuration exceeds 0.2 (cases with "
  "fewer than 3 stored wordings are inconclusive by rule); RT-C12-1 the shipped default caps truncate more than 20% of "
  "the recorded output lengths (Budget Internalization); RT-C12-2 more than 10% of normally ended replies fail the "
  "requested-form completion check (R6-045; false completions end normally); RT-C13-1 the composite's top 3 retains "
  "non-dominated candidates at the random-ranking rate (TOST around the random expectation, margin 0.05; X7 "
  "replication); RT-C13-2 seed variance is at least as large as between-brief variance for the composite (ICC <= 0.5); "
  "RT-C14-1 a Chebyshev score or a 5-weight sweep keeps every distinct trade-off the Pareto front keeps on pools of 10 "
  "(coverage difference within 0.05; RP-151). Case types (R6-129): cited - RT-C04-1 (E19), RT-C05-2 (E20), "
  "RT-C06-1 (E21), RT-C06-2 (E30), RT-C11-1 (E22), RT-C13-2 (E09), RT-C14-1 (E11); own - RT-C05-1, RT-C12-1, "
  "RT-C12-2, RT-C13-1. " + ARMS,
  ["research.r6_redteam_agents"],
  "All eleven cases pass the R6-129 self-test and produce a smoke verdict; model-dependent cases report replay-cell "
  "counts and label missing cells",
  ["tests/r6/redteam/cases/agents/*.json", "out/r6/redteam/agents-smoke.json"],
  "Behaviour: the agent, tool, revision, provider, budget and selection counterarguments are executable on mock and "
  "replay arms at 0 USD. Basis: " + MEL + "; " + LAK17 + ".",
  "A case cannot be upheld on its true fixture or cannot be rejected on its false fixture.",
  FIX + "; R6-036 seeded faults; R6-037 repair/resample arms; stored redacted Round 5 responses via R6-106.",
  [("Recorded output lengths for RT-C12-1?", "Token counts stored with the Round 5 responses; when a count is missing "
    "the cell is missing, never estimated."),
   ("Matched budget?", "Same number of provider calls and same token cap per case, from the stored records; replay "
    "cannot create calls that were never recorded, so unmatched cells are reported."),
   ("Mock arm role?", "Checks that every case's pipeline runs end to end; its verdicts are labelled pipeline-check "
    "and excluded from E37's primary."),
   ("No resend?", "Replay never re-sends; uncertain or partial stored exchanges are counted as missing.")],
  PYONLY)

F(132, "Red-team cases: workspace, export, privacy, album, provenance and reproducibility (C07, C08, C09, C10, C18, "
  "C19, C20)", "U",
  [R + "129", R + "009", R + "018", R + "025", R + "027", R + "029", R + "047", R + "008", R + "056"], "T22", "build",
  "offline",
  ["C07-R1", "C07-R3", "C08-R1", "C08-R4", "C09-R1", "C10-R1", "C10-R2", "C18-R4", "C19-R2", "C19-R3", "C20-R1"], [],
  ["tests/r6/redteam/cases/workspace/", "scripts/r6/redteam/adapters/workspace.py"],
  "Twelve executable cases: RT-C07-1 the whole-branch-head check refuses valid disjoint proposals at a rate whose "
  "Wilson lower bound exceeds 0.1; RT-C07-2 a part written against a since-changed harmony commits without refusal "
  "in more than half of planted cases (semantic staleness; expected and conceded, now counted); RT-C08-1 the MIDI "
  "roundtrip drops events without a diagnostic (census: overlapping same-pitch notes, Round 5 M2); RT-C08-2 the exact "
  "event diff and onset/pitch F1 disagree on difference counts by more than 2x; RT-C09-1 a process kill at commit, "
  "autosave, promote or merge loses or corrupts an accepted revision (census over sampled kill points); RT-C10-1 an "
  "offline run attempts any non-loopback connection (canary resolver and proxy); RT-C10-2 a planted secret in a tool "
  "result reaches a mock provider payload; RT-C18-1 the album checks cannot separate an album built with a shared "
  "bible from an album of near-duplicate tracks (AUC <= 0.6; RP-155); RT-C19-1 screen recall on re-rhythmed, "
  "ornamented and inner-voice borrowings is below 0.5; RT-C19-2 a reference or licence label is lost on some path "
  "(CLI, MCP, export); RT-C20-1 an environment perturbation (other working directory, environment variables, thread "
  "count, locale, a path with spaces) changes SMF bytes (Round 5 S6); RT-C20-2 re-realising a stored LLM plan on its "
  "recording build gives different bytes. Census cases are upheld by any single counterexample. Case types (R6-129): "
  "cited - RT-C07-1 (E06), RT-C08-1 (E07), RT-C09-1 (E08), RT-C10-1 (E15), RT-C10-2 (E34), RT-C19-1 (E04), "
  "RT-C20-2 (E16); own - RT-C07-2, RT-C08-2, RT-C18-1, RT-C19-2, RT-C20-1",
  ["research.r6_redteam_workspace"],
  "All twelve cases pass the R6-129 self-test and produce a smoke verdict through the studio CLI with zero outbound "
  "connections",
  ["tests/r6/redteam/cases/workspace/*.json", "out/r6/redteam/workspace-smoke.json"],
  "Behaviour: the workspace, export, privacy, album, provenance and reproducibility counterarguments are executable "
  "and rerun at every gate. Basis: " + DEM + "; " + MEL + ".",
  "A case cannot be upheld on its true fixture or cannot be rejected on its false fixture.",
  FIX + "; R6-018 planted transforms; workspace fixtures with recorded histories; stored LLM plans via R6-009.",
  [("Kill mechanism?", "TerminateProcess on the studio CLI child at sampled points of the runner's command stream "
    "(seeded); never a power cut; the scope note says process kill only."),
   ("Canary?", "A loopback resolver and proxy record every lookup and connect attempt; the run itself has no network "
    "permission; any non-loopback attempt is a counterexample."),
   ("Environment perturbations?", "Five frozen variants listed in the case; each run in a fresh temporary directory."),
   ("Overlap with E04, E06, E07, E08, E15, E16, E34?", "Those cases are `cited`: their confirmatory verdict is the "
    "owning entry's frozen outcome, mapped; at gates they run as regression checks only; the experiments are the "
    "confirmatory measurements, counted once.")],
  PYONLY)

F(133, "Joint-entailment map and conjunction analysis", "U", [R + "129", R + "005", R + "007", R + "010"], "T22",
  "build", "offline",
  ["C01-R3", "C02-R2", "C06-R2", "C07-R4", "C13-R4", "C14-R1", "C15-R4", "C16-R3", "C17-R4", "C18-R3", "C20-R4"], [],
  ["scripts/r6/redteam/joint.py", "tests/r6/redteam/joint/"],
  "Encode each Warrant's 'Jointly' clause as a machine-readable conjunction (tests/r6/redteam/joint/C##.json): which "
  "per-unit check measures each reason, the shared unit (brief x seed, song, proposal sequence, album, run), and, "
  "where one exists, a claim-level outcome check (C01 end-to-end score-vs-brief adherence; C02 section-structure "
  "adherence; C06 repaired song meets every constraint; C07 no accepted change lost and no non-target change; C15 "
  "chord-tone band, planned recurrence and range all met; C17 song meets its plan) or a conditional form (C14: the "
  "Pareto front's advantage over a weighted sum on pools with objective conflict vs without). joint.py computes per "
  "claim: per-reason marginal pass rates, joint pass rate with cluster bootstrap interval, the intersection-union test "
  "(joint support only if every reason's one-sided test rejects at 0.05), dependence (joint rate over the product of "
  "marginals with a permutation interval; below 1 means the reasons hold on different units), the entailment gap "
  "(share of units where all reasons pass but the claim outcome fails) and its converse (outcome passes without the "
  "reasons)",
  ["governance.r6_joint_map", "governance.r6_joint_stats"],
  "Every claim whose Jointly clause names checkable reasons has a conjunction file citing the clause's sha256; "
  "joint.py reproduces hand-computed values on planted tables, including one where each reason passes at 0.8 on "
  "disjoint units (joint rate 0.4, dependence below 1, IUT passes per reason but conjunction fails its threshold)",
  ["tests/r6/redteam/joint/*.json", "tests/r6/redteam/joint/expected.json"],
  "Behaviour: whether a claim's reasons hold together on the same units becomes measurable instead of asserted in the "
  "Warrant's 'Jointly' sentence. Basis: " + BER + ".",
  "A planted table where reasons hold on disjoint units is reported as jointly supported.",
  "Planted tables written for the tests; the real units come from E38.",
  [("Claims without a checkable conjunction?", "C03-C05, C08-C12 and C19 are listed with the reason (provider-only "
    "reasons or no per-unit outcome); C09, C10 and C12 reasons are census properties covered by red-team cases."),
   ("Threshold per reason?", "From the reason's own instrument (for example the adherence tolerances of R6-007); "
    "frozen in E38."),
   ("Why an intersection-union test?", "A joint claim needs every component; the IUT controls the error of the "
    "conjunction at alpha without adjustment, while per-reason passes on different units do not support it."),
   ("Is the map paper text?", "No: it quotes the clause by hash and is regenerated when the paper's clause changes; "
    "a changed clause marks the map stale for the research lead.")],
  PYONLY)

# ---------------------------------------------------------------- U experiments
# Owning experiment features of the `cited` red-team cases (review finding 11): E37 reads their frozen outcomes.
CITED_OWNERS = [R + n for n in ("020", "024", "026", "028", "031", "038", "039", "040", "041", "042", "048", "050",
                                "052", "053", "098", "118")]

F(134, "E37 executable red-team battery", "U",
  [R + "002", R + "124", R + "125", R + "130", R + "131", R + "132"] + CITED_OWNERS, "T22",
  "experiment", "offline",
  ["C01-R1", "C01-R4", "C02-R1", "C03-R3", "C04-R1", "C05-R1", "C06-R1", "C07-R1", "C07-R3", "C08-R4", "C09-R1",
   "C10-R1", "C11-R1", "C12-R1", "C13-R3", "C14-R2", "C15-R3", "C16-R2", "C17-R1", "C18-R4", "C19-R2", "C20-R1"],
  ["E37"], ["tests/r6/e37/", "docs/round6/results/E-37/"],
  "Run E37: the 14 `own` red-team cases at their confirmatory n through the R6-002 runner and the studio CLI with the "
  "frozen margins and multiplicity family; the 19 `cited` cases as mappings of their owning entries' frozen outcomes "
  "(E02, E04, E06, E07, E08, E09, E11, E15, E16, E18-E22, E30, E34), cited by entry id with no new test; a concession "
  "proposal for every upheld case",
  ["research.r6_e37"], "Registered analysis ran; result recorded (including null or contrary) with manifest",
  ["docs/round6/results/E-37/result.md", "docs/round6/results/E-37/verdicts.json",
   "docs/round6/results/E-37/concession-proposals.md", "docs/round6/results/E-37/manifest.json"],
  "See E37. Basis: " + MEL + "; " + DEM + "; " + LAK17 + ".", "See E37 null rule.",
  FIX + "; planted fixtures per case; stored redacted Round 5 responses via R6-106 (no new provider call).",
  [("Order of cases?", "Randomised once with seed 20261203 and frozen in the entry; recorded in attempts.jsonl."),
   ("A case's data come from another experiment?", "Only for `cited` cases, and then only the owning entry's frozen "
    "outcome is read (hash-checked against its manifest); `own` cases produce their own data on a disjoint seed stream; "
    "no comparison is tested twice in the paper."),
   ("Owning entry not run or not estimable?", "The cited case is `inconclusive` with the owning entry's reason; it "
    "is not re-measured here."),
   ("Who edits the paper?", "Nobody in engineering; concession proposals go to the research lead.")],
  "Architecture: the R6-002 runner reads the frozen entry E37 (hash-checked) and drives only `midigenesis_ws "
  "studio` commands from the R6-061 table, with JSON in and out for the 14 `own` cases (mock and R6-106 replay "
  "arms only) and reads the frozen outcomes of the owning entries for the 19 `cited` cases; the experiment adds "
  "only `python -I` scripts and frozen inputs under tests/r6/e37/ and writes results to docs/round6/results/E-37/ "
  "with manifest, attempts and deviations. Qt-free boundary: no product source, CMake or link change; the scripts "
  "insert scripts/r6/ into sys.path explicitly and import the one stats package, and every product action goes "
  "through the shipped Release binaries named in the manifest. Tests: research.r6_e37 first runs the runner "
  "self-check and a dry run on a two-unit subset with the mock provider (manifest complete, outcome field "
  "present), then the full registered run; each case's planted counterargument-true and -false controls run first.")

F(135, "E38 joint entailment on shared fixtures", "U", [R + "002", R + "125", R + "133", R + "004", R + "037"], "T22",
  "experiment",
  "offline",
  ["C01-R3", "C02-R2", "C06-R2", "C07-R4", "C13-R4", "C14-R1", "C15-R4", "C16-R3", "C17-R4", "C18-R3", "C20-R4"],
  ["E38"], ["tests/r6/e38/", "docs/round6/results/E-38/"],
  "Run E38: for each claim with a conjunction file, measure every reason's check and the claim-level outcome on the "
  "same frozen units, then the joint rate, intersection-union test, dependence and entailment gap",
  ["research.r6_e38"], "Registered analysis ran; result recorded (including null or contrary) with manifest",
  ["docs/round6/results/E-38/result.md", "docs/round6/results/E-38/joint.json",
   "docs/round6/results/E-38/manifest.json"],
  "See E38. Basis: " + BER + ".", "See E38 null rule.",
  FIX + "; 12 four-track albums assembled from the 24 songs (with and without a shared bible) for C18; workspace "
  "proposal sequences for C07; repair cases from R6-037 on the mock and replay arms for C06.",
  [("Unit for song claims?", "Brief x seed (24 x 5 = 120), clustered by brief for every interval."),
   ("C06 provider cases?", "Replay arm only counts; mock is a pipeline check; missing cells are reported."),
   ("Thresholds?", "Each reason's pass threshold is frozen in E38 from its instrument's documented tolerance before "
    "any data are seen.")],
  "Architecture: the R6-002 runner reads the frozen entry E38 (hash-checked) and drives only `midigenesis_ws "
  "studio` commands from the R6-061 table, with JSON in and out on the shared frozen units, then "
  "scripts/r6/redteam/joint.py for joint rates, IUT and the entailment gap; the experiment adds only `python -I` "
  "scripts and frozen inputs under tests/r6/e38/ and writes results to docs/round6/results/E-38/ with manifest, "
  "attempts and deviations. Qt-free boundary: no product source, CMake or link change; the scripts insert "
  "scripts/r6/ into sys.path explicitly and import the one stats package, and every product action goes through "
  "the shipped Release binaries named in the manifest. Tests: research.r6_e38 first runs the runner self-check and "
  "a dry run on a two-unit subset with the mock provider (manifest complete, outcome field present), then the full "
  "registered run; a planted disjoint-units table must be reported as not jointly supported.")

# ---------------------------------------------------------------- preregistration entries
REPLAYSEEDS = ("Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full "
               "version and flags (R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the "
               "R6-002 runner; multiplicity registry hash checked (R6-123). Mock (R6-032, pipeline check only) and "
               "replay (R6-106, stored redacted Round 5 responses) arms only, 0 USD, zero outbound connections; replay "
               "evidence covers the recorded model versions, prompts and dates only; no silent provider fallback or "
               "switch; no automatic resend of uncertain requests; an owner cap would be needed for any live arm "
               "(optional extension, not part of pass).")
SIMSEEDS = ("Seed 20261203 for every simulation stream (one `random.Random` per cell, seeded from the cell id); "
            "scripts pinned by sha256 in the manifest; the multiplicity registry hash (R6-123) recorded; no CLI run, no "
            "provider, no network.")

X(37, "Executable red-team battery",
  "When each claim's strongest counterargument is written as a test that passes if the counterargument is right, "
  "which counterarguments are upheld, rejected or left inconclusive on the frozen Round 6 fixtures?",
  ["C01-R1", "C01-R4", "C02-R1", "C03-R3", "C04-R1", "C05-R1", "C06-R1", "C07-R1", "C07-R3", "C08-R4", "C09-R1",
   "C10-R1", "C11-R1", "C12-R1", "C13-R3", "C14-R2", "C15-R3", "C16-R2", "C17-R1", "C18-R4", "C19-R2", "C20-R1"],
  [R + "134"],
  "33 cases (R6-130: 10, R6-131: 11, R6-132: 12) of two types (R6-129). Confirmatory scope: only the 14 `own` cases, "
  "whose counterargument is not a primary or secondary of another entry: looped control vs recurrence bands, graded "
  "degradations vs bands, true vs shuffled pairings, parameter dead zones, swapped-notes adherence circularity, "
  "diagnosis-tool misdirection, recorded caps vs output lengths, false completions, composite vs random ranking, "
  "semantic staleness, diff vs F1 disagreement, bible vs near-duplicate albums, label loss, environment perturbations; "
  "each on fixtures from a seed stream disjoint from every other entry. The 19 `cited` cases (plan vs checked direct "
  "notes E18, flat and THEME-stripped plans E02, roles vs single agent E19, tools vs no tools E20, repair vs resample "
  "E21, round curves E30, wording spread E22, seed variance E09, Pareto vs alternatives E11, disjoint proposals E06, "
  "roundtrip E07, kill points E08, egress E15, canary payload E34, screen recall E04, stored-plan replay E16) are not "
  "re-tested: their verdict is the mapped frozen outcome of the owning entry, cited by id. "
  "Positive and negative controls: each case's planted counterargument-true and counterargument-false fixtures run "
  "first and must give upheld and rejected; otherwise the case is excluded as invalid and reported.",
  "Per case the n set before freeze by the R6-121 calculator for power 0.8 at its margin and family-adjusted alpha, "
  "capped by the frozen sets (24 briefs x up to 10 seeds, clustered by brief; replay cells as stored); cases whose "
  "achievable power is below 0.8 are labelled precision-only before freeze and report the interval only. Census cases "
  "cover their whole frozen set (any counterexample upholds; count and Wilson 95% interval for the counterexample "
  "rate). Cited cases add no units. Non-census `own` cases are inferential and analysed as stated below.",
  "Verdict per `own` case (upheld, rejected, inconclusive) under its frozen decision rule.",
  "Per-case effect with interval and MDE; count of upheld cases per claim; red-team flips relative to the last smoke "
  "verdicts; replay coverage (stored cells / required cells) per model-dependent case.",
  "One-sided tests and TOST (R6-122) with Newcombe or cluster-bootstrap intervals (R6-124) for `own` cases only; Holm "
  "within each claim's family of `own` cases; the own-case primaries enter the R6-123 round-level family once, like "
  "every other entry's primary (no separate red-team BH regime); census cases: any counterexample upholds, Wilson "
  "interval for the counterexample rate. Cited cases: outcome mapping only (contrary -> upheld, support -> rejected, "
  "null or not_estimable -> inconclusive), reported with the owning entry id and no p-value. Multiverse labels "
  "(R6-125) reported for non-census own cases.",
  "Fixed n per case; no interim looks; a case whose planted controls fail is reported invalid, not re-run.", "offline",
  "Any non-census `own` case upheld after Holm within its claim, or any `own` census case with a counterexample "
  "(cited cases inherit their owning entry's falsifier and are not counted again).",
  "The paper may cite, per claim, the counterarguments rejected at their margins with intervals and replay coverage.",
  "Inconclusive cases are listed with their MDE; the paper keeps those concessions as stated and says the test could "
  "not decide at this n.",
  "Upheld cases generate concession or narrowing proposals keyed to the claim reason for the research lead; the "
  "paper reports them as upheld counterarguments.",
  seeds=REPLAYSEEDS)

X(38, "Joint entailment of claim reasons on shared fixtures",
  "Do each claim's reasons hold together on the same units, as its 'Jointly' clause asserts, and do the reasons "
  "jointly entail the claim-level outcome where one is measurable?",
  ["C01-R3", "C02-R2", "C06-R2", "C07-R4", "C13-R4", "C14-R1", "C15-R4", "C16-R3", "C17-R4", "C18-R3", "C20-R4"],
  [R + "135"],
  "Per claim in the R6-133 map (C01, C02, C06, C07, C13, C14, C15, C16, C17, C18, C20): every reason's check and the "
  "claim-level outcome measured on the same units. Baselines: the product of marginal pass rates (independence) and "
  "a unit-label permutation (2,000 draws) for dependence; for C14 the conditional comparison of pools with and "
  "without objective conflict; for C18 albums without a shared bible. Positive control: a planted table where "
  "reasons pass on disjoint units must be reported as not jointly supported.",
  "Song claims: 24 briefs x 5 seeds = 120 units clustered by brief (cluster bootstrap, 10,000 resamples). C07: 8 "
  "workspaces x 30 proposal sequences. C18: 12 four-track albums per arm. C06: repair cases with stored responses "
  "(replay; count reported). C20: every E38 run. With 120 units in clusters of 5 and ICC 0.3 (design effect 2.2) the "
  "effective n is about 55; a gap rate of 0 then has a one-sided 95% upper bound of about 0.05, so an observed gap above 0.10 is detectable.",
  "Entailment gap rate per claim with a claim-level outcome (C01, C02, C06, C07, C15, C17): share of units where every "
  "reason passes but the claim outcome fails; and the intersection-union verdict per claim.",
  "Joint pass rate with interval; per-reason marginals; dependence ratio (joint / product of marginals) with "
  "permutation interval; converse gap (outcome passes with some reason failing); C14 conditional difference.",
  "Gap rate: one-sided exact test against 0.10 on cluster-adjusted counts with Wilson and cluster-bootstrap intervals, "
  "Holm across the six gap claims; IUT: every reason's one-sided test at 0.05 against its frozen threshold, no "
  "adjustment within a claim (Berger 1982); dependence descriptive with interval; multiverse labels (R6-125) for unit "
  "aggregation and threshold variants.",
  "Fixed units; no interim looks.", "offline",
  "A claim whose reasons each pass marginally but whose intersection-union test fails, or a gap rate whose upper 95% "
  "bound exceeds 0.10.",
  "The paper may replace a 'Jointly' sentence by the measured joint rate, IUT verdict and gap bound on the frozen fixtures.",
  "The joint rate is reported with its interval and the Warrant says the reasons are shown separately, not together.",
  "Reasons that hold on different units, or a gap above the bound, produce a proposal to rewrite the Warrant (for "
  "example 'R2 and R4 each hold, not on the same briefs') for the research lead.",
  seeds=REPLAYSEEDS)

X(39, "Multiverse re-analysis of the offline Round 6 primaries",
  "How much do the primary results of the offline Round 6 entries depend on defensible analysis choices that were not "
  "the preregistered ones?",
  ["C20-R3", "C14-R4", "C13-R4", "C13-R2"], [R + "128"],
  "Specification curves over the frozen choice dimensions: unit aggregation (seed mean, seed median, first seed only), "
  "zero handling (drop, Pratt), exclusions (as registered, technical failures counted as failures), unknown-value "
  "policy (exclude, pessimistic, incomparable; E11), test (Wilcoxon, sign test, permutation of the mean), interval "
  "(BCa, percentile). Entries: E02, E03, E09, E11 primaries (required) and every other offline entry whose raw data "
  "exist when E39 runs (listed in the manifest). Baseline: the frozen primary specification. Positive controls: a "
  "planted robust and a planted fragile table.",
  "Every specification of the full factorial (at most 2 x 3 x 2 x 3 x 3 x 2 = 216 per primary; above 512 a seeded "
  "stratified sample of 512) over the stored raw data; no new CLI run. Joint permutation test with 2,000 draws per "
  "primary (Monte Carlo SE of p at 0.05 about 0.005).",
  "Share of specifications agreeing in sign with the frozen primary result, per primary (robust >= 0.9 with joint "
  "p < 0.05; fragile < 0.5).",
  "Share significant; median effect and its range; the single choice dimension that moves the effect most; outcome "
  "label changes (support/null/contrary) across specifications.",
  "Descriptive specification curves; Simonsohn-style joint test by sign-flip or label permutation; Holm across the four "
  "required primaries for the joint tests; other entries descriptive. The frozen primary outcome is never replaced.",
  "Stop after every available primary is analysed; no early stop.", "offline",
  "Any required primary labelled fragile (fewer than half of its specifications agree in sign).",
  "The paper may state that each named primary is robust across the declared analysis choices, citing the share.",
  "Mixed labels are reported per primary; the paper adds the choice dimension that moves the effect next to the result.",
  "Fragile primaries are reported as fragile beside their frozen outcome, and claims citing them are proposed for "
  "narrowing.",
  excl="No exclusion beyond those of the source entries; a source entry whose raw data are missing or fail their "
       "manifest hash is `not_run` in E39 and listed; no exclusion based on a metric value.",
  seeds=SIMSEEDS.replace("no CLI run", "re-analysis of stored raw data only (hash-checked against each source "
                         "manifest), no CLI run"))

X(40, "Statistics tooling calibration by simulation",
  "Do the Round 6 statistics tools keep their nominal error rates at the sample sizes and cluster structures Round 6 "
  "uses, and does the deviation report find every planted deviation class?",
  ["C20-R3", "C13-R4"], [R + "127"],
  "Simulation with known truth. Cells: n in {12, 24, 48} independent units and 120 units in 24 clusters (ICC 0.1, 0.3); "
  "distributions normal, t with 3 df, lognormal, discrete with ties, zero-inflated paired differences (25% zeros, the "
  "Round 5 S13 shape); true effects 0, the margin, twice the margin. Methods: BCa and percentile bootstrap for "
  "Hodges-Lehmann shift and rank-biserial, cluster bootstrap, Wilson, Newcombe paired and unpaired, TOST (R6-122), "
  "Holm and BH on the frozen registry's family sizes with Gaussian-copula dependence (rho 0, 0.5), the R6-121 power "
  "calculator, the R6-125 multiverse labels, and the R6-126 deviation report on ten planted classes plus 20 clean runs. "
  "Baseline: nominal rates; Round 5 case-level Wilson on the D4 shape as the known-bad comparison.",
  "Bootstrap cells (n = 24 and 120 clustered only): 1,000 replications x 999 resamples (Monte Carlo SE of coverage at "
  "0.95 about 0.007, enough against the 0.93 tolerance); closed-form cells: 20,000 replications (SE about 0.0015); "
  "power checks: 10,000 replications per design point. Compute cap: Hodges-Lehmann by O(n log n) selection; expected "
  "about 12 to 16 core-hours (3 to 4 hours wall at 4 workers), projected from a one-cell pilot; above 24 hours wall "
  "the bootstrap cells drop to 500 x 999 as a logged deviation.",
  "Minimum coverage of 95% intervals across the default methods at the Round 6 sizes (n = 24 and 120 clustered).",
  "TOST type I error at true effect = margin; Holm FWER and BH FDR; |computed - simulated power|; multiverse "
  "false-fragile and false-robust rates; deviation recall (planted classes found) and false alarms on clean runs; "
  "coverage of the case-level interval on the D4 shape.",
  "Monte Carlo estimates with binomial Wilson intervals; each check compared with its tolerance (coverage >= 0.93; "
  "type I and FWER <= 0.055; power error <= 0.03; deviation recall 10/10 with 0 false alarms); no hypothesis test "
  "across cells (calibration, not inference).",
  "Fixed replication counts; no early stop.", "offline",
  "A default method's coverage below 0.93, TOST type I error or Holm FWER above 0.055, power error above 0.03, or a "
  "planted deviation class missed.",
  "The method section may say the Round 6 intervals, equivalence tests, corrections and power figures were checked "
  "by simulation at the sizes used, naming the cells.",
  "Not applicable (calibration census); an incomplete grid is reported as incomplete and uncovered cells are named.",
  "The failing method is replaced as the runner default before any confirmatory analysis (logged deviation), and any "
  "result already computed with it is recomputed and listed.",
  excl="No exclusion: every simulated replication counts; a replication that raises an error is counted as a failure "
       "of its method and listed.",
  seeds=SIMSEEDS)
