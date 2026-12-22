# Quickstart: MG-2421

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_148\.ac01|core\.regression_library|backlog\.cap_017[37]\..*|core\.midi_round_trip_examples)$"
```

Expected: `mg2421_declared_exception_roundtrip_check: OK` and `planted fault (...): caught`; the regression library and MIDI
round-trip checks still pass with no pin change.
