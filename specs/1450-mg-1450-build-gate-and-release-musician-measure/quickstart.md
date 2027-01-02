# Quickstart: A brief selects the preset of its own genre, offline

On a Release build:

```text
ctest --preset agent-ninja-release -R "^core\.preset_aliases$"
```

Expected: 1 test passes. It stands as Passed in the log of gate 42,
`.autonomy/evidence/MG-1807/20270101T234137Z/test-product.log`.
