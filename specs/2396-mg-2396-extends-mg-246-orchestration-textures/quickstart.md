# Quickstart: MG-2396

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "^orchestration\.register_blend$"
```

Expected: three `caught planted:` lines (declarations_ignored, outside_bars, third_track) and `register_blend_check: OK`.
