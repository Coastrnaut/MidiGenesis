# Quickstart (MG-763)

```text
cmake --build --preset agent-ninja-release
ctest --preset agent-ninja-release -R "^(core\.r6_auto_fault_locator|core\.r6_auto_failure_taxonomy)$"
```

Expected: `r6_auto_fault_locator: OK located N/N seeded, 9/9 process, unclassified 1` and
`r6_auto_failure_taxonomy: OK codes=24 version=mg-763/1`. Evidence: the ctest log.
