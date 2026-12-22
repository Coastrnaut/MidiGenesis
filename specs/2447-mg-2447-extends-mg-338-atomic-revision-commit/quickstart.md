# Quickstart: MG-2447

Build (slot root, through the build token):

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_qt_tests
```

Run:

```text
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_174\.|core\.mg2447_)"
```

Expected: four tests pass. ac01 shows a lost acknowledgement resolved to saved (confirmed by read-back), a
before-COMMIT fault resolved to not persisted, a second writer resolved to diverged, and the planted MG-338-only path
still failed. ac02 and ac03 print the number of faulted runs checked (2 x N).
