# Quickstart: MG-3018

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^orchestration\.role_change_report$"
```

Expected: `caught planted: new_position_only`, `caught planted: author_dropped`, `caught planted: all_accepted`, then
`role_change_report_check: OK`.
