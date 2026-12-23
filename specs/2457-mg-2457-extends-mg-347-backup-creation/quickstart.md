# Quickstart: MG-2457

From the slot root:

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_qt_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_184\.ac0[345]$"
```

Expected: 3 tests pass. Each prints `mg2457_backup_restore acNN: OK`. See contracts/backup-restore-check.md for what each
case checks.
