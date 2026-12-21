# Quickstart: MG-3798

Prerequisite: a Release build of `mg_core_tests` and `mg_studio_tests`.

```text
ctest --preset agent-ninja-release -R "^backlog\.r8_347\."
ctest --preset agent-ninja-release -R "audit|factory|api_verb|candidate|compare"
```

Expected: all pass. The four `backlog.r8_347` tests are ac01 (MG-2620) to ac04.

## Fail checks (put back afterwards, never committed)

| Changed | Must fail |
|---|---|
| The studio text names only the served model | `backlog.r8_347.ac02_studio_names_served_and_pinned` |
| The check lets a missing served model pass | `backlog.r8_347.ac03_every_output_carries_both` |
| The table of calls leaves out the pinned model | `backlog.r8_347.ac03_every_output_carries_both` |
| A draft writes the served model over the pinned one | `backlog.r8_347.ac04_two_models_per_draft_provenance` |

Results are recorded in analysis.md.
