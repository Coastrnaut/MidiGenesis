# Quickstart: validating MG-943

Prerequisites: M1 framework and MG-942's shared R1/R8/T005 on the branch; MG-913 corpus commands, G7a/G7b, G1 on main.
Build slot only; this planning step is doc-only.

1. `mg_evidence entry describe --entry E50|E04 --json`: constants and old values; only the listed names overridable.
2. `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e(50|04)$"` through the build token: pinned (four arms,
   repairer pin, refused planting excluded from the primary, related pairs never negatives), refusal, key-presence and
   failing-verdict cases.
3. `ctest ... -R "^research\.r6_e(50|04|32)$"`: old tests on the oracle export (load path only).
4. `mg_evidence equiv run --entry E50 --inputs synthetic` and `--entry E04 --inputs dev|planted` with `--dev-bin`;
   reports equivalence/e50.md and e04.md, including the E04 pre-run-row gap (research S8).
5. `freeze --check` OK; frozen text unchanged. Never `--bin-root`, registered inputs, the R6-004 songs or the holdout;
   prune out/r6-holdout before any search under out/.
