# Quickstart: MG-3940

Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_studio_tests`

Test (offscreen): `ctest --preset agent-ninja-release -R "^(test_resume_choice|test_session_controls_bar)$"`

Expected: test_resume_choice passes its slots for item count (0, 2, 12), size classes (800, 1366, 2560 px and unknown),
legend equals the drawn marks, Resume leaves uncertain tasks uncertain with no new run, Not now changes nothing;
test_session_controls_bar still passes (no items source set there).
