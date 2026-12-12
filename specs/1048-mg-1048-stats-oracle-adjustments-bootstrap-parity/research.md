# Research: MG-1048

## R1 Sources
- Holm 1979 (step-down, adjusted p_(i) = max_{j<=i} min(1, (m-j+1) p_(j))); Benjamini and Hochberg 1995 (step-up,
  adjusted p_(i) = min_{j>=i} min(1, m p_(j) / j)); Efron and Tibshirani 1993 (percentile interval); MG-721 contract
  text for argument names, the quantile rule and the cluster resampling unit. O'Neill 2014 (PCG32 XSH RR 64/32,
  multiplier and increment as published; the paper's sample output for its demo seed as the test vector).
- R2 (separate method): adjustments have one practical method; independence by authorship and goldens (Holm's worked
  example). Bootstrap exact mode checks arithmetic on the product's own draws (different from regenerating them);
  Monte Carlo uses a different generator family than the product.

## R2 Ties
- Sort by (p, original index) stable; adjusted values mapped back to input order; equal p give equal adjusted values
  after the monotone pass.

## R3 Monte Carlo tolerance (declared before any run)
- Per bound: |mc - exact| <= max(0.02 x exact interval width, 3 x SE), SE of the q-quantile by the binomial
  approximation on the exact distribution: SE = sqrt(q(1-q)/B) / f(x_q), with f estimated as the exact probability
  mass of the bucket containing x_q divided by the gap to its neighbours. Seeds fixed (`20261209`, stream 54), B =
  200,000.

## R4 Parity driver
- Legs: product via `midigenesis_studio_core stats <method> --in <json>` and `mg_core_tests r6_stats_parity` (as the
  existing Python test calls them); Python leg through the same call surface `tests/r6/runner/test_stats_parity.py` uses, only on the pinned CPython
  (`pins/crt.json` "python"), otherwise reported Not Run; native leg `mg_oracle_stats_methods`.
- Case sources: `tests/r6/stats/reference/<id>.json` (13 ids incl. `icc_oneway`), the R7 BCa captures
  `tests/r6/stats/r7/captures/bootstrap-bca*.json` (compared only with exported indices and >= 20 non-zero), `tests/r6/stats/r7/cases/*.txt` and `data/*.json` for
  the same methods, the runtime pins under `tests/r6/stats/r7/pins/` that name these methods.
- Tolerances: counts, decisions, discrete p exact; continuous at max(4 ULP, relative 1e-12) via the oracle's
  test-only number comparison (MG-1047 tolerance classes `exact`, `rel:1e-12`, plus `ulp:4`).
- Planted product values: one per group (paired, exact, proportion, adjust, bootstrap), changed in the driver's copy.
- Not-in-oracle list (amended, research interim ruling and protocol review S5): the 7 MG-721 ids not in the oracle with
  research's ruling as reason, plus one line per public function declared in `experiment_stats.h` and
  `paired_stats.h` (declarations only), mapped to an oracle method or listed with a reason; the BCa fallback-band
  product finding.
- Logs: `<evidence>/parity-<group>.log`, `<evidence>/mutation-<group>.log`.

## R5 Registration (S11)
- `governance.r6_stats_parity_native` in tests/governance/CMakeLists.txt next to the Python test, with
  `SKIP_REGULAR_EXPRESSION` not used for the native comparison (the Python leg's Not Run is printed, the test still
  passes or fails on product-versus-native).

## R6 Guard (S18)
- Add the new sources to the strict-folder rules automatically (they sit in `tests/oracles/stats_methods`); add
  `src/analysis/experiment_stats*.cpp` bootstrap/adjust files to the constant comparison set if not already there.

## R7 BCa (research objection 2026-12-09 via PM)
- Decision: `bca_ci` in `bca.cpp`, statistic mean of paired differences; z0 from the share of resample means strictly
  below the estimate; jackknife acceleration; adjusted levels through `normal.cpp` (Phi via std::erfc, Phi^-1 by
  bisection to 1e-15 relative or 200 halvings); quantiles by the MG-721 rule (FR-014). Fallback to the percentile
  interval of the same resamples when fewer than 20 differences are non-zero or z0 is not finite.
- Sources: Efron 1987 (JASA 82:171-185); Efron and Tibshirani 1993 §14.3; Abramowitz and Stegun 26.2.2 (Phi via erfc).
- R2 case: one method, written from the sources; the product's bcaCi is not read. Known product difference (from
  research, not from product code): product falls back only below 2 units; recorded as a product finding.
- Monte Carlo mode: consistency check only (MC output equals exact mode on the oracle's own exported draws).
- Alternatives: Phi^-1 by a rational approximation (rejected: its long coefficients would be 8+ digit constants likely
  shared with product code and trip the guard; bisection on erfc needs none).

## R8 ICC (research interim ruling 2026-12-09 via PM)
- Decision: `icc_oneway` in `icc.cpp`: one-way ANOVA MSB, MSW, n0 = (N - sum n_i^2 / N) / (k - 1), ICC(1) = (MSB -
  MSW) / (MSB + (n0 - 1) MSW). Sources: Shrout and Fleiss 1979 (Psychol Bull 86:420-428); McGraw and Wong 1996 for n0
  with unequal group sizes. Goldens: Shrout-Fleiss Table 2 (.17 published), the same data to 1e-12 by hand, one
  unbalanced case by hand. Placed in MG-1048 (cluster methods, MG-721 case exists).

## R9 Protocol review (2026-12-09 via PM)
- S3: anchors Holm 1979 and Shrout-Fleiss 1979; bootstrap/BCa hand-only, said so.
- S4: Divergence section shared with MG-1047's PROTOCOL.md (FR-018).
- S5: product census from header declarations only (allowed reading; bodies not opened).
- S9: protocol states the SE formula of R3 is frozen and the 0.02 x width floor is the binding term.

## R10 Index matrix format (T001, 2026-12-10, after merging MG-1042 at e2d88721f)
- Finding: MG-1042 (typed kit definitions, `mg_evidence kit validate | migrate | map | scaffold`) fixes no resample
  index export, and the product exports none: `studio stats bootstrap` draws from its own generator and reports only the
  interval row (MG-902 contract). The spec assumed MG-1042 would fix the format, and it does not.
- Lead decision (reversible, recorded in the commit and reported to the lead): the oracle reads one plain-text format,
  `mg.stats.indices/1`, which a future product export can adopt or which is mapped once one exists. The format is:
  - Line 1: `mg.stats.indices/1 resamples=<B> units=<n>` for the unit bootstraps and BCa, or
    `mg.stats.indices/1 resamples=<B> clusters=<k>` for the cluster bootstrap.
  - Then B rows, 0-based. A unit row is n indices separated by single spaces. A cluster row is k groups separated by
    ` | `, each group `<cluster>: <unit> <unit> ...`, with as many unit indices as that cluster has units (two-stage
    resampling: clusters first, then units within each chosen cluster).
  - `#` lines are comments.
  - Refusals (exit 5): malformed header, a row count other than B, a wrong row length, an index out of range, an
    empty cluster.
- Consequence for US3: product-versus-oracle bootstrap bounds cannot be compared on the product's own draws until the
  product exports them. Parity compares the bootstrap estimate. The bounds are checked by exact mode on hand matrices
  and by Monte Carlo against the MG-721 exact distributions. The missing product export is reported as a follow-up.
- Quantile rule (FR-014): MG-721's contract names it in the analysis seeds table
  (`docs/lab/engineering/rounds/round6/contracts/analyze-seeds.md:29`, `bootstrap` row: `quantile: "type7"`). This is
  Hyndman and Fan 1996 type 7. For sorted values x_0..x_{B-1} and probability q: h = (B - 1) q,
  value = x_floor(h) + (h - floor(h)) (x_floor(h)+1 - x_floor(h)). Bounds are taken at q = alpha/2 and 1 - alpha/2,
  with alpha = 1 - level. The resample statistic is the mean of the resampled units (cluster: of all units in the
  resample).
