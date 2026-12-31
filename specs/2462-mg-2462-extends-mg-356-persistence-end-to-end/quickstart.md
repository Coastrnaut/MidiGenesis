# Quickstart: MG-2462

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_qt_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_189\.ac0[23]$|test_workspace_persistence_e2e"
```

Expected: both backlog tests pass, each rejecting its planted cases; MG-356 test unchanged; nothing is sent on reopen
(the stand-in request log keeps exactly the lines the child wrote). Qt tests run offscreen with a timeout.
