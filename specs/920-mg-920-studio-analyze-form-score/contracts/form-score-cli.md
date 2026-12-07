# Contract: `studio analyze form-score`

```
studio analyze form-score --input SONG.mid [--target AABA | --target verse,chorus,verse | --target -] [--json]
```

Hosts: midigenesis_ws, midigenesis_studio_core (same registry). Envelope mg.studio.cli/1. Side effect read, base
revision none, writes nothing, offline.

## Result (`result`, schema `mg.form_score/1`)

| key | type | meaning |
|---|---|---|
| schema | string | `mg.form_score/1` |
| bars | integer | number of bar vectors |
| boundaries | int[] | segment start bars, 0 first (e02 `starts`) |
| labels | int[] | recurrence labels (e02 `labels`) |
| labels_text | string | labels as letters A.. (reading only) |
| parameters | object | half_kernel_bars 2, threshold_sd 0, min_bars 2, same_label_cosine 0.95 |
| input | object | file (last path component), sha256 |
| target | int[] or null | canonical target order |
| count_ok, order_ok | bool or null | e02 `form_score` checks |
| score | number or null | (count_ok + order_ok) / 2 |

## Exit codes

| code | error | when |
|---|---|---|
| 0 | | scored or segmented |
| 1 | studio.internal.* | unexpected failure |
| 2 | studio.usage.input, studio.usage.input_format, studio.usage.target | no input, not .mid/.midi, empty comma token |
| 3 | studio.io.input | unreadable or larger than 16 MiB |
| 5 | studio.validation.smf.not_smf, studio.validation.smf.truncated | not an SMF, truncated event |
