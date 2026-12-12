# Quickstart: MG-1057
1. Reconfigure after adding the source and test fragment; build through the token.
2. `ctest --preset agent-ninja-release -R "^core\.findings_repair$"` - expect `findings_repair_check: OK`.
3. `ctest --preset agent-ninja-release -R "^(governance|docs)\."`.
