# Quickstart: MG-1958

Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_core_tests midigenesis`

Run: `ctest --preset agent-ninja-release -R "loop_refused_limit_counts|r6_auto_stop|r6_auto_loop|auto_cli" --timeout 900`

Expected: `loop_counts_check: OK`; existing stop-rule and loop tests unchanged.
