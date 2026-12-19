# Quickstart: Performance curve proposals (MG-2171)

After a Release build (build token), from the slot root:

```
ctest --preset agent-ninja-release -R "^backlog\.cap_0535b\.|expression" -j 8 --timeout 900
```

Expected: `performance_curves_check: OK` and the existing expression specialist tests pass.
