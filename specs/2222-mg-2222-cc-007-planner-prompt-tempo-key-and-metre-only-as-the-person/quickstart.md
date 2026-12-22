# Quickstart: MG-2222

Build and run, from the slot root, through the tokens:

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.cap_0(581|002)\.ac01"
```

Expected: `backlog.cap_0581.ac01` passes (prints `plan_stated_values_check: OK`); the MG-1288 test `backlog.cap_0002.ac01_...` still
passes. See [contracts/stated-values.md](contracts/stated-values.md).
