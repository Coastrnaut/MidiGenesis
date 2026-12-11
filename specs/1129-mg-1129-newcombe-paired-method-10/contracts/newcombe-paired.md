# Contract: Newcombe paired intervals (MG-1129)

## Python (scripts/experiments/stats.py)
- `paired_risk_difference(a, b, c, d, level=0.95)`: Newcombe 1998 method 8 (plain phi). Unchanged output.
- `paired_risk_difference_m10(a, b, c, d, level=0.95)`: method 10 (corrected phi numerator). Same row shape; method
  `newcombe_paired_score_m10`.
- `tost_paired_proportions(a, b, c, d, margin, newcombe_method=8)`: 8 -> unchanged row (method
  `newcombe_paired_score_tost`); 10 -> intervals from method 10, method `newcombe_paired_score_m10_tost`; other values
  -> ValueError naming `newcombe_method`.

## C++ (include/midigenesis/analysis/experiment_stats.h)
- `Json pairedRiskDifference(a, b, c, d, level = 0.95)`: method 8, unchanged.
- `Json pairedRiskDifferenceM10(a, b, c, d, level = 0.95)`: method 10, equal to the Python function on every field.

## CLI `studio stats proportion`
- New optional param `newcombe_method` (integer, enum [8, 10], paired form only). Absent or 8: output byte-identical
  to before. 10: `risk_difference` is the method-10 row. Non-integer, other values or another form: exit 2, usage
  error naming `newcombe_method`.

## Oracle `mg_oracle_stats_methods`
- `newcombe_paired_score {a, b, c, d}` -> {diff, low, high, phi}: method 10 at 95%.
- `newcombe_paired_score_m8 {a, b, c, d}` -> same fields: method 8 at 95%.
