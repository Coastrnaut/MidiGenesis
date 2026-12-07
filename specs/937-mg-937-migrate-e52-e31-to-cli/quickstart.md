# Quickstart: E52 and E31 migration (MG-937)

1. Build through the token (agent-ninja-release).
2. `mg_evidence entry describe --entry E52 --json` and `--entry E31`: compare with the constants census in the reports.
3. `ctest --preset agent-ninja-release -R "^(research\.r7_equiv_e52|research\.r6_e52|research\.r7_equiv_e31|research\.r6_e31)$" --timeout 900`.
4. Reports: docs/lab/engineering/rounds/round7/equivalence/e52.md and e31.md, every field identical; the E52 call map
   (batch rows vs single calls) and the theory_reference sha256 listed.

## Analyze result (2026-12-07)

/speckit-analyze: 14/14 FR and 5/5 SC covered by 24 tasks, 0 critical, 0 high; 2 medium fixed: the kappa pair code is
now (ca+1)*64+(cb+1) so a null key (-1) cannot collide (research R5); T018 maps E31's per-run temporary folder in argv
to one placeholder before the call-log comparison (FR-007). 0 low.

Oracle commit (T001): 1395999ceec5cc5b124f955e6901a96210a1b142 (the `r7_oracle_wave2` export; tests read it from
MG_R7_ORACLE). Tests: `research.r7_equiv_e52`, `research.r7_equiv_e31` (Python equivalence programs).
