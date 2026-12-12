# Quickstart: MG-1232

1. Build Release (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "catalog\.lab_shortlist_classes"` - both entries pass: the product-threshold
   run prints two class rows and `inversion pair kept: yes`; the planted run (threshold 1.01) exits 1 with
   `inversion pair kept: no (FAIL)` (registered WILL_FAIL with a fail-text check).
3. `ctest -R "catalog\.discovery_lab$"` - committed cycles still reproduce.
