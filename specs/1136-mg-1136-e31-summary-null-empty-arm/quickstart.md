# Quickstart: MG-1136

From the slot root, through the build token:

1. Build Release (`agent-ninja-release`).
2. `ctest --preset agent-ninja-release -R "^evidence\.r8_e31_empty_arm$"` - expect `r8_e31_empty_arm: OK`.
3. `ctest --preset agent-ninja-release -R "e31|^evidence\.r7_entries_unit$"` - the existing E31 tests pass unchanged.
