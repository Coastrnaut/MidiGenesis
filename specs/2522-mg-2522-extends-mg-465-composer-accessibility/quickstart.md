# Quickstart: MG-2522

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_studio_tests`
2. Run: `ctest --preset agent-ninja-release -R "^backlog\.r8_249\." --timeout 900` (offscreen).
3. Expect 6 passed; the log names each lock case, each announcement text and the tab visited.
