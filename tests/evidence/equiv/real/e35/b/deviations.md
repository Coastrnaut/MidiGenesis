# Deviations E35

- E35 method note: the entry names an independent Python oracle; the MG-698 oracle is C++ inside the studio build, written from the schema keyword definitions only and self-tested by governance.r6_fuzz_oracle_selftest.
- E35 method note: typed-error coverage is not_estimable (the fuzz report carries no error code per rejection).
- E35 method note: the MG-199 baseline rates are not_estimable (its 48 seeded cases run inside the core test binary; no studio command reports them).

<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry E35 sha256 225a94499683dca92aae9d8d1c2e09d3b096a2212c4a0496570b903d09aa6d54 is frozen in scripts/experiments/frozen.json of this repository (driving commit 9dd4c6bb8a49f20ddaf568e3653e797c414df502, run started 2000-01-01T00:00:00+00:00); no third-party registry was used.

- D6 (major) analysis_committed_after_start: analysis folder last committed 2026-12-06T11:20:45Z, run started 2000-01-01T00:00:00Z

Not declared (not checked): arms (D1, X1); intervals (D3); unit (D4); fault_classes (D5); predictions (D8); parameters (D9); registration (D10); exclusion_rules (X2); primary_metric (X4); max_units (X5); seeds (X6)
<!-- mg-deviation-report:end -->
