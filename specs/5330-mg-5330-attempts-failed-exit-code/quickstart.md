# Quickstart: MG-5330

Build `mg_core_tests` and the studio core tests (Release), then:

```text
ctest --preset agent-ninja-release -R "best_of_n|cap_0?1406|mg_1406|studio_core"
```

Expected: all pass. At the commit "MG-5330 test" the best-of-N check is red with exit code 1. See [contracts/exit-code.md](contracts/exit-code.md).
