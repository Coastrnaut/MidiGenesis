# Quickstart: MG-2706

From the slot root, through the tokens:

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_433\.|core\.r6_critique_counterfactual|cli\.r6_critique_counterfactual)"
```

Expected: backlog.r8_433.ac01..ac04 pass, MG-748 tests pass unchanged. See contracts/counterfactual-checks.md.
