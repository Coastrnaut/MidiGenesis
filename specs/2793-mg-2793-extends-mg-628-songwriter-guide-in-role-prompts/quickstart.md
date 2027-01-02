# Quickstart: An AI that writes melodies is told the strong-beat rule

On a Release build:

```text
ctest --preset agent-ninja-release -R "^core\.(songwriter_guide|prompt_kit)$"
```

Expected: 2 tests pass. Both stand as Passed in the log of gate 42,
`.autonomy/evidence/MG-1807/20270101T234137Z/test-product.log`.
