# Quickstart: MG-885

From the slot root, through the build token (see CLAUDE.md slot rules):

1. Build Release: `cmake --build --preset agent-ninja-release`.
2. Run: `ctest --preset agent-ninja-release -R "^(core\.r6_theory_cadence_checker|core\.r6_theory_cadence_modes|core\.r6_theory_chord_labeller|core\.r6_seam_metrics|governance\.r6_seam_contract_frozen)$"`.
3. Expect: all pass; `core.r6_seam_metrics` reports 24 of 24 R6-004 songs out of `diagnostic_unquantised` under V2;
   the freeze check prints `OK (53 self-test cases)` with 2 deviation entries, chain verified.
