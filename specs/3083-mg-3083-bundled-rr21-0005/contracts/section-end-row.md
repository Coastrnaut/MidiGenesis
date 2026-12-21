# Contract: section end fields of `studio lab seam-table`

Each entry of `records[].boundaries[]` (schema `mg.seam_table/1`) also holds `bar` and `cadence` as in
[data-model.md](../data-model.md). `cadence` is `undefined` when `subtype` is null or `none`; otherwise it equals `subtype`.
`subtype`, `hit`, `defined` and `summary` are unchanged.
