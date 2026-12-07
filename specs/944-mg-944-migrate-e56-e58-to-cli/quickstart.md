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
