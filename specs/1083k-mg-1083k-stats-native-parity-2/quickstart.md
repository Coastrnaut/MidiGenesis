# Quickstart: MG-1083k validation

From the slot root, through the build and test tokens (CLAUDE.md slot rules):

1. Build Release (`agent-ninja-release`).
2. `ctest --preset agent-ninja-release -R "^oracle\.stats_methods_contract$"` -> 32 goldens, all planted rejected, all
   refusals.
3. `ctest ... -R "^governance\.r6_stats_parity_native$"` -> OK, 0 disagreements beyond the listed divergences, every
   planted value caught (paired, power, association new plants).
4. `ctest ... -R "^governance\.r8_stats_oracle_coverage"` -> "23 covered".
5. `ctest ... -R "^(governance|docs)\."` -> only the known failures of the brief.
