# Quickstart

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_qt_tests mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "^fullsong\."
```

Expected: `fullsong.record_tool_selections` passes; `fullsong.fsd_defaults`, `fullsong.fsd_record` and `fullsong.fsd_matched_requests` pass
as before. No provider is contacted.
