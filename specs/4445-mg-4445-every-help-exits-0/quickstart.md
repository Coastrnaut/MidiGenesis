# Quickstart: Every --help prints to the output and exits 0

On a Release build:

```text
ctest --preset agent-ninja-release -R "^cli\.help_does_nothing(_ws|_studio)?$"
```

Expected: 3 tests pass. All three stand as Passed in the log of gate 42,
`.autonomy/evidence/MG-1807/20270101T234137Z/test-product.log`.
