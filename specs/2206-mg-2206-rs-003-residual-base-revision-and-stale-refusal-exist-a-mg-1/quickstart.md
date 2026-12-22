# Quickstart: MG-2206

Build and run the test (slot root, through the tokens):

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^core\.bar_diff_request$"
```

Expected: `bar_diff_request_check: OK`, with lines for the interior case (window 5-7), the first-bar case (1-2), the
last-bar case (11-12), the planted leak caught, the stale refusal with 0 calls, and the multi-bar refusal.
