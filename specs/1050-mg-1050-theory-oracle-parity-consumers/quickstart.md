# Quickstart: MG-1050

Through the token wrappers (below normal; builds -j 8, tests -j 4 --timeout 1800):

1. Build `mg_oracle_theory` and `r6_theory_voice_checkers_check` (`cmake --build --preset agent-ninja-release --target
   mg_oracle_theory r6_theory_voice_checkers_check -j 8`).
2. `ctest --preset agent-ninja-release -R "^(oracle\.theory_(parity|entry_boundary).*|core\.r6_theory_voice_checkers)$"`.

Expected: parity prints `identical 1976, fallback 0` (any fallback count is reported, not hidden) and `4/4 mutations
disagree`; the boundary prints `6/6 passages` and its two planted cases fail as required (WILL_FAIL pass); the check
test prints `oracle=ran kind=native`.
