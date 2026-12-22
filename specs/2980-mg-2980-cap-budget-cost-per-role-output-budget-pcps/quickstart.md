# Quickstart: MG-2980

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^orchestration\.role_output_budget$"
```

Expected: `caught planted: reason_dropped`, `caught planted: reduced_as_planned`, `caught planted: guard_forwards`, then
`role_output_budget_check: OK`.
