# Quickstart: MG-1061

1. Build `agent-ninja-release` through the build token (MG-1059 and MG-1060 implemented in the branch).
2. ctest through the test token `-R "^core\.(region_context|regen_scope)"` - expect `region_context_check: OK`.
3. Expected: SC-001..SC-004 of spec.md.
