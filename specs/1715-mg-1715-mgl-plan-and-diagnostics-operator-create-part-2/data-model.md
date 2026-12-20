# Data Model: MG-1715

## Lane block (result field `lane`, present only with `--lane offline`)

| Field | Type | Rule |
|---|---|---|
| name | string | `offline` |
| stages_run | array of string | the flow steps done up to the reached step, in order (`brief`, `plan`, `review`, `generate`, `approve`) |
| stages_skipped | array of {stage, reason} | `provider_plan_request`, `provider_plan_repair`, `role_proposals`, each with a non-empty reason |
| outbound_connections | integer | 0 |

## Output files (with `--out-dir DIR`, from generate on)

| File | Content |
|---|---|
| DIR/song.mid | the draft head as SMF (same bytes as `--out`) |
| DIR/song.mgl | the reviewed generation plan (same bytes as `--plan-out`) |
