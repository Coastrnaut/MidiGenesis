# Quickstart: Every row of the capability map names its workspace

On a Release build:

```text
ctest --preset agent-ninja-release -R "^ux\.capability_map(_negative)?$"
```

Expected: 2 tests pass. Both stand as Passed in the log of gate 42,
`.autonomy/evidence/MG-1807/20270101T234137Z/test-product.log`.
