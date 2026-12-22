# Quickstart: MG-2372

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests`
2. Test: `ctest --preset agent-ninja-release -R "^backlog\.r8_099\."` - expect 4 passes:
   `bass_rub_syncopation_check: OK rub (...)`, `OK syncopation (...)`, and `OK planted (<mode> caught)` twice.
3. Regression: `ctest -R "orch_bass"` passes unchanged (MG-208).
