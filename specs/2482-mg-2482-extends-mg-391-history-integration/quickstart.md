# Quickstart: MG-2482

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_qt_tests`
2. Run: `ctest --preset agent-ninja-release -R "r8_209|test_history_integration|candidate_rejection" --output-on-failure` (through the test token).
3. Expect: both `backlog.r8_209` cases print their OK line; MG-391 and MG-509 tests still pass.
4. Planted controls in plan.md: each makes its case fail; revert afterwards.
