# Quickstart: MG-4852

From the build slot, after `cmake --preset windows-msvc-ninja` (a new test file and a new source file):

```text
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(test_mg4852_stop_is_certain|test_factory_ask|test_factory_panel|core\.factory_.*|cli\.factory_.*)$"
```

Expected: all pass. Each slot of `test_mg4852_stop_is_certain` counts the songs that a blocking stand-in started; no song starts after a
Stop. Contract: [contracts/stop-pause.md](contracts/stop-pause.md).
