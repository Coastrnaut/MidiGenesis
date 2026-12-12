# Data model: MG-3434

## Ledger `backlog` block (new, top level)

| Field | Type | Rule |
|---|---|---|
| first_id | string | canonical MG id; MG-1287 in the repository |
| count | integer >= 0 | number of ledger records from first_id on |
| plan | string | `docs/lab/engineering/backlog/plan.md` |
| note | string | why the block exists (owner decision 2026-12-12) |

Validation: the declared total = max over round blocks of baseline_count + new_count, plus backlog.count. A malformed
block (count not an integer, first_id not canonical) is a validator error and makes allocate refuse.

## Ledger `round8` block (changed values only)

new_count 287 (was 2435); scope_note restated for 287 records. Other keys unchanged.

## Round 8 manifest

new_count 287, cumulative_count 1280, features = the first 287 records of the previous manifest (MG-1000..MG-1286).
