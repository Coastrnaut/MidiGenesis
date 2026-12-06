# Quickstart: MG-892

From the slot root after a Release build (through the build token):

```
ctest --preset agent-ninja-release -R "^(governance\.r6_operator_wrapper_table|governance\.r6_operator_wrapper_schema|cli\.r6_operator_wrapper_smoke|governance\.r6_operator_clock)$"
```

Expected: 4 tests pass; governance.r6_operator_clock prints `r6_operator_clock: OK` with the identical-session,
pinned-field, replay and refusal counts.
