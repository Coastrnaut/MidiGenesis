# Quickstart: MG-735

1. Build `agent-ninja-release` (slot) or `windows-msvc-release`.
2. `ctest --preset windows-msvc-release -R "^(core\.r6_mgl_diag_registry|core\.r6_mgl_diag_quality|governance\.r6_mgl_diag_registry_fresh)"` (3 tests).
3. After changing a diagnostic: `mg_core_tests r6_mgl_diag_registry_fresh <repo> --write` and
   `mg_core_tests r6_mgl_diag_quality <repo> --write`, review the diffs, commit.
