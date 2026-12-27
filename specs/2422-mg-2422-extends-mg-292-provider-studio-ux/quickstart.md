# Quickstart: MG-2422

Prerequisite: an agent Release build (`agent-ninja-release`) of mg_core_tests.

1. `ctest --preset agent-ninja-release -R "^backlog\.r8_149\.ac01(_planted)?$"` -> the shipped journey passes (8/8 steps,
   at most 16 actions, offline words); each planted broken journey and the MG-292-era catalogue entry fail with their
   code and step (contracts/offline-journey.md).
2. Regression: `ctest -R "^core\.(composer_access|shell_settings|shell_levels|shell_review_hub)$"` pass after the
   catalogue edit.
3. Governance: `ctest -R "^governance\.(interface_index|r6_test_honesty)$"`.
Nothing is contacted. The live window walk (`backlog.r8_149.ac01_window`) belongs to the GUI split.
