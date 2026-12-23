# Quickstart: MG-1878

Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests`

Run: `ctest --preset agent-ninja-release -R "cap_0352|adherence" --timeout 900`

Expected: `adherence_load_check: OK` and the planted single-row report reported caught.
