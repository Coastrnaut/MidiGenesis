# Quickstart: MG-1060

1. Build `agent-ninja-release` through the build token (MG-1059 merged in the branch).
2. ctest through the test token: `-R "^core\.regen_(undo|import)"` - expect `regen_undo_check: OK` and
   `regen import oracle: OK`.
3. Expected: SC-001..SC-006 (4 equal identity values after reject-all, equal head after stop, undo hashes equal A,
   stale and out-of-scope refused, hook exact, imported song study-ineligible 3 of 3).
