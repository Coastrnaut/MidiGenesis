# Quickstart: MG-1046

1. `kit corpus check --corpus resources/kit/corpus/kit-dev-v1.json` → ok, 12 briefs.
2. Run the baseline definition twice (`offline_development`); compare `index.csv` sha256 values → equal.
3. Run `planted_boundary/1` (test build); `kit regress` → `boundary_crossing` and `offgrid_at_boundary` counts > 0.
4. `kit promote --input tests/evidence/kit/promote/record-technical.json` → record written; the `all` use-case input
   → refused `claim_too_broad`.
5. `kit corpus diff` v1 vs `tests/evidence/kit/promote/kit-dev-v2.json` → 2 added, 1 edited.
6. Tests: `ctest --preset agent-ninja-release -R "^evidence\.r8_kit_prom_"` through the test token.
