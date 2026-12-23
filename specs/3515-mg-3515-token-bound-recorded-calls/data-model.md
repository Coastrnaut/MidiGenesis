# Data Model: mg.token_bound.summary/1

| Field | Type | Rule |
|---|---|---|
| schema | string | "mg.token_bound.summary/1" |
| label | string | "scale reference, not tuning" (kLabel) |
| report_sha256 | string | sha256 of the report text written to --out |
| calls | int | number of usage rows |
| compared | int | rows with usage |
| over_bound | int | compared rows with negative margin |
| share_over_bound_ppm | int | over_bound*1000000/compared rounded down; 0 when compared is 0 |
| min_margin | object or null | {margin_micro_usd, request_id} over compared rows |
| no_usage | object | {count, request_ids (file order)} |
