# Quickstart: check the box

1. Build the target `mg_studio_tests` (preset `agent-ninja-release`).
2. Run `ctest --preset agent-ninja-release -R "backlog\.cap_0032\.ac02|test_provider_entrypoints|test_studio"` with `QT_QPA_PLATFORM=offscreen`.
3. Expected: all pass. With the plants of tasks T005 the test `backlog.cap_0032.ac02_show_selected_provider_plan_option` fails.
