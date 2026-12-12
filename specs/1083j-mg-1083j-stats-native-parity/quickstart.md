# Quickstart: MG-1083j validation

From the slot root, through the build and test tokens (CLAUDE.md slot rules):

1. Build Release (`agent-ninja-release`).
2. `ctest --preset agent-ninja-release -R "^oracle\.stats_methods_contract$"` -> contract line shows 26 goldens, all
   planted rejected, all refusals.
3. `ctest ... -R "^governance\.r6_stats_parity_native$"` -> OK with 0 disagreements (known divergences listed) and
   planted caught per group including `power`.
4. `ctest ... -R "^governance\.r8_stats_oracle_coverage"` -> "17 covered".
5. `ctest ... -R "^(governance|docs)\."` -> only the known failures of the brief.
