# Deviations E49

- E49 method note: `studio mgl fuzz` takes at most 5000 cases per call and a grammar or uniform call returns fewer cases than requested; each arm runs successive seeds from 20261203 until the replies' cases add up to 20,000.
- E49 method note: the entry asks 2,000 invalid mutants per class over 10 classes; the studio CLI runs the product's campaign mix and reports only the valid/invalid split, so the invalid count is the campaign's.
- E49 method note: the entry's per-case budget is 2 s; the studio CLI reports only the product's 10 s hard cap (`timeout` findings), so a case between 2 s and 10 s is not seen.
- E49 method note: per-class expected-code match, diagnostic stability, the p99 time slope and shrinking are not reachable through the studio CLI on this build (reported not_estimable).

<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry E49 sha256 04b59980f10feeab4d35992469942364c5c1879104d74e6b49e56436ec54348d is frozen in scripts/experiments/frozen.json of this repository (driving commit 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed, run started 2026-12-12T09:54:56Z); no third-party registry was used.

- X3 (major) undeclared_method: statistics method rule_of_three called, entry declares none (fallback descriptive)

Not declared (not checked): arms (D1, X1); intervals (D3); unit (D4); fault_classes (D5); predictions (D8); parameters (D9); registration (D10); exclusion_rules (X2); primary_metric (X4); max_units (X5); seeds (X6)
<!-- mg-deviation-report:end -->
