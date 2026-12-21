# Quickstart

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_qt_tests mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "^fullsong\."
```

Expected: `fullsong.repair_turn_location` passes; `fullsong.fsd_defaults`, `fullsong.issue_text_hash` and `fullsong.fsd_formatter` pass
with their hashes unchanged. No provider is contacted.
