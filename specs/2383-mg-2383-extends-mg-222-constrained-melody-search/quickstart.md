# Quickstart: MG-2383

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_110\.ac01|test_melody_search|backlog\.r8_014\..*)$"
```

Expected: all pass; ac01 prints `mg2383_search_oracle_check ac01: OK` and the feasible/infeasible counts of the space.
Plants (SC-002): see [contracts/oracle-and-distinctness.md](contracts/oracle-and-distinctness.md).
