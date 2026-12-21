# Quickstart: MG-3103

1. Build `mg_core_tests` (through the build token, `--target mg_core_tests`).
2. Run `ctest --preset agent-ninja-release -R "^core\.bench_(turns_full|cell_turn)_diagnostics$"` through the test token.
   Both pass; the new one prints the counted and listed diagnostics of the long turn and the five refused faults.
