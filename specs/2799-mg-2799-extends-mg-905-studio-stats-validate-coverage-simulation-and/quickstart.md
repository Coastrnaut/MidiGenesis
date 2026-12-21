# Quickstart: MG-2799

Prerequisite: `mg_repo_check` built through the build token (`--target mg_repo_check`).

1. `mg_repo_check stats-entry-parity --root .` -> exit 0, three UNCOVERED lines (kendall_tau_b, permutation_test,
   tost) and "every method covered: no".
2. `mg_repo_check stats-entry-parity --self-test` -> `stats-entry-parity self-test: OK (10 cases)`.
3. `ctest --preset agent-ninja-release -R "^backlog\.r8_526\.ac0[12]$"` -> both pass.

Expected outcomes and formats: [contracts/stats-entry-parity.md](contracts/stats-entry-parity.md).
