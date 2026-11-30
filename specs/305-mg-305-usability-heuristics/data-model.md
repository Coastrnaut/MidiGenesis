# Data model: MG-305

## CoverageRow (table under "## Heuristic coverage")
Columns: `ID | Heuristic | Findings | Assessment`. IDs H1..H10 and C1..C8 exactly once each. Findings: comma list of
finding IDs (each must exist) or `none`; when `none`, Assessment must state why (non-empty). Every finding's
heuristics must list the row, and every row listing a finding must be named by that finding (consistency).

## Finding (table under "## Findings")
Columns: `ID | Severity | Heuristics | Location | Evidence | Reproduction steps | Frequency, impact, persistence | Recommendation | Features`.
- ID `F01`.. unique; Severity integer 1..4; rows non-increasing in severity.
- Heuristics: one or more of H1..H10, C1..C8.
- Evidence: at least one backticked `path:line` (file exists, 1 <= line <= line count); every other backticked
  token without `/` must occur in at least one cited file.
- Reproduction steps: at least `1.` and `2.`.
- Features: MG-302..MG-581.
