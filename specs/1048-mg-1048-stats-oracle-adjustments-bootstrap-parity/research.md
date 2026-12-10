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
- Case sources: `tests/r6/stats/reference/<id>.json` (13 ids), `tests/r6/stats/r7/cases/*.txt` and `data/*.json` for
  the same methods, the runtime pins under `tests/r6/stats/r7/pins/` that name these methods.
- Tolerances: counts, decisions, discrete p exact; continuous at max(4 ULP, relative 1e-12) via the oracle's
  test-only number comparison (MG-1047 tolerance classes `exact`, `rel:1e-12`, plus `ulp:4`).
- Planted product values: one per group (paired, exact, proportion, adjust, bootstrap), changed in the driver's copy.
- Not-in-oracle list: the 8 MG-721 ids not in the oracle and BCa, each with a reason line.
- Logs: `<evidence>/parity-<group>.log`, `<evidence>/mutation-<group>.log`.

## R5 Registration (S11)
- `governance.r6_stats_parity_native` in tests/governance/CMakeLists.txt next to the Python test, with
  `SKIP_REGULAR_EXPRESSION` not used for the native comparison (the Python leg's Not Run is printed, the test still
  passes or fails on product-versus-native).

## R6 Guard (S18)
- Add the new sources to the strict-folder rules automatically (they sit in `tests/oracles/stats_methods`); add
  `src/analysis/experiment_stats*.cpp` bootstrap/adjust files to the constant comparison set if not already there.
