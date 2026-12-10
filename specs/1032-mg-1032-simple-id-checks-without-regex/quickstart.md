# Quickstart: MG-1032 validation

Through the build and test tokens from the slot root (see MG-1031 quickstart for the wrapper), then:

```text
ctest --preset agent-ninja-release -j 8 --timeout 900 -R "util_simple_id|mg1032_|prompt_minimization_parity|regex_census|mgl_schema|mcp\.|holdout|corpus|orch|^(governance|docs)\."
```

Expected:

- `core.util_simple_id`: every row of the hand table as expected (prints the row count, >= 30).
- `core.mg1032_registration`: each malformed record/URI/argument refused with its code; well-formed ones unchanged.
- `core.prompt_minimization_parity`: identical answers for the table (>= 25 cases); adversarial times < 1 s.
- `core.mg1032_schema_bounds`: bound outcomes as in data-model.md; every shipped schema's patterns accepted.
- `governance.r8_regex_census`: passes with `--reviewed-files`; `governance.r8_regex_census_selftest` includes the
  `unreviewed-pattern-defect` case.
- Search: `grep -n "<regex>" src/orchestration/role.cpp src/mcp/resources.cpp src/analysis/corpus_holdout.cpp` finds none.

No holdout data is read: the registration test writes synthetic records under a temporary root.
