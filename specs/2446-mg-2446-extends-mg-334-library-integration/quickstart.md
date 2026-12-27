# Quickstart: MG-2446

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_qt_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_173\."
```

Expected: `mg2446_open_outside_recent ac01: OK`. Planted: skip the folder check in `library opened` (MG-334 behaviour)
and the wrong-folder cases fail. See [contracts/song-folder-check.md](contracts/song-folder-check.md).
