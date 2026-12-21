# Quickstart: MG-2561

Build `mg_studio_tests` and `mg_repo_check` (token wrapper, `--target`), then:

```text
ctest --preset agent-ninja-release -R "^backlog\.r8_288\.ac0[12]$|^perf\.studio_baseline_(smoke|checker|record)$"
```

Expected: `edit_growth_check ac01: OK`, `edit_growth_check ac02: OK`, and the three MG-542 tests pass as before.
