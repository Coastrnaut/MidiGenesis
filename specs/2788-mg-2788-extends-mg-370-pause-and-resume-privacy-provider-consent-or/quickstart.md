# Quickstart: MG-2788

From the slot root (through the build and test tokens, see CLAUDE.md):

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_515\.ac01$"
```

Expected: the test passes; its output shows 3 scenarios with 0 sends and the planted fault caught.
