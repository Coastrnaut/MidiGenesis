# Quickstart: MG-1741

Build: `mg_studio_tests` (and `sample_extension`, a dependency) through the build token.

Run: `ctest --preset agent-ninja-release -R "^(test_edit_without_worker|backlog\.cap_0272\.ac01_edit_without_worker|test_studio)$"`

Expected: the edit-without-worker slots pass; test_studio's MG-120 extension test still passes.

Fail checks (planted, reverted after):
1. `generateFromExtension` without the stopped check: the refusal code is `extension.not_enabled` and the test fails.
2. The Tools menu remark skipped: the menu text and status tip checks fail.
