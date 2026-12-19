# Quickstart: harmonicity dial

1. Build target `harmonicity_dial_check`.
2. `ctest --preset agent-ninja-release -R "^core\.melody\.harmonicity_dial$"` → `harmonicity_dial_check: OK`.
3. `ctest -R "^catalog\."` to confirm the catalog fixtures list the parameter.
