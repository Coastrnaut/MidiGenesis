# Quickstart: MG-2601

Build and run (slot root, through the build and test tokens):

```text
cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
ctest --preset agent-ninja-release -R "^(orchestration\.taste_loop|governance\.(interface_index|r6_test_honesty))$"
```

Expected: `taste_loop_check: OK` after five `caught planted:` lines (by_list_order, reused_position, ignores_features,
sign_flipped, zero_width).
