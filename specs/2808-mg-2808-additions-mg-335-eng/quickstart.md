# Quickstart: MG-2808

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_studio_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core\.workspace_storage_status|test_storage_status|backlog\.cap_2808\..*)$"
```
Expected: both pass; the studio status bar shows `Space: ... free, last saved ...` with a song workspace open.
