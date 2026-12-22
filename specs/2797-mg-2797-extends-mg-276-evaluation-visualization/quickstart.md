# Quickstart: MG-2797

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target test_evaluation_dark_theme test_evaluation`
   (re-run `cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja` first, the new test file is globbed).
2. Test: `ctest --preset agent-ninja-release -R "^(backlog\.r8_524\.ac01|test_evaluation)$"` through the test token.
3. Expected: both pass; `backlog.r8_524.ac01` prints the dark and high-contrast contrast ratios.
4. Planted fault: paint `Qt::white` as background again; `backlog.r8_524.ac01` fails, `test_evaluation` still passes.
