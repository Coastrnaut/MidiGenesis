# Quickstart: MG-3494

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.mg3494\.ac0[12]$|^core\.regen_undo_standalone$"
```

Expected: both pass. Each planted fault of plan.md turns its test red.
