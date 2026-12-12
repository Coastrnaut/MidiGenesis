# Deviations E44

- E44 method note: the four engine families are the rules of MG-897 (docs/lab/engineering/rounds/round6/contracts/engine-families.md, fixed before any E44 run): declared, primary, alternate and contrast; 24 songs x 5 seeds x 4 families = 480 realisations in 24 song clusters (MG-801's earlier 120-realisation mismatch no longer applies).
- E44 method note: `studio validity matrix` tabulates the registered metrics that are one number per realisation; the result reports its column count beside the registry size.
- E44 method note: the column-shuffle null uses 1,000 shuffles (seed 20261203) and the duplicated-metric control copies the first kept metric by name; the entry fixes neither.
- E44 method note: the recorded-plan stratum is a point estimate (no interval): plans cluster by prompt and the entry asks only for its effective number beside the primary.
- E44 method note: the bootstrap computes the participation ratio as k^2 over the sum of squared matrix entries, equal to the eigenvalue form (unit diagonal); research.r6_e44 keeps it equal to the toolkit.
- analysis raised RuntimeError: RuntimeError: mg_evidence entry analyze --entry E44: exit None None

<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry E44 sha256 e89739eec0c29c8833523dfaabb0cd588923fda22d122ae59562558c3571091e is frozen in scripts/experiments/frozen.json of this repository (driving commit 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed, run started 2026-12-10T16:44:02Z); no third-party registry was used.

none

Not declared (not checked): arms (D1, X1); intervals (D3); unit (D4); fault_classes (D5); predictions (D8); parameters (D9); registration (D10); exclusion_rules (X2); primary_metric (X4); max_units (X5); seeds (X6)

Not checked: D6 (no git history for the analysis folder)
<!-- mg-deviation-report:end -->
