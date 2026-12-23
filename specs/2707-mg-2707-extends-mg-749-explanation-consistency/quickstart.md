# Quickstart: MG-2707

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "backlog\.r8_434|core\.durable_critique_standalone|core\.r6_critique_consistency"
```

Expected: all pass; ac01 prints the number of rounds with reclassified bars. Contract:
[contracts/round-record-reclassified.md](contracts/round-record-reclassified.md).
