# Quickstart: MG-4962

From the work copy's root, after building `mg_qt_tests` and the program with `test_provider_panel`, on a base with MG-4831:

```text
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(test_provider_settings|test_provider_panel|test_key_file|backlog.mg_4060\..*)$"
```

Expected: all pass. Stores are in memory, keys are made up. The cases: [data-model.md](data-model.md).
