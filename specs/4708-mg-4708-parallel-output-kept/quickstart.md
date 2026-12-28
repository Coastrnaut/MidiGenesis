# Quickstart: validate MG-4708

```text
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_core_tests -j 5
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^core\.(parallel_roles_standalone|full_song_standalone)$|provider_budget" -j 8
```

Expected: the merged-draft conflict has a stored candidate; the no-limit reservation is refused under a 100000-token
budget; a 5000-token reply to a 1000-limit request charges 5000 and records 4000 overreported; full-song window requests carry
a 4096 limit; the workspace reservation
for a no-limit request reserves the worst case.
