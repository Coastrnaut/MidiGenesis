# Quickstart: MG-3928

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_studio_tests`
2. Test: `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.mg_3928\.|test_roll_region_lock)"` (through the test token).
3. Expected: 3 backlog checks and the glob test pass; the log lists 48 matrix lines, each refused case with
   `region:rl1 (... reason: groove approved)`.
