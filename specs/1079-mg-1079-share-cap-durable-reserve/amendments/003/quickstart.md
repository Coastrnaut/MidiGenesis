# Quickstart: MG-1079 amendment 003

All steps offline, 0 sends, no key file. Builds and tests run through the token pools (CLAUDE.md slot rules), never in
a quiet window.

1. Build Release (`agent-ninja-release`).
2. `ctest --preset agent-ninja-release -R "^core\.budget_journal_faults$" --timeout 900` → passes; the log lists every
   case (race x20, cap exact and short, four crash points, half line, five write faults, corrupt line, killed child,
   price change, overflow, 429 versus spend refusal, block grant and three block refusals, remainder release,
   invariant read-out) and `sends 0`.
3. `ctest ... -R "^ne6\."` → the NE6 tests pass with the applied journal (MG-1150 T025/T026).
4. Regression: `ctest ... -R "^(core\.budget_|core\.util_run_bounded_|test_real_validation_budget|governance\.qt_free_core)"`.
5. B2 record: run the built `mg_budget_journal_check --zero-send-fixture <fixture journal>` and write its output to
   `evidence/b2-zero-send.md` (research R8).
