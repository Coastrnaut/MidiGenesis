# Quickstart: MG-3845

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^core\.(mg3845_theme_fragment_minimum|theme_search\..*)$"
```

Expected: all pass; the new check prints v1 15 fragment hits, v2 0 distractor hits, 2 planted fragments found, 2 bad
runs rejected. See [contracts/theme-report-v2.md](contracts/theme-report-v2.md).
