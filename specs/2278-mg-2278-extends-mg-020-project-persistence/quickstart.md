# Quickstart: MG-2278

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_studio_tests
$env:QT_QPA_PLATFORM='offscreen'
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_005\.ac01$|^test_recovery_decline_keeps$|test_recovery_journal_kept|test_studio_recovery"
```

Expected: all pass, output names the planted case as rejected; nothing is sent.
