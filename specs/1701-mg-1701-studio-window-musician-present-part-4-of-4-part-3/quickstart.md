# Quickstart: The first launch shows the start screen

On a Release build:

```text
ctest --preset agent-ninja-release -R "^(test_start_screen|test_studio_own_profile)$"
```

Expected: 2 tests pass. Both stand as Passed in the log of gate 42,
`.autonomy/evidence/MG-1807/20270101T234137Z/test-product.log`.
