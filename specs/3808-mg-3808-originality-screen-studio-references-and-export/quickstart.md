# Quickstart: MG-3808

```text
cmake --build --preset agent-ninja-release --target mg_studio_tests midigenesis_studio_core
ctest --preset agent-ninja-release -R "^backlog\.r8_360\.ac1(0|1)_"
```

Expected: two tests pass (offscreen). By hand: Evaluation panel, tab "Originality", add a file, "Run screen".
Regression: the tests of MG-3806 and MG-3807, `gui.*evaluation*`, the accessibility and inventory tests.

## Fail-check

(filled at implementation)

## Checks run

(filled at implementation)
