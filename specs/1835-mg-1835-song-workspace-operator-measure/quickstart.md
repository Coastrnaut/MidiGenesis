# Quickstart: MG-1835

1. Build `mg_core_tests` (Release).
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0330\.ac01_" --timeout 900`.
3. Rerun `-R "^core\.workspace_(autosave|durability)_standalone$|^core\.mg2447"` (existing save checks unchanged).
