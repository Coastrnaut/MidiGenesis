# Quickstart: MG-4201

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_core_tests mg_qt_tests`.
2. Test: `ctest --preset agent-ninja-release -R "^backlog\.mg4201\.|^backlog\.r8_257\.|consent_single_store"`. All tests
   pass. On Linux and macOS, the timed cases print a skip line.
3. AC-1: run the many-writers proof (C:/GIT/MidiGenesis-tmp/mg4201-proof/run.sh, 12 rounds of 8 programs) against the new
   build. All 96 runs pass (before the fix, 93 of 96 did).
4. Planted fault: limit the retry in load() to one attempt and rebuild. `backlog.mg4201.ac02_held_open_read` must fail.
   Then restore the retry.
