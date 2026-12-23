# Quickstart: MG-2416

1. Build `mg_core_tests` and `metric_tool` (agent-ninja-release, through the build token).
2. `ctest --preset agent-ninja-release -R "^backlog\.r8_143\.ac0[1-6]$"` -> 6 pass.
3. Rebuild the check with `-DMG2416_PLANT=acNN` for each case -> that case fails.
4. `ctest -R "^(metric|localization)"` and the existing motif search tests -> unchanged outputs.
