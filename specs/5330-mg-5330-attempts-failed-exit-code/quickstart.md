# Quickstart: MG-5330

Build `mg_core_tests` (Release), then:

```text
ctest --preset agent-ninja-release -R "best_of_n_plan|studio_core|studio_docs|exit_table"
```

Expected: all pass. At the commit "MG-5330 test" the best-of-N check is red with exit code 1. See [contracts/exit-code.md](contracts/exit-code.md).
