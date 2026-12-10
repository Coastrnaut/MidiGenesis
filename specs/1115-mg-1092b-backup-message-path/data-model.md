# Data Model: MG-1092b

## Save refusal (existing `mg::Status` error)

| Field | Before | After |
|-------|--------|-------|
| code | `io.backup` | `io.backup` (unchanged) |
| message | `cannot create backup; original preserved` | `cannot create backup of '<path>'; original preserved` |

`<path>` is the target path string the caller passed (UTF-8). Other codes (`io.open`, `io.write`, `io.rename`) unchanged.

## Fault map row F40-19 (`tests/reliability/fault-map.tsv`)

| Column | Before | After |
|--------|--------|-------|
| fault | Project save over a folder: the io.backup refusal message names no path | Project save over a folder: the io.backup refusal names the path |
| component | project save (src/core/project.cpp) | unchanged |
| acceptance | R8F40-AC03 | unchanged |
| tests | (empty) | core.r8_reliability_write_real |
| status | gap | covered |
| reason | finding text | (empty) |
| review | pending | pending |
