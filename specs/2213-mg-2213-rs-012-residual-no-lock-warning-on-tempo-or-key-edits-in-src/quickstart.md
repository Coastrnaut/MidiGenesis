# Quickstart: MG-2213

```
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_studio_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core\.tempo_key_lock_warning|test_tempo_key_lock_warning|backlog\.cap_0572\..*)$"
```

Expected: `tempo_key_lock_warning_check: OK`; the studio test passes its cancel, change-anyway, no-prompt and planted-fault slots.
