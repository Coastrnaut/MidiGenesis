# Quickstart: MG-2639

1. Build `mg_core_tests` (build token, `--target`).
2. `ctest --preset agent-ninja-release -R "^core\.(mg2639_cadence_evidence|r6_cadence_realised|r6_tension_realised)$"`.
3. Expect: every planted cadence has evidence with its key, section and phrase; each deciding note is found in the
   compiled song; outcomes recomputed from the notes equal the reported ones; the MG-673 tests pass unchanged.
