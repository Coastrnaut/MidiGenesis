# Quickstart: MG-2379

Build and run the targeted tests through the tokens (from the slot root):

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_106\.ac0[1235]|test_orch_iteration)$"
```

Expected: 5 tests pass. Each ac prints `mg2379_iteration_policies_check acNN: OK`.

Planted faults: disabling each policy inside `decideIterationRound` (returning the MG-219 decision) makes its ac test
fail; see [contracts/iteration-policies.md](contracts/iteration-policies.md).
