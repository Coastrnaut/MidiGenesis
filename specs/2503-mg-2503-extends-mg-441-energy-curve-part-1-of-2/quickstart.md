# Quickstart: MG-2503

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_230\.|^core\.energy_curve$"
```

Expected: ten backlog.r8_230 tests pass (ac01, ac04, ac05, ac06, ac07 print `mg2503_energy_transitions_check acNN: OK`;
each `_planted` prints `... acNN-planted: OK (reverted MG-441 state caught)`), and core.energy_curve still passes.
