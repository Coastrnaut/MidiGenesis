# Quickstart: MG-1509

From a built tree, without a screen (`QT_QPA_PLATFORM=offscreen`):
`ctest --preset agent-ninja-release -R "^(test_loop_region_audition|test_ab_audition|core\.loop_region)$"`

Expected: 3 tests, all passed.
