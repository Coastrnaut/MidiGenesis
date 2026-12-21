# Quickstart: MG-3800

Prerequisite: a Release build of `mg_evidence`. Planted files only.

```text
ctest --preset agent-ninja-release -R "^backlog\.cap_0(039|488)\."
```

Expected: all pass.

## Fail checks (put back afterwards, never committed)

| Changed | Must fail |
|---|---|
| The four names are not compared | `backlog.cap_0039.ac03_capture_names_its_attempt` |
| Only the run folder name is left out of the comparison | `backlog.cap_0039.ac03_capture_names_its_attempt` |
| The hash is not looked up in the ledger | `backlog.cap_0039.ac04_capture_used_once` |

Results are recorded in analysis.md.
