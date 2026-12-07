# Quickstart: MG-929

From the slot root, through the build token (see CLAUDE.md):

1. Build: `cmake --build --preset agent-ninja-release`.
2. Tests: `ctest --preset agent-ninja-release -R "^(core\.r7_check_set|cli\.r7_check_set|core\.r7_check_set_level_mismatch|core\.r7_levels_summary|cli\.r7_levels_summary)$" --timeout 900`.
3. Manual: `studio lab check-set --manifest scripts/experiments/e60/cases.json --regenerate-from e60-cases --json`
   gives outcome `matches`; `studio validity levels --summary rho --recorded tests/r7/validity_sets/fixtures/mg929/recorded.json --min-clusters 3 --json`
   gives the synthetic summary equal to `fixtures/mg929/goldens.json`.
