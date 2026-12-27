# Quickstart: MG-2470

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis_ws`
2. Test: `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_197\.|core\.take_history|cli\.ws_take_history)"`
3. Expected: the standalone check prints `take_history_check: OK`; the CLI test reads a three-take chain with one
   pending candidate. See [contracts/take-history.md](contracts/take-history.md) and [data-model.md](data-model.md).
