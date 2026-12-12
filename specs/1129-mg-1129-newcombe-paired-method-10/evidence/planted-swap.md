# MG-1129 planted swap check (T021), 2026-12-11, slot-8 on feat/mg-1136-1142-kit-daw (main a83bbcbd9 merged)

Local, not committed: `paired_risk_difference_m10` in scripts/experiments/stats.py was changed to call the shared body
with `corrected=False` (plain phi, method 8), then restored with `git checkout -- scripts/experiments/stats.py`.

- `python -I tests/r6/stats/test_effects.py` (governance.r6_stats_effects): unmodified `r6_stats_effects: OK (90 rows
  checked)`; planted: 5 Table III method-10 rows fail (for example [20, 12, 2, 16]: got [0.0618, 0.3242]) and the
  section-36 golden fails (0.0618..0.3242 vs 0.0562..0.3292).
- `python -I tests/r6/stats/test_tost.py` (governance.r6_stats_tost): planted: `r6_stats_tost: 6 failure(s)`.
- C++ side: the oracle contract carries the committed planted case planted/newcombe_m8_high.json (method-8 numbers
  under the method-10 oracle id), which oracle.stats_methods_contract must reject; the native parity rows with
  `newcombe_method` 10 compare the product's pairedRiskDifferenceM10 with the oracle's method-10 goldens
  (governance.r6_stats_parity_native), so a plain-phi body fails there too.
