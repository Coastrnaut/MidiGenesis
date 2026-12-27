# Quickstart: MG-2531

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.mg2531\.ac01$"
```

Expected: pass; output shows the listing text for each fixture, the unchanged context digest and both planted faults caught.
Also run the context-scope tests (`-R "context_scope|consent_preview"`) to show the exposures changed nothing.
