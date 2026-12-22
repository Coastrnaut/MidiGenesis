# Quickstart: MG-1410

```sh
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- \
  cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- \
  ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^mgl\.load\.version_migration$"
```

Expected: `mgl_version_migration_mg1410_check: OK (3 notes kept, 7 refusals, 2 planted faults caught)`.
