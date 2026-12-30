# Quickstart: MG-5330

Build `mg_core_tests` (Release), then:

```text
ctest --preset agent-ninja-release -R "best_of_n_plan|r6_studio_exit_codes|r6_exit_table_unified|exit_table|studio_docs"
```

Expected: all pass. At the commit "MG-5330 test" the best-of-N check is red with exit code 1. See [contracts/exit-code.md](contracts/exit-code.md).
