# Data Model: MG-1878

`midigenesis.adherence_load/1`:

| Field | Type | Rule |
|---|---|---|
| schema | string | `midigenesis.adherence_load/1` |
| rows | array | one per load, ascending: {load, songs, given, passed, songs_all_passed, rate (null when given 0)} |
| totals | object | {songs, given, passed, songs_all_passed, rate} |
| songs | array | per input report in order: {index, part (plan_vs_brief or score_vs_plan), load, passed} |
| skipped | array of int | indices of inputs that are not instrument reports |
| note | string | the rate is descriptive; no claim that fewer constraints make better songs; no verdict changes |
