# Deviations E35

- E35 method note: the entry names an independent Python oracle; the MG-698 oracle is C++ inside the studio build, written from the schema keyword definitions only and self-tested by governance.r6_fuzz_oracle_selftest.
- E35 method note: typed-error coverage is not_estimable (the fuzz report carries no error code per rejection).
- E35 method note: the MG-199 baseline rates are not_estimable (its 48 seeded cases run inside the core test binary; no studio command reports them).

<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry E35 sha256 225a94499683dca92aae9d8d1c2e09d3b096a2212c4a0496570b903d09aa6d54 is frozen in scripts/experiments/frozen.json of this repository (driving commit 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed, run started 2026-12-10T18:41:55Z); no third-party registry was used.

none

Not declared (not checked): arms (D1, X1); intervals (D3); unit (D4); fault_classes (D5); predictions (D8); parameters (D9); registration (D10); exclusion_rules (X2); primary_metric (X4); max_units (X5); seeds (X6)
<!-- mg-deviation-report:end -->
