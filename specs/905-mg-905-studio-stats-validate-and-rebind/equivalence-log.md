# Equivalence log: `studio stats validate` and the re-binding (MG-905, FR-013)

stats.py and its validation functions are unchanged and stay the parity oracle (`git diff main --
scripts/experiments/stats.py` is empty). Inputs: the MG-721 reference files (tests/r6/stats/reference), the committed
coverage record (tests/r6/stats/cluster_bootstrap_coverage.json) and planted copies (dev, synthetic and planted only).

## Per-id binding table (scripts/experiments/validated_methods.json, written by `studio stats validate`)

| id | stats.py oracle | C++ function | command | cases | status |
|---|---|---|---|---|---|
| bh_fdr | bh | `mg::xstats::bh` | `studio stats adjust` | 4 | validated |
| cluster_bootstrap_ci | cluster_bootstrap_ci | `mg::xstats::clusterBootstrapCi` | `studio stats bootstrap` | 1 | validated |
| cluster_mean_t | cluster_mean_t | `mg::xstats::clusterMeanT` | `studio stats association` | 3 | validated |
| cohen_kappa | cohen_kappa | `mg::xstats::cohenKappa` | `studio stats association` | 3 | validated |
| exact_binomial | binomial_exact | `mg::xstats::binomialExact` | `studio stats proportion` | 5 | validated |
| exact_mcnemar | mcnemar_exact | `mg::xstats::mcnemarExact` | `studio stats proportion` | 8 | validated |
| fisher_exact | fisher_exact | `mg::xstats::fisherExact` | `studio stats proportion` | 5 | validated |
| hodges_lehmann | hodges_lehmann | `mg::xstats::hodgesLehmann` | `studio stats paired` | 3 | validated |
| holm | holm | `mg::xstats::holm` | `studio stats adjust` | 2 | validated |
| icc_oneway | icc1 | `mg::xstats::icc1` | `studio stats association` | 3 | validated |
| kendall_tau_b | kendall_tau_b | `mg::xstats::kendallTauB` | `studio stats association` | 2 | validated |
| mann_whitney_auc | auc_mann_whitney | `mg::xstats::aucMannWhitney` | `studio stats association` | 2 | validated |
| percentile_bootstrap_ci | percentile_bootstrap_ci | `mg::xstats::percentileBootstrapCi` | `studio stats bootstrap` | 1 | validated |
| permutation_test | permutation_test | `mg::xstats::permutationTest` | `studio stats paired` | 2 | validated |
| rule_of_three | rule_of_three | `mg::xstats::ruleOfThree` | `studio stats proportion` | 4 | validated |
| sign_test | sign_test | `mg::xstats::signTest` | `studio stats paired` | 4 | validated |
| spearman | spearman | `mg::xstats::spearman` | `studio stats association` | 2 | validated |
| tost | tost_paired | `mg::xstats::tostPaired` | `studio stats paired` | 2 | validated |
| wilcoxon_signed_rank_exact | wilcoxon_signed_rank | `mg::xstats::wilcoxonSignedRank` | `studio stats paired` | 4 | validated |
| wilson_ci | wilson | `mg::xstats::wilson` | `studio stats proportion` | 5 | validated |

cluster_bootstrap_ci: min_clusters 12 from the coverage record. Each id has exactly one
deviation entry {id, date 2026-12-07, reason (the fixed text of the Clarifications), old "stats.py:<oracle>", new
"mg::xstats::<function>"}; `notes.ported` names the MG-903/MG-904 functions with their parity tests.

## Simulation byte comparison

`mg::xstats::runSimulation()` (4 threads, chunks of 50, betavariate/gammavariate ported from CPython 3.12 and pinned in
tests/r6/stats/r7/pins/rng.json) reproduces tests/r6/stats/cluster_bootstrap_coverage.json byte for byte
(`pyJsonDumps(record, 1) + "
"` against the committed file with CRLF removed): core.r7_stats_validate, 9.0 s for the
16 cells x 1,000 replications x 999 resamples (SC-003: under 5 minutes).

## Switch

| commit | sha | tests (all passed) |
|---|---|---|
| before the switch | 64f992365 | governance.r6_runner_refuses_unvalidated_method, governance.r6_runner_method_gate (plus cli.r7_stats_validate, core.r7_stats_validate) |
| the switch (one commit: validated_methods.json, governance.r7_stats_binding, test_validation.py per-id oracle comparison) | 4a8e939cf | governance.r6_runner_refuses_unvalidated_method, governance.r6_runner_method_gate, governance.r6_stats_reference_values, governance.r6_stats_cluster_bootstrap_sim, governance.r7_stats_binding |

No commit binds an id to a function without a validated function: the C++ functions were validated (core.r7_stats_validate
green) before the switch commit, and the switch commit holds the file and its guards together.

## Parity coverage

governance.r6_stats_parity prints "covered 20/20 validated ids" and lists the 19 ported power and multiverse functions;
a planted drop of fisher_exact's cases is reported (self-check).
