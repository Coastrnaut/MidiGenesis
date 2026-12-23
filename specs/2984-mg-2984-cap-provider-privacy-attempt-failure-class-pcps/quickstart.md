# Quickstart: MG-2984

```text
cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.mg2984\.ac01$"
```

Expected: `mg2984_attempt_class_check: OK` and two `planted fault (...): caught` lines. See [contract](contracts/attempt-class.md).
