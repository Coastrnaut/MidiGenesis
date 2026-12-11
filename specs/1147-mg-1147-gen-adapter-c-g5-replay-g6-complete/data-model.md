# Data Model: MG-1147

## Receipt row (one per GEN tool call; appended to the MG-1134 tool-result log)

| Field | Type | Rule |
|---|---|---|
| `kind` | string | always `gen_receipt` (distinguishes rows from other MG-1134 rows) |
| `order` | int | 1-based call order within the run; strictly increasing |
| `cell` | string | cell id (row, brief, seed, arm) as MG-1134 names it |
| `window` | string | window id (`<track>:<section>:<index>`) |
| `attempt` | int | 0 = initial, 1..2 = repairs |
| `request_index` | int | 1..N (N = 3) within the attempt |
| `tool` | string | offered tool name |
| `call_id` | string | provider tool-use id from the scripted reply |
| `schema_sha256` | hex | MG-1145 projected-schema digest |
| `handler_digest` | hex | MG-1145 handler digest |
| `seed` | uint64 | seed given to the handler (logged even when unused) |
| `snapshot_sha256` | hex | MG-1146 validated snapshot revision hash |
| `args_sha256` | hex | sha256 of canonical arguments JSON |
| `outcome` | string | `delivered` or `refused` |
| `refusal_code` | string | present only when refused (`gen.cap_exceeded`, `gen.result_too_large`, `gen.context_*`, `gen.not_read_only`, `gen.metric_leak`) |
| `output_sha256` | hex | present only when delivered |
| `output_bytes` | int | full output size when delivered |
| `output_kept` | string | bytes kept under MG-1134's retention rule (may be a prefix; replay never uses it) |

Validation: count of rows per window == `result.json` `windows[i].tool_calls` (else `gen.receipt_count`); refused rows
have no `output_sha256`; delivered rows have no `refusal_code`.

## Snapshot store entry

`<run>/gen-snapshots/<snapshot_sha256>.json`: the exact bytes of MG-1146's validated snapshot. Written once per
revision (content-addressed input store, not an output cache); replay refuses with `gen.replay_snapshot_missing` when
absent or when the file's sha256 differs from its name.

## Replay record (output of a replay)

| Field | Rule |
|---|---|
| `receipts` | count of delivered receipts replayed |
| `equal` | count with byte-equal output sha256 |
| `mismatches` | list of `{order, code}`; code `gen.replay_mismatch`, `gen.replay_digest_mismatch` or `gen.replay_snapshot_missing` |
| `refused_skipped` | count of refused receipts (no output to compare; re-check only that the refusal code repeats) |
| `verdict` | `equal` when mismatches is empty, else `mismatch` |

## F16 verdict (`result.json` key `gen_f16`, GEN route only)

| Field | Rule |
|---|---|
| `windows_planned` | 16 |
| `windows_model_written` | windows whose accepted answer came from the model path (incl. MG-1101 final turn) |
| `windows_accepted` | windows accepted within initial + 2 repairs |
| `failed_windows` | ids of windows not accepted, in window order |
| `max_calls_per_attempt` | max provider calls in any attempt (must be <= 3) |
| `worst_case_request_bytes`, `input_ceiling_bytes` | largest serialized request with all tool definitions; run ceiling |
| `sends_real` | transport spy count (must be 0) |
| `verdict` | `complete` iff accepted == model_written == 16, max calls <= 3, worst case <= ceiling, receipts consistent; else `incomplete` |

State: a run is `complete` or `incomplete`; there is no partial-pass state.

## Mock script

`gen_f16`: per window, reply 1 = one tool_use of an offered read-only tool; reply 2 = a valid window patch whose
content depends on the tool output (so a wrong output changes the patch). `gen_f16_fail_window` + window K: window K
replies with an invalid patch on all three attempts.
