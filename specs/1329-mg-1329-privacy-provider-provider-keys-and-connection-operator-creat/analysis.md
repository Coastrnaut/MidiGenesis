# Analysis: MG-1329 (speckit-analyze, 2026-12-22)

| ID | Severity | Finding | Fix |
|----|----------|---------|-----|
| I1 | HIGH | FR-010 required planted keys to be marked fake, but the sweep exempts FAKE keys, so ac03's key could never be found | FR-010 reworded: keys generated at run time, never committed; AC-1 keys marked FAKE; the sweep fixture key assembled at run time inside the scratch repository |
| I2 | MEDIUM | plan put the AC-1 check under tests/core_standalone, tasks under tests/qt | plan corrected to tests/qt/ |
| U1 | LOW | exit 7 of secret-sweep undefined | contract: 7 when the --repo path contains "holdout" |
| C1 | LOW | pinned scripted mocks may return no model | kept: T005/T016 |

Coverage 11/11 FR, 16 tasks, 0 critical, 0 constitution conflicts.

## Second run, before the build (2026-12-22)

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| F1 | Inconsistency | MEDIUM | plan Summary 1, FR-003 | The plan named one refusal code; the lead's ruling (MG-1331 part B) gives two | Plan names both |
| U1 | Underspecification | MEDIUM | FR-003 "every studio chain" | The batch route and the Claude Code route also reach the model but are not chains | Assumptions name them as outside; reported as open |
| F2 | Inconsistency | LOW | Assumptions, tasks T012 | The sweep was planned as split MG-1329a; it is built here | Split text corrected |

11 FR, 6 SC, 16 tasks, 0 critical, 0 unmapped tasks.
