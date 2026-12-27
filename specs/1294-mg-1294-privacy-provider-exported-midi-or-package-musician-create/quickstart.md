# Quickstart: MG-1294

From the slot root (Windows, Ninja presets):

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target realise_offline_check mg_qt_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.cap_0008\.ac01_|^governance\.r6_test_honesty$"
```

Expected: five mode lines as in [the contract](contracts/realise-offline-check.md), the two `plant_*` lines with
`verdict=fail: ...`, and `realise_offline_check: OK`.

Planted-failure proof by hand: temporarily make `plant_send` expected to pass; the program must print
`realise_offline_check: FAIL`.
