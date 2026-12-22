# Quickstart: MG-3323

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.mg3323\.|backlog\.r8_316\.|cli\.studio.*recurrence)"
```

Expected: `hook_return_check: OK`; the MG-3831 tests stay green.
