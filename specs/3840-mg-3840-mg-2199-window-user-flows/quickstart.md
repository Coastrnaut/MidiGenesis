# Quickstart: MG-3840

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_studio_tests mg_qt_tests midigenesis_studio
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(gui\.window_user_flows|gui\.studio_missing_runtime|docs\.user_flows|docs\.failure_paths)$"
```

Expected: all pass; each test function prints its planted case as caught (QINFO lines).

## Evidence

(filled at implement)
