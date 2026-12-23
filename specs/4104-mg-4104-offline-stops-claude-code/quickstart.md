# Quickstart: MG-4104

    cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=6 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_studio_tests mg_core_tests
    cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release --timeout 900 -V -R "^(test_offline_stops_claude_code|test_cli_send_preview|test_factory_ask|test_proof_d_cases)$"

Expected: 4 cases pass and "planted fault (the network mode not read by the Claude Code route): caught"; the neighbouring
Claude Code GUI tests still pass (they store no network mode).
