# Quickstart: validate MG-1076

1. Build (token): `cmake --build --preset agent-ninja-release -j 8`.
2. `ctest --preset agent-ninja-release -R "^(test_access_task_paths|test_responsive_layout.*|test_text_scale|test_keyboard_journey|test_focus_traversal|core\.shell_.*)$" -j 8 --timeout 900`
   with `MG_ACCESS_REPORT=build/logs/mg1076-access.json`.
3. Expect: all pass; report has 2 journeys with pointer 0, 5 focus cases passed, 30 x controls layout cells passed,
   assistive technology and manual review "not evaluated".
4. Log: build/logs/r8-ct-1076.log.
