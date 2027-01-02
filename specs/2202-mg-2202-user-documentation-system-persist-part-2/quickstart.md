# Quickstart: A patch that fails leaves the song unchanged

On a Release build:

```text
ctest --preset agent-ninja-release -R "^(test_mgl_transaction|test_mgl_patch|governance\.threat_model)$"
```

Expected: 3 tests pass. All three stand as Passed in the log of gate 42,
`.autonomy/evidence/MG-1807/20270101T234137Z/test-product.log`.
