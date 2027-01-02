# Quickstart: A stated tempo is read, and a default tempo is announced

On a Release build:

```text
ctest --preset agent-ninja-release -R "^core\.(prompt_tempo|r6_prose_tempo_units)$"
```

Expected: 2 tests pass. Both stand as Passed in the log of gate 42,
`.autonomy/evidence/MG-1807/20270101T234137Z/test-product.log`.
