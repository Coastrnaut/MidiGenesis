# Quickstart: MG-2519

```text
cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_studio_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_246\.|test_real_song_production$)"
```

Expected: the three Qt-free modes print `... : OK` with a `planted fault (...): caught` line each; the run test passes with 0
mock adapter calls in the choice run. See [contract](contracts/stop-finish.md).
