# Quickstart: MG-2527

Build `mg_core_tests` (Release, agent Ninja preset, through the build token), then:

```
ctest --preset agent-ninja-release -R "^backlog\.r8_254\." --timeout 900
```

Expected: `backlog.r8_254.ac01` and `ac02` pass; their `_planted` variants (annotation dropped / only newest decision)
fail as expected (WILL_FAIL), and the MG-475 tests (`-R result_summar`) still pass unchanged.
