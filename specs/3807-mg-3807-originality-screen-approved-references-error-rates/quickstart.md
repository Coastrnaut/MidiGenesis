# Quickstart: MG-3807

```text
cmake --build --preset agent-ninja-release --target mg_core_tests midigenesis_studio_core
ctest --preset agent-ninja-release -R "^backlog\.r8_360\.ac0(3|5|6)_"
mg_core_tests originality_error_rates_check measure
```

Expected: three tests pass; `measure` prints the counts per mode and kind.
Regression: the list of MG-3806.

## Fail-check

(filled at implementation)

## Checks run

(filled at implementation)
