# Quickstart: MG-2462

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_qt_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_189\.ac0[1-3]$|test_workspace_persistence_e2e|^core\.workspace_(recovery|journal_lifecycle)_standalone$"
```

Expected: three backlog tests pass, each rejecting its planted case; MG-356 test unchanged; nothing is sent on reopen
(the stand-in request log keeps exactly the lines the child wrote). Qt tests run offscreen with a timeout.
