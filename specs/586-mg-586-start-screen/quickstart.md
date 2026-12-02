# Quickstart: validate MG-586

Prerequisites: Release build and core-only Release build of the worktree.

1. Rules (Qt-free): `ctest --preset windows-msvc-core-release -R "core\.shell_start_screen"` -> `shell_start_screen_check: OK`.
2. Dialog and journeys (offscreen): `ctest --preset windows-msvc-release -R "^test_start_screen$"`; the log prints the
   counted actions per journey (AI with labelled mock flow, offline).
3. No connection with the screen shown: `ctest --preset windows-msvc-release -R "release\.offline_pre_acceptance"`.
4. Regression: `ctest --preset windows-msvc-release -R "test_first_run_accessibility|test_simple_mode|test_shell_parity|ux\.capability_map|core\.shell_"`.

See [contracts/start-screen.md](contracts/start-screen.md) and [data-model.md](data-model.md).
