# Quickstart: MG-2461

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_qt_tests midigenesis_ws
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_188\.ac0[1-3]$|^core\.archive_description_standalone$|test_workspace_archive|^core\.workspace_archive_standalone$"
```

Then regenerate and check the interface index (new schema literal), per the common brief. Expected: all pass; older
fixture archives import unchanged; nothing is sent.
