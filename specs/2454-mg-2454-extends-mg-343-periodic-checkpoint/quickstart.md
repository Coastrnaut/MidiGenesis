# Quickstart: MG-2454

Prerequisite: a Release agent build (`agent-ninja-release`) with the `checkpoint_residual_check` program in
mg_core_tests.

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_181\.ac0[1-3]$|^core\.workspace_(checkpoint|recovery)_standalone$|pause_resume"
```

Expected: the three backlog tests pass (each runs its mode, then its planted mode, and prints
`checkpoint_residual_check: OK` only when the mode passes and the planted mode is rejected); the MG-343 and MG-346
checks pass unchanged. No provider is contacted.
