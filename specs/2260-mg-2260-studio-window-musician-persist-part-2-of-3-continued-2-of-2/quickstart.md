# Quickstart: Promoting a draft makes one version of the song

On a Release build:

```text
ctest --preset agent-ninja-release -R "^core\.collaborative_mode$"
```

Expected: 1 test passes. It stands as Passed in the log of gate 42,
`.autonomy/evidence/MG-1807/20270101T234137Z/test-product.log`.

With a planted fault of T006 in the code, the test fails; without it, it passes again.
