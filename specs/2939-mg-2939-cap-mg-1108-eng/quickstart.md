# Quickstart: core.r6_minor_mode_unseen (MG-2939)

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^core\.r6_minor_mode_unseen$"
```

Expected: `r6_minor_mode_unseen_check: OK (30 songs, 5 plans)`. `cli.r6_lab_arm_minor_mode` still passes (A2 unchanged).
