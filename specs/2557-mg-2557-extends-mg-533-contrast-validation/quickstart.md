# Quickstart: MG-2557

From the slot root, through the tokens:

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_studio_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_284\.|^test_contrast_audit$|^test_drawn_contrast$"
```

Expected: every test passes; the ac02 log prints the capture report and its totals; each `_planted` test prints the
planted fault it caught and that MG-533's palette audit passed.
