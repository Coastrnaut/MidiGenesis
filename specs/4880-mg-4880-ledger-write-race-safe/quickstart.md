# Quickstart: MG-4880

```text
ctest --preset agent-ninja-release -R "^governance\.r8_ledger_(stale|roundtrip)$" -j 8 --timeout 900 -V
```

Expected: the existing stale cases pass; the after-check race leaves exactly the other writer's bytes and is refused;
the leftover case is refused naming the file. All on a copy in the test's scratch folder.
