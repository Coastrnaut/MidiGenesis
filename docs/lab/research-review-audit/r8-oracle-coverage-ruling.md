# Round 8 stats oracle coverage ruling (MG-1047..1050)

Date: 2026-12-09 (EST). Author: research lead (doc-only agent). Asked by the owner through the PM.
Scope: the 9 MG-721 methods the oracle leaves out, the 400 USD study's methods, and four lead defaults.
Inputs read: branch `round8/mg-1047-1050-oracles` at dc8bffd3e (specs 1047-1050), the freeze 3190b5597, origin/main
74acb434b, `scripts/experiments/multiplicity_registry.json` at 3190b5597, the paper, and the study400 design (rev c) and
protocol (rev g). Nothing was built or run. Status: written under a 20-minute wrap-up. Items not checked are marked so.

## 1. What the oracle covers at dc8bffd3e

- MG-1047 (FR-003): `wilcoxon_signed_rank_exact` (zero rules `wilcox` and `pratt`), `sign_test`, `hodges_lehmann`
  (point estimate only), `wilson_ci`, `clopper_pearson_ci`, `rule_of_three`, `exact_binomial`, `exact_mcnemar`,
  `fisher_exact`.
- MG-1048: `holm`, `bh_fdr`, `percentile_bootstrap_ci`, `cluster_bootstrap_ci`. 13 methods in all.
- Not in the oracle (MG-1048 spec.md:113-114, FR-009): `cluster_mean_t`, `cohen_kappa`, `icc_oneway`, `kendall_tau_b`,
  `mann_whitney_auc`, `permutation_test`, `spearman`, `tost`; BCa (spec.md:37: "no committed case").
- Existing check for all 9: only `governance.r6_stats_parity` (C++ port vs `scripts/experiments/stats.py`, with the
  MG-721 reference cases in `tests/r6/stats/reference/*.json`, listed in `validated_methods.json`). The C++ port was
  translated line by line from stats.py (MG-1047 Background), so this check is not independent. BCa (`bca_ci`) has a
  stats.py entry but no MG-721 reference case.

## 2. Per-method table

Registry = `scripts/experiments/multiplicity_registry.json` at 3190b5597 (unchanged in method lists at origin/main as
far as checked; line numbers given where seen). RC1 = registered for the exploratory RC1 runs. E43 and E63 are
`not_run holdout_sealed`, so their uses are future. "Moves a claim" means the method's number is in the entry's
`support_rule`.

| Method | Registered uses | Reported number depends on it? | Independent check today | Recommendation |
|---|---|---|---|---|
| `cluster_mean_t` | E04 (registry:58), E32 (:268), E50: primary one-sided raw p into Holm (support `holm_p < 0.05`); analyses `e04/analysis.py:14`, `e32/analysis.py:19`, `e50/analysis.py:15`. E42 fallback (:339, check). All RC1. | Yes. It is the primary p of three contrast entries and the E42 check fallback. | Python parity only. | **Oracle now** (Round 8). It decides three primaries. A Welch-free one-sample t on cluster means with a cited t CDF is small. |
| `spearman` | E03 primary (support `median_rho > 0.9`, every parameter). E43 primary (per-song signed rho; future, sealed). E44 census, E64 check secondary. Paper: X3 monotonicity (manuscript.md:598, technical-report.md:675, 899). | Yes. E03's support rule reads rho directly. | Python parity only. | **Oracle now**. Primary in an RC1 entry and in the paper. Tie handling (average ranks) needs a tie golden. |
| `mann_whitney_auc` | E59 primary (support `composite_auc > 0.75`; also its fallback, :514, :521). Secondary in E02 (:23), E04 (:61), E32 (:273), E43 (:360). | Yes for E59. Secondary elsewhere. | Python parity only. | **Oracle now**. E59's claim reads the AUC. Needs a ties golden (AUC counts ties as 1/2). |
| `icc_oneway` | E09 check (registry:133; support `composite_icc >= 0.5`). Study400 protocol section 15 (rev14...:738): ICC for the replicate block, reported, not tested. | Yes for E09's check. Descriptive in study400. | Python parity only. | **Oracle now** for E09. Include the unbalanced n0 case (stats.py uses n0 for unbalanced clusters, README:154). |
| `cohen_kappa` | E51 (:455, check) and E52 (:472, contrast), both RC1. In E51 it is the statistic inside the cluster bootstrap (`e51.cpp:549`); in E52 `e52.cpp:196`. Neither support rule reads kappa (E51 precision/recall lower bounds; E52 notes-only accuracy). | Reported as a secondary. No claim moves on it. | Python parity only. The bootstrap around it is covered by `cluster_bootstrap_ci`. | **Oracle before its first registered use as a primary or check.** Low cost; may be added with the E51/E52 switch after the run window. |
| `tost` | E02 (:22), E17, E31 secondary off-target rows; E63 (:205, future, sealed). Paper uses "equivalence" only to say a null is never equivalence (manuscript.md:1332). | Secondary rows only. No support rule reads a TOST outcome. | Python parity plus `governance.r6_stats_tost`. Not independent. | **Oracle before its first registered use as a primary**, and before E63 runs. Note TOST has variants (`tost_proportions`, `tost_paired_proportions`, `tost_correlation`, README:165-166); each needs its own goldens. |
| `permutation_test` | E03, E43, E59 secondaries (:42, :361, :520); E39 census (:321). Paper: permutation null 0.66-0.74 (manuscript.md:679, 1039; X-series harness, not the MG-721 method, not checked). | Secondary only. | Python parity only. | **Oracle before first registered primary use.** Exact enumeration for small n plus a Monte Carlo mode like MG-1048's bootstrap if added. |
| `kendall_tau_b` | E11 only (`e11.cpp:407`, `e.methods`); E11 is census, support `none`, not in any family. Paper: Kendall tau 0.42 (manuscript.md:681, technical-report.md:676, 1066) is X7 evidence; whether it calls the MG-721 method is not checked. | No claim moves on it. | Python parity only. | **No oracle.** Reason: census-only use, never moves a claim. Revisit if a later entry registers it in a family. |
| BCa (`bca_ci`) | No RC1 use: E39 says "bca is not used" (`e39.cpp:88-90`); README:155 calls it a sensitivity figure. Study400: second estimate (mean E) with BCa, percentile fallback below 20 non-zero differences (design 1.2 item 2, :95-101, :684-690; protocol :295-296, :445-449). | Not in RC1. Yes in the 400 USD study (second estimate). | None independent; no MG-721 case. | **Oracle before its first registered use** (study400 P06), together with the fallback rule and goldens at 19 and 20 non-zero differences. |

Summary: oracle now for 4 (`cluster_mean_t`, `spearman`, `mann_whitney_auc`, `icc_oneway`); oracle before first
primary or study use for 4 (`cohen_kappa`, `tost`, `permutation_test`, BCa); no oracle for 1 (`kendall_tau_b`).
"Now" means inside Round 8, as a follow-up feature after MG-1048 (e.g. MG-1048b), not a change to the gated scope.
The RC1 numbers are exploratory, so this is a check after the fact, not a block on the runs.

Not checked in the time given: exact `analysis.py` line refs for spearman, mann_whitney_auc, tost and permutation
uses; whether origin/main's C++ entries (e03.cpp, e32.cpp) change any method list; whether X3/X7 in the paper call the
MG-721 methods or their own harness code.

## 3. Methods the 400 USD study needs (design rev c 1.2, :684-690; protocol rev g :442-449)

| Method | Oracle status at dc8bffd3e |
|---|---|
| Newcombe hybrid score interval, paired proportions (Newcombe 1998 method 10, no CC) | **Not in the oracle.** MG-1047 has Wilson, not Newcombe. Needed before P06. |
| BCa bootstrap, index-based, percentile fallback below 20 non-zero differences | **Not in the oracle** (MG-1048 spec.md:37). Percentile bootstrap is covered (MG-1048), so the fallback leg is covered; BCa and the switch rule are not. |
| Hodges-Lehmann shift, zeros kept | **Point estimate covered** (MG-1047 FR-006, zeros included, matches the design). The Wilcoxon-inverted interval from normal-approximation ranks is **not covered**. |
| Exact Wilcoxon, zeros dropped | Covered (FR-004, `wilcox` rule). |
| Pratt zero handling | Covered (FR-004, `pratt` rule). |
| Holm | Covered (MG-1048). |
| ICC (replicate block, descriptive) | Not covered; see `icc_oneway` above. |

The protocol's line "`mg_oracle_stats` has none of these today" (:448) is now partly stale: Pratt and the HL point
estimate are in MG-1047. Newcombe, BCa with its fallback, and the HL interval remain open. The study400 acceptance
goldens (all-ties case, 19 and 20 non-zero differences, an HL [0, 0] case) should be the goldens of that follow-up.

## 4. Lead defaults

1. **Unverified "as" key profile retired (MG-1049): confirm the outcome, object to the stated reason.**
   - Reason given (MG-1049 research.md:21-22): "unverified" and "no consumer: E51 uses kk, E52 calls
     `estimate_key(..., profile="kk")`".
   - "Unverified" is stale. `g21d-key-profile.md` section 3 verified the `as` values against two independent
     reproductions that cite Albrecht and Shanahan (2013) (MIDI Toolbox `refstat.m`, When-in-Rome), suggested status
     `agreed_implementations`; not checked against the primary appendix.
   - "No consumer" is not right. E52 at the freeze registers an estimator `notes_only_as` with `--profile as`
     (`tools/evidence/entries/e52.cpp:56`). That runs the product key finder, not the Python reference (which E52
     calls with `kk`, `e52/analysis.py:98`). So the `as` arm is a product secondary with no independent check.
   - Ruling: retiring `as` from the oracle is acceptable for now, because the arm is a secondary and moves no claim.
     The retirement text should read "not ported in Round 8: verified by research G21d against two reproductions, not
     the primary table; consumer E52 `notes_only_as` secondary stays without an oracle". If any later entry uses
     `as` in a primary or check, port it with the G21d values (and the AS minor row summing to 0.998, normalized).
2. **Bootstrap index files use only MG-1042's format: confirm.** No second, provisional format means one parser and
   one contract; exact mode then checks the product's quantile arithmetic on the product's own draws (MG-1048
   spec.md:18-27). Implement waits for MG-1042 (spec.md:192). The study400 BCa check (protocol :296, "index-based")
   should use the same format.
3. **E51/E52 call sites unchanged until after the run window: confirm.** E51 and E52 are RC1 entries; their entry
   files are frozen inputs of the runs. MG-1050 tests the boundary on 6 synthetic replay passages only and changes no
   file under `scripts/experiments/e51|e52` (spec.md:13-16, 118). The switch is then a small, tested change after the
   window. Add the `cohen_kappa` oracle (section 2) in the same post-window change if wanted.
4. **Theory parity test (~2,000 Python processes, 1,800 s) only after the run window: confirm.** The grid is 1,976
   runs and reserves 2 processors (MG-1050 spec.md:28). The run plan needs a quiet machine for E06/E29/E41/E46/E49
   (CLAUDE.md freeze transition), and research's own rule is no builds or tokens during RC1 runs. Running it inside
   the window risks the timing entries. It checks the oracle, not an RC1 number, so nothing is lost by waiting.
