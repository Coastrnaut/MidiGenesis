# Quickstart: validating MG-890 (implementation phase only, after the owner approves seam deviation 3)

Prerequisites: the owner's approval of seam deviation 3 recorded in tasks.md T001; MG-885 on main; a warm build slot
prepared by the lead (Ninja agent preset). Never run any seam, cadence, key or analyze command on boundary-aware
output of the R6-004 songs or on E17 variants before the deviation 3 commit (research conditions 2 and 3).

1. Deviation commit check (code unchanged):
   `ctest --preset agent-ninja-release -R "^governance\.r6_seam_contract_frozen$"` passes with the three-entry chain.
2. Build and run the feature tests (through the build token wrapper of CLAUDE.md):
   `ctest --preset agent-ninja-release -R "^(core\.r6_theory_cadence_checker|core\.r6_theory_cadence_modes|core\.r6_theory_chord_labeller|core\.r6_theory_cadence_sep1|core\.r6_seam_metrics|governance\.r6_seam_contract_frozen)$"`
   Expected: all pass; `core.r6_theory_cadence_sep1` prints the default-mode R6-004 census (0 `diagnostic_polyphonic`,
   separated tracks per song) and `core.r6_seam_metrics` prints the fixture report hash for deviation 3.
3. Write the code map and `fixture_reports_sha256` into deviation 3; rerun step 2.
4. `git merge main`, then the full Release suite: `ctest --preset agent-ninja-release -j 8 --timeout 900`.

Contracts: [cadence-sep1.md](contracts/cadence-sep1.md), [seam-deviation-3.md](contracts/seam-deviation-3.md).
