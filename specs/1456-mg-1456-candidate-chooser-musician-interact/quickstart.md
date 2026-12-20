# Quickstart: MG-1456

From the slot root, through the build and test tokens:

1. Build `mg_core_tests mg_studio_tests` (preset agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^(core\.findings\.stage_register_fix|gui\.candidate_browser\.(archive_order|empty_starts_generation)|gui\.approval_inbox\.recovered_separate)$"`
   (Qt tests run offscreen with a timeout through their test properties).

Expected: four passes. See [contracts/interactions.md](contracts/interactions.md) for the behaviour each checks.
