# Quickstart: validating MG-944

Prerequisites: M1 framework, MG-942 R1/R8, MG-943 inputs_read on the branch; MG-913, MG-923, G7a/G7b, G1 on main.
Build slot only; this planning step is doc-only.

1. `mg_evidence entry describe --entry E56|E58 --json`: constants with old values; nothing overridable.
2. `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e(56|58)$"` through the build token: descriptive-only and
   funnel pinned tests, refusals, key presence, failing-verdict cases.
3. `ctest ... -R "^research\.r6_e(56|58)$"`: old tests on the oracle export.
4. `mg_evidence equiv run --entry E56|E58 --inputs planted` (all fields) and the I run on the recorded corpus with the
   statistic-bearing files skipped (intermediates only); reports equivalence/e56.md and e58.md with no I-input outcome.
5. `freeze --check` OK. Never `--bin-root`, registered runs or the holdout; prune out/r6-holdout before any search.

## Implementation record (2026-12-07, slot 1): parked

- T001 divergence: when group M5 started (branch base main 19d282eb1), MG-913 (corpus census/read) was not on main and
  MG-943's `inputs_read` envelope (T003) is parked with E04. E56 and E58 read the MG-286 corpus through those
  commands, so nothing of MG-944 was implemented: the old Python stays the E56 and E58 analysis, and research.r6_e56 and
  research.r6_e58 are unchanged. MG-913 reached main later (c4cffbeea, the G6 merge), after E39, E32 and E50 were done;
  reversible lead decision: the group hands MG-944 back for a follow-up slot rather than overrun this one. Every task
  of tasks.md stays open; the specs, plan, contracts and checklists (0 unchecked) are ready for implement.

## Implementation record (2026-12-07, slot 1, resumed): implemented

- MG-913 reached main (c4cffbeea) and was merged in; E58 and E56 are implemented (e58.cpp, e56.cpp, step lists of 77
  and 74 lines), proven by research.r7_equiv_e58 (97 checks) and research.r7_equiv_e56 (90 checks) on dev, synthetic
  and planted inputs only, with the real-binary dry runs. The old tests run on the oracle export (19d282eb1).
- Divergence: the recorded MG-286/375/642 sources are being regenerated (X38, deviation item 23); the I comparison
  (T013) waits for them and the old census is not read as current.
- Found on the real D run: the snapshot result carries sha256 and written under `result.output`; both entries read them
  there (research.md U6 and the contracts updated).
