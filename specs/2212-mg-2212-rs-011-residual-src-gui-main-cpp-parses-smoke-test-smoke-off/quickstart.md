# Quickstart: The studio starts with a profile of its own

On a Release build:

```text
ctest --preset agent-ninja-release -R "^(test_studio_own_profile|studio\.startup_own_profile|build\.studio_own_profile)$"
```

Expected: 3 tests pass. All three stand as Passed in the log of gate 42,
`.autonomy/evidence/MG-1807/20270101T234137Z/test-product.log`.

With a planted fault of T006 in the code, `test_studio_own_profile` fails; without it, it passes again.
