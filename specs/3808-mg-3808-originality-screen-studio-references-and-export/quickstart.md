# Quickstart: MG-3808

```text
cmake --build --preset agent-ninja-release --target mg_studio_tests midigenesis_studio_core
ctest --preset agent-ninja-release -R "^backlog\.r8_360\.ac1(0|1)_"
```

Expected: two tests pass (offscreen). By hand: Evaluation panel, tab "Originality", add a file, "Run screen".
Regression: the tests of MG-3806 and MG-3807, `gui.*evaluation*`, the accessibility and inventory tests.

## Fail-check

2026-12-21. One rule was taken out at a time per test, the test was seen to fail, and the source was restored.

| Rule taken out | Test that failed | Its message |
|---|---|---|
| the name of the approver is needed | ac10 | the reference without an approver is added |
| the window passes the chosen references to the export | ac11 | the two files differ |

## Checks run

2026-12-21, Release, Windows, offscreen: the two tests pass. Nobody has used the page by hand yet.
