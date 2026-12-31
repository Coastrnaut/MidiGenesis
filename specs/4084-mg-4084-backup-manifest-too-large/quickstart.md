# Quickstart: MG-4084

From the work copy root (Windows, developer environment through cmake/msvc_env.cmake):

```text
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_qt_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.mg4084\."
```

Expected: 8 tests pass (ac01, ac01b, ac01c_clock, ac01c_ahead, ac01c_space, ac02, staging_kill, disk_full); each prints
`mg4084_backup_manifest <case>: OK`.

Regression set for the areas touched: `-R "backup|restore|archive|r8_185|r8_186|ws_cli"`.

Plants and their red logs: MidiGenesis-tmp/spec-handover/mg-4084/ (see contracts/backup-manifest-limits.md, Tests).
