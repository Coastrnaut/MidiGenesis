# Quickstart: `studio stats proportion` (MG-900)

Build Release through the build token (CLAUDE.md slot rules), then from the slot root (B = build/windows-msvc-ninja/Release):

1. Library against the reference files: `ctest --preset agent-ninja-release -R r7_stats_proportion` (core and cli).
   Expected: `r7_stats_proportion: OK` with every case of exact_mcnemar, exact_binomial, fisher_exact, rule_of_three
   and wilson_ci passing.
2. Parity with stats.py: `ctest --preset agent-ninja-release -R r6_stats_parity`. Expected: OK line counting the
   proportion values equal to stats.py and the planted perturbation reported.
3. By hand: `QT_QPA_PLATFORM=offscreen $B/midigenesis_studio_core.exe studio stats proportion --params '{"a": 10,
   "b": 7, "c": 2, "d": 11}' --json` prints the McNemar, risk-difference and odds-ratio blocks (contracts/).
4. Refusal: `--params '{"k": 5, "n": 3}'` exits 2 `studio.usage.params`.
