# Quickstart: MG-1056
1. Reconfigure after adding the source and test fragment; build through the token.
2. `ctest --preset agent-ninja-release -R "^core\.hook_checks$"` - expect `hook_checks_check: OK`.
3. `ctest --preset agent-ninja-release -R "^(governance|docs)\."`.
