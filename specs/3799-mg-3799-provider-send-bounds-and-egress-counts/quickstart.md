# Quickstart: MG-3799

Prerequisite: a Release build of `mg_qt_tests` and `mg_studio_tests`.

```text
ctest --preset agent-ninja-release -R "^backlog\.r8_350\."
ctest --preset agent-ninja-release -R "redirect|netpolicy|provider_factory|budget|privacy|provider_studio"
```

Expected: all pass. Nothing contacts a provider.

## Fail checks (put back afterwards, never committed)

| Changed | Must fail |
|---|---|
| Redirects are followed by the network function | `backlog.r8_350.ac02_allowlist_no_bypass` |
| The input limit is not checked before a request | `backlog.r8_350.ac03_cumulative_input_bound` |
| Cut requests of all models are counted under one name | `backlog.r8_350.ac03_cumulative_input_bound` |
| The Claude Code route reports 0 instead of "not counted" | `backlog.r8_350.ac04_separate_counts_per_route` |

Results are recorded in analysis.md.
