# Data model: MG-3620

No stored data is added. The entities below are values passed between the reader, the check and the outputs.

## Finding (one per diagnostic)

The chart check's existing `Diagnostic` (include/midigenesis/mgl/chart_check.h), unchanged in shape.

| Field | Meaning |
|---|---|
| code | one of the MG-3620 codes in [contracts/diagnostics.md](contracts/diagnostics.md) |
| severity | `warning` or `error` |
| phase | `check` for warnings, `read` for the two errors that stand in for reading refusals (FR-6 at error severity, FR-7) |
| line, col, end_col | the chart line and the columns of the excerpt |
| message | starts with `line N:` and says what to write instead (FR-8) |
| excerpt | the text of the line |

Rules: a pattern copy (`PAT c X = b`) reports only the lines it writes itself; FR-3 fires once per pattern; an `@` on a
rest-only line counts only for FR-4.

## Chart version (step 2)

`ChartDocument::version`: 1 when the chart declares none, 2 for `CHART 2`, 3 for `CHART 3`. An unknown higher version
is refused (`chart.expand.incompatible_reader`) and reported once (`chart.version.unknown`, FR-23). Version 3 switches on
FR-11..FR-17 and switches off the step-1 warnings those rules make pointless (FR-1 for `bar:step` places, FR-2..FR-7).

## Proposal and selection (amendment 001)

| Entity | Fields |
|---|---|
| ProposalInput | id; identity (an mg.chart.identity/1 report against its parent); chartDelta and midiDelta (unrounded, optional) |
| Selection (`mg.chart.selection/1`) | schema; selected (id or null); decisions in input order: id, status `selected`, `eligible` or `unselected`, reason, link, member, check |

Reasons, first that applies: `linked_member`, `identity`, `identity_unknown`, `no_dual_gain` (threshold 1e-9).
Ranking of eligible proposals: the larger of the smaller deltas, then the larger sum, then the earlier proposal.
